#include "upload.h"
#include "evlog.h"

#include <WiFiClientSecure.h>
#include <esp_heap_caps.h>
#include <mbedtls/platform.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include "config.h"
#include "upload_ca.h"
#include "net.h"
#include "run.h"
#include "state.h"
#include "rawlog.h"
#include "ota.h"
#include "tirepressure.h"
#include "calc/json.h"

namespace upload {
namespace {

constexpr size_t  NAME_LEN  = RUN_ID_LEN + sizeof("raw_-b.json");   // longest file name in a run directory; 48 until 2026-12-02 silently left out the raw files of long ids
constexpr size_t  PATH_LEN  = sizeof("/vmrr/") + RUN_ID_LEN + NAME_LEN;
constexpr size_t  MSG_LEN   = 64;   // status texts for the UI

volatile bool     g_busy = false;
volatile uint8_t  g_pend = 0;
volatile bool     g_scanned = false;   // the card has been searched for pending runs since boot
volatile uint8_t  g_pct = 0;        // bytes of the current run handed to the connection, %
uint64_t g_total = 0, g_sent = 0;   // upload task only
volatile uint32_t g_retryAt = 0;    // millis() before which no new attempt starts (0 = now)
char g_last[RUN_ID_LEN] = "";               // id of the last run published
char g_err[MSG_LEN]  = "";               // why the last attempt failed, "" = fine

void setErr(const char* e) { snprintf(g_err, sizeof(g_err), "%s", e); evlog::add("upload %s", e); }

// No measurement may suffer: checked before every chunk.
bool mayRun() {
  return net::online() && !run::busy() && state::phase() == state::IDLE && !rawlog::active() && !rawlog::draining() && !ota::locked();
}

bool idOk(const char* s) {
  if (!*s || strlen(s) >= RUN_ID_LEN) return false;
  for (; *s; s++) if (!((*s >= 'a' && *s <= 'z') || (*s >= '0' && *s <= '9') || *s == '-')) return false;
  return true;
}

struct Lock {   // the SD lock, for the SD only
  storage::Media m;
  explicit Lock(storage::Media mm) : m(mm) { if (m == storage::SD_CARD) storage::lockSd(); }
  ~Lock() { if (m == storage::SD_CARD) storage::unlockSd(); }
};

// The oldest pending run (directory names sort by time within one tire, good enough: every
// pending run goes up anyway). Counts all pending runs into g_pend.
bool findPending(storage::Media& m, char* id, size_t n) {
  uint8_t cnt = 0; bool found = false;
  for (uint8_t k = 0; k < storage::MEDIA_N; k++) {
    const storage::Media mk = static_cast<storage::Media>(k);
    fs::FS* f = storage::fs(mk);
    if (!f) continue;
    Lock l(mk);
    File root = f->open(storage::ROOT_DIR);
    if (!root || !root.isDirectory()) continue;
    for (File e = root.openNextFile(); e; e = root.openNextFile()) {
      if (!e.isDirectory()) continue;
      char mark[PATH_LEN];
      snprintf(mark, sizeof(mark), "%s/%s/%s", storage::ROOT_DIR, e.name(), UPLOAD_MARK);
      if (!f->exists(mark)) continue;
      if (cnt < 255) cnt++;
      if (!found && idOk(e.name())) { m = mk; snprintf(id, n, "%s", e.name()); found = true; }
    }
  }
  g_pend = cnt;
  g_scanned = true;
  return found;
}

// HTTP/1.1 response: status code, body into out (cut). -1 on a broken connection.
int readResponse(WiFiClientSecure& c, char* out, size_t n) {
  String line = c.readStringUntil('\n');
  if (!line.startsWith("HTTP/1.")) return -1;
  const int code = line.substring(9, 12).toInt();
  long len = 0;
  for (;;) {
    String h = c.readStringUntil('\n'); h.trim();
    if (!h.length()) break;
    if (h.substring(0, 15).equalsIgnoreCase("Content-Length:")) len = h.substring(15).toInt();
  }
  size_t k = 0;
  for (long i = 0; i < len; i++) {
    const int ch = c.read();
    if (ch < 0) { const uint32_t t0 = millis(); while (!c.available() && millis() - t0 < UPLOAD_TIMEOUT_MS) vTaskDelay(1); if (!c.available()) return -1; i--; continue; }
    if (k + 1 < n) out[k++] = static_cast<char>(ch);
  }
  if (n) out[k] = '\0';
  return code;
}

void head(WiFiClientSecure& c, const char* method, const char* id, const char* file, size_t len) {
  c.printf("%s /api/runs/%s%s%s HTTP/1.1\r\nHost: %s\r\nAuthorization: Bearer %s\r\n"
           "Content-Length: %u\r\nConnection: keep-alive\r\n\r\n",
           method, id, file ? "/" : "", file ? file : "", UPLOAD_HOST, UPLOAD_TOKEN, static_cast<unsigned>(len));
}

// One file, streamed in chunks. 1 sent, 0 server has the run (409), -1 failed.
int sendFile(WiFiClientSecure& c, fs::FS& f, storage::Media m, const char* id, const char* name) {
  char path[PATH_LEN];
  snprintf(path, sizeof(path), "%s/%s/%s", storage::ROOT_DIR, id, name);
  File h; size_t size = 0;
  { Lock l(m); h = f.open(path, "r"); if (h) size = h.size(); }
  if (!h) { setErr("File unreadable"); return -1; }
  head(c, "PUT", id, name, size);
  static uint8_t buf[UPLOAD_CHUNK];
  size_t left = size;
  while (left) {
    if (!mayRun()) { Lock l(m); h.close(); setErr("Paused"); return -1; }
    size_t got;
    { Lock l(m); got = h.read(buf, left < sizeof(buf) ? left : sizeof(buf)); }
    if (!got || c.write(buf, got) != got) { Lock l(m); h.close(); setErr("Send failed"); return -1; }
    left -= got;
    g_sent += got;
    if (g_total) g_pct = static_cast<uint8_t>(g_sent >= g_total ? 100 : 100 * g_sent / g_total);
    vTaskDelay(1);
  }
  { Lock l(m); h.close(); }
  char body[MSG_LEN];
  const int code = readResponse(c, body, sizeof(body));
  if (code == 409) return 0;
  if (code / 100 != 2) { char e[MSG_LEN]; snprintf(e, sizeof(e), "Server %d %.40s", code, body); setErr(e); return -1; }
  return 1;
}

void clearMark(fs::FS& f, storage::Media m, const char* id) {
  if (m == storage::FLASH && !storage::flashWritable()) return;   // next round; the server answers 409
  char mark[PATH_LEN];
  snprintf(mark, sizeof(mark), "%s/%s/%s", storage::ROOT_DIR, id, UPLOAD_MARK);
  Lock l(m);
  f.remove(mark);
}

void uploadRun(storage::Media m, const char* id) {
  fs::FS* f = storage::fs(m);
  if (!f) return;
  char names[UPLOAD_MAX_FILES][NAME_LEN]; uint8_t nf = 0;
  g_total = g_sent = 0;
  {
    Lock l(m);
    char dir[PATH_LEN]; snprintf(dir, sizeof(dir), "%s/%s", storage::ROOT_DIR, id);
    File d = f->open(dir);
    for (File e = d ? d.openNextFile() : File(); e && nf < UPLOAD_MAX_FILES; e = d.openNextFile())
      if (!e.isDirectory() && strcmp(e.name(), UPLOAD_MARK) != 0 && strlen(e.name()) < sizeof(names[0])) {
        snprintf(names[nf++], sizeof(names[0]), "%s", e.name());
        g_total += e.size();
      }
  }
  evlog::add("upload start %s files=%u", id, static_cast<unsigned>(nf));
  WiFiClientSecure c;
  c.setCACert(UPLOAD_CA_PEM);
  c.setTimeout(UPLOAD_TIMEOUT_MS / 1000);   // socket only: WiFiClientSecure does not pass it on to Stream ...
  static_cast<Stream&>(c).setTimeout(UPLOAD_TIMEOUT_MS);   // ... so readStringUntil gave up after its default 1 s, before the
  // server had built the report: "Server -1", the run stayed pending and went up whole again and again (2026-12-12)
  c.setHandshakeTimeout(UPLOAD_HANDSHAKE_MS / 1000);
  const uint32_t hs0 = millis();
  const bool up = c.connect(UPLOAD_HOST, UPLOAD_PORT);
  evlog::add("upload connect %s after %lu ms", up ? "ok" : "failed", static_cast<unsigned long>(millis() - hs0));
  if (!up) {
    char t[48] = ""; c.lastError(t, sizeof(t));   // the mbedTLS reason; heap: free / largest block
    char e[MSG_LEN]; snprintf(e, sizeof(e), "No connection: %.30s (%u/%u)", t, static_cast<unsigned>(ESP.getFreeHeap() / 1024), static_cast<unsigned>(ESP.getMaxAllocHeap() / 1024));
    evlog::add("upload connect failed: %s", t); net::internet(false); setErr(e); return; }
  net::internet(true);
  bool known = false;
  for (uint8_t i = 0; i < nf && !known; i++) {
    const int r = sendFile(c, *f, m, id, names[i]);
    if (r < 0) { c.stop(); return; }
    known = r == 0;
  }
  if (!known) {
    head(c, "POST", id, "publish", 0);
    char body[128];
    const int code = readResponse(c, body, sizeof(body));
    if (code == 409) known = true;
    else if (code / 100 != 2) { char e[MSG_LEN]; snprintf(e, sizeof(e), "Server %d %.40s", code, body); setErr(e); c.stop(); return; }
    else evlog::add("upload published %s", body);
  }
  c.stop();
  if (known) evlog::add("upload %s already on the server", id);
  clearMark(*f, m, id);
  snprintf(g_last, sizeof(g_last), "%s", id);
  g_err[0] = '\0';
}

void task(void*) {
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(UPLOAD_CHECK_MS));
    if (!mayRun()) continue;
    storage::Media m; char id[RUN_ID_LEN];
    if (!findPending(m, id, sizeof(id))) continue;
    if (g_retryAt && static_cast<int32_t>(millis() - g_retryAt) < 0) continue;
    g_pct = 0;
    g_busy = true;
    g_err[0] = '\0';
    // BLE off for the TLS session: with it on only about 6 KB of internal RAM are free, mbedTLS
    // needs about 40 KB (builder 2026-11-30: the upload runs outside a run anyway).
    tirepressure::hold(tirepressure::HOLD_UPLOAD, true);
    const uint32_t t0 = millis();
    while (!tirepressure::paused() && millis() - t0 < UPLOAD_BLE_PAUSE_MS) vTaskDelay(pdMS_TO_TICKS(50));
    if (!tirepressure::paused()) setErr("Bluetooth did not pause");
    else if (mayRun()) uploadRun(m, id);
    tirepressure::hold(tirepressure::HOLD_UPLOAD, false);
    g_busy = false;
    g_retryAt = g_err[0] ? (millis() + UPLOAD_RETRY_MS) | 1 : 0;
    if (!g_err[0]) findPending(m, id, sizeof(id));   // fresh count for the display
  }
}

