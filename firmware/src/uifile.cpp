#include "uifile.h"

#include <atomic>
#include <LittleFS.h>
#include <Preferences.h>
#include <esp_heap_caps.h>
#include <mbedtls/sha256.h>

#include "build_id.h"
#include "config.h"
#include "evlog.h"

namespace uifile {
namespace {

// NVS namespace "ui": fw = FW_EPOCH the stored UI belongs to, ver = its release time,
// sha = its sha256 (32 bytes), build = its build text.
const uint8_t* g_emb = nullptr; size_t g_embLen = 0;
const uint8_t* g_cur = nullptr; size_t g_curLen = 0;   // web task only
uint32_t g_ver = 0;
char g_build[64] = FW_BUILD;

struct Next { uint8_t* buf; size_t n; uint32_t ver; char build[24]; };
std::atomic<Next*> g_next{nullptr};   // pull task -> web task
std::atomic<uint32_t> g_offered{0};    // release time of the last one handed over (not pulled twice)

uint8_t* alloc(size_t n) {
  void* p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  return static_cast<uint8_t*>(p ? p : malloc(n));
}

void sha(const uint8_t* b, size_t n, uint8_t out[calc::OTA_SHA_LEN]) {
  mbedtls_sha256_context h;
  mbedtls_sha256_init(&h);
  mbedtls_sha256_starts_ret(&h, 0);
  mbedtls_sha256_update_ret(&h, b, n);
  mbedtls_sha256_finish_ret(&h, out);
  mbedtls_sha256_free(&h);
}

void use(uint8_t* buf, size_t n, uint32_t ver, const char* build) {
  if (g_cur != g_emb) free(const_cast<uint8_t*>(g_cur));
  g_cur = buf; g_curLen = n; g_ver = ver;
  snprintf(g_build, sizeof(g_build), "%s \xc2\xb7 UI %s", FW_BUILD, build);
}

// The stored UI, if it belongs to this firmware and is intact.
void loadStored() {
  Preferences p;
  if (!p.begin("ui", true)) return;
  const uint32_t fw = p.getUInt("fw", 0), ver = p.getUInt("ver", 0);
  uint8_t want[calc::OTA_SHA_LEN] = {};
  const bool hasSha = p.getBytes("sha", want, sizeof(want)) == sizeof(want);
  char build[24] = ""; p.getString("build", build, sizeof(build));
  p.end();
  if (!fw) return;
  if (fw != FW_EPOCH) { LittleFS.remove(UI_FILE); evlog::add("ui stored one was for another firmware, built-in UI"); return; }
  File f = LittleFS.open(UI_FILE, "r");
  if (!f) return;
  const size_t n = f.size();
  uint8_t* buf = (n && n <= UI_MAX_BYTES) ? alloc(n) : nullptr;
  const bool read = buf && f.read(buf, n) == n;
  f.close();
  uint8_t got[calc::OTA_SHA_LEN];
  if (read) sha(buf, n, got);
  if (!read || !hasSha || memcmp(got, want, sizeof(got))) { free(buf); evlog::add("ui stored one damaged, built-in UI"); return; }
  use(buf, n, ver, build);
}

}  // namespace

void begin(const uint8_t* embedded, size_t len) {
  g_emb = g_cur = embedded; g_embLen = g_curLen = len;
  loadStored();
}

void page(const uint8_t** p, size_t* n) { *p = g_cur; *n = g_curLen; }
void embedded(const uint8_t** p, size_t* n) { *p = g_emb; *n = g_embLen; }
uint32_t version() { const uint32_t o = g_offered; return o > g_ver ? o : g_ver; }
const char* buildId() { return g_build; }

void service() {
  Next* x = g_next.exchange(nullptr);
  if (!x) return;
  use(x->buf, x->n, x->ver, x->build);
  evlog::add("ui %s in use", x->build);
  delete x;
}

const char* offer(uint8_t* buf, size_t n, const calc::UiInfo& r) {
  static const char TMP[] = "/ui.tmp";
  uint8_t got[calc::OTA_SHA_LEN];
  sha(buf, n, got);
  if (n != r.size || memcmp(got, r.sha, sizeof(got))) { free(buf); return "sha256 differs"; }
  File f = LittleFS.open(TMP, "w");
  const bool ok = f && f.write(buf, n) == n;
  if (f) f.close();
  if (!ok) { LittleFS.remove(TMP); free(buf); return "flash write failed"; }
  LittleFS.remove(UI_FILE);
  if (!LittleFS.rename(TMP, UI_FILE)) { free(buf); return "flash rename failed"; }
  Preferences p;
  if (p.begin("ui", false)) {
    p.putUInt("fw", r.fw); p.putUInt("ver", r.version); p.putBytes("sha", r.sha, sizeof(r.sha)); p.putString("build", r.build);
    p.end();
  }
  Next* x = new Next();
  x->buf = buf; x->n = n; x->ver = r.version;
  snprintf(x->build, sizeof(x->build), "%s", r.build);
  g_offered = r.version;
  if (Next* old = g_next.exchange(x)) { free(old->buf); delete old; }   // an older one not yet taken: dropped
  return nullptr;
}

}  // namespace uifile