// mbedTLS of this Arduino core allocates internally only; its 16 KB record buffers did not fit
// (stand 2026-11-30: 64 KB internal free, largest block 13 KB, "SSL - Memory allocation
// failed"). Into the PSRAM instead, internal only as a fallback.
void* tlsCalloc(size_t n, size_t size) {
  void* p = heap_caps_calloc(n, size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  return p ? p : heap_caps_calloc(n, size, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
}

}  // namespace

void begin() {
  mbedtls_platform_set_calloc_free(tlsCalloc, heap_caps_free);   // also for notify.h, should it use TLS again
  if (!UPLOAD_TOKEN[0]) { Serial.println("# Upload: no token in secrets.h, off"); return; }
  xTaskCreatePinnedToCore(task, "upload", UPLOAD_STACK, nullptr, UPLOAD_TASK_PRIO, nullptr, 0);
}

void queue(const char* dir, storage::Media m) {
  if (!UPLOAD_TOKEN[0]) return;
  fs::FS* f = storage::fs(m);
  if (!f) return;
  char mark[PATH_LEN];
  snprintf(mark, sizeof(mark), "%s/%s", dir, UPLOAD_MARK);
  Lock l(m);
  File h = f->open(mark, "w");
  if (h) h.close();
  if (g_pend < 255) g_pend++;
}

bool busy() { return g_busy; }
void retryNow() { g_retryAt = 0; }

size_t json(char* out, size_t n) {
  char last[2 * sizeof(g_last) + 4], err[2 * sizeof(g_err) + 4];
  calc::jsonStr(last, sizeof(last), g_last);
  calc::jsonStr(err, sizeof(err), g_err);
  const int k = snprintf(out, n, "{\"on\":%s,\"pend\":%u,\"busy\":%s,\"p\":%u,\"all\":%s,\"last\":%s,\"err\":%s}",
                         UPLOAD_TOKEN[0] ? "true" : "false", static_cast<unsigned>(g_pend),
                         g_busy ? "true" : "false", static_cast<unsigned>(g_pct),
                         g_scanned && !g_busy && !g_pend && !g_err[0] && storage::fs(storage::SD_CARD) ? "true" : "false", last, err);
  return k > 0 && static_cast<size_t>(k) < n ? static_cast<size_t>(k) : 0;
}

}  // namespace upload
