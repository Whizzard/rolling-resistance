#include "airspybook.h"
#include "config.h"
#include "calc/airspybook.h"
#include "calc/json.h"
#include "evlog.h"
#include "run.h"
#include "storage.h"
#include "tirepressure.h"
#include "wallclock.h"

namespace airspybook {
namespace {

const char* PATH = "/vmrr/airspy.csv";
const char* TMP  = "/vmrr/airspy.tmp";

calc::AirBook g_book;
portMUX_TYPE g_mux = portMUX_INITIALIZER_UNLOCKED;   // json() reads from the web task
bool g_loaded = false;           // flash read once at boot
uint16_t g_mountSeen = 0xFFFF;   // storage::sdMounts() already merged
bool g_dirtySd = false, g_dirtyFlash = false;
uint32_t g_failSdMs = 0, g_failFlMs = 0;
volatile uint32_t g_setupMs = 0;   // last sign of an open Setup page (web task), 0 = none yet   // a failed write waits AIRSPY_BOOK_RETRY_MS, then again (0 = none failed)
uint16_t g_ver = 0;
char g_con[AIRSPY_NAME_LEN + 1] = "";   // connected at the last pass
uint32_t g_savedMs = 0;                 // last write of a running connection
uint32_t g_heardMs = 0;                 // last write for the sensors in range

bool readBook(fs::FS* f, calc::AirBook& b) {
  if (!f || !storage::recoverTmp(*f, PATH, TMP)) return false;
  File in = f->open(PATH, FILE_READ);
  if (!in) return false;
  char l[160];
  while (in.available()) {
    const size_t n = in.readBytesUntil('\n', l, sizeof(l) - 1);
    l[n] = 0;
    calc::AirKnown k;
    if (calc::airParse(l, k)) { const int i = b.take(k.name); b.e[i] = k; }
  }
  in.close();
  return true;
}

bool writeBook(fs::FS* f) {
  if (!f) return false;
  calc::AirBook b;
  portENTER_CRITICAL(&g_mux); b = g_book; portEXIT_CRITICAL(&g_mux);
  storage::makeDir(*f, storage::ROOT_DIR);
  return storage::replaceFile(*f, PATH, TMP, [&](File& o) {
    bool ok = o.println(calc::AIRBOOK_HEAD) > 0;
    char l[160];
    for (const calc::AirKnown& k : b.e) if (k.used()) { calc::airLine(k, l, sizeof(l)); ok &= o.println(l) > 0; }
    return ok;
  });
}

void changed() { g_dirtySd = g_dirtyFlash = true; g_ver++; }

// Every sensor heard goes into the book (builder 2026-12-23: once seen it stays listed). Its last-seen time
// follows in memory; the files are written when a sensor is new, a scan read new values, or every
// AIRSPY_BOOK_SAVE_MS while any stays in range.
void trackHeard(uint32_t now) {
  tirepressure::Heard h[AIRSPY_LIST_MAX];
  const int n = tirepressure::heard(h, AIRSPY_LIST_MAX);
  bool news = false;
  portENTER_CRITICAL(&g_mux);
  for (int i = 0; i < n; i++) {
    const int had = g_book.find(h[i].name);
    const calc::AirKnown old = had >= 0 ? g_book.e[had] : calc::AirKnown{};
    const uint32_t ago = h[i].ageMs / 1000;
    g_book.seen(h[i].name, now > ago ? now - ago : now, h[i].batt, h[i].bar);
    news |= had < 0 || !old.shown() || (std::isfinite(h[i].batt) && h[i].batt != old.batt) || (std::isfinite(h[i].bar) && h[i].bar != old.bar);
  }
  portEXIT_CRITICAL(&g_mux);
  if (news || (n && millis() - g_heardMs >= AIRSPY_BOOK_SAVE_MS)) { g_heardMs = millis(); changed(); }
}

// The connected sensor (it stops advertising): at connect, every AIRSPY_BOOK_SAVE_MS while it stays, and its
// last values when it goes.
void track() {
  const uint32_t now = wallclock::now();
  if (!now) return;   // no clock yet: the browser brings it within a second
  trackHeard(now);
  const bool con = tirepressure::connected();
  const char* n = con ? tirepressure::name() : "";
  const bool fresh = strcmp(n, g_con) != 0;
  if (!fresh && !(con && millis() - g_savedMs >= AIRSPY_BOOK_SAVE_MS)) return;
  // went (or switched): its last values; came: the first ones may still be missing (NAN keeps the old)
  if (g_con[0] && strcmp(n, g_con) != 0) {
    portENTER_CRITICAL(&g_mux); g_book.seen(g_con, now, tirepressure::battery(), tirepressure::bleBar()); portEXIT_CRITICAL(&g_mux);
  }
  if (con) {
    portENTER_CRITICAL(&g_mux); g_book.seen(n, now, tirepressure::battery(), tirepressure::liveBar()); portEXIT_CRITICAL(&g_mux);
    g_savedMs = millis();
  }
  snprintf(g_con, sizeof(g_con), "%s", n);
  changed();
}

void save() {
  const bool sdOk = storage::info(storage::SD_CARD).state == storage::READY;
  const bool flOk = storage::info(storage::FLASH).state == storage::READY;
  // A new card: what it knows joins the list, then both sides get the merged list.
  if (sdOk && storage::sdMounts() != g_mountSeen && storage::tryLockSd()) {
    calc::AirBook b;
    const bool had = readBook(storage::fs(storage::SD_CARD), b);
    storage::unlockSd();
    g_mountSeen = storage::sdMounts();
    portENTER_CRITICAL(&g_mux); const bool ch = had && g_book.merge(b); portEXIT_CRITICAL(&g_mux);
    if (ch) { g_ver++; g_dirtyFlash = true; }
    g_dirtySd = true;   // the card gets the merged list (or its first one)
  }
  // A failed write stays due and is tried again after AIRSPY_BOOK_RETRY_MS; logged once per streak.
  const auto wait = [](uint32_t f) { return f && millis() - f < AIRSPY_BOOK_RETRY_MS; };
  if (g_dirtySd && !wait(g_failSdMs) && sdOk && storage::sdMounts() == g_mountSeen && storage::tryLockSd()) {
    const bool ok = writeBook(storage::fs(storage::SD_CARD));
    storage::unlockSd();
    if (!ok && !g_failSdMs) evlog::add("airspy book: SD write failed, again in %lu s", static_cast<unsigned long>(AIRSPY_BOOK_RETRY_MS / 1000));
    if (ok && g_failSdMs) evlog::add("airspy book: SD write ok again");
    g_failSdMs = ok ? 0 : (millis() | 1);
    g_dirtySd = !ok;
  }
  if (g_dirtyFlash && !wait(g_failFlMs) && flOk && storage::flashWritable() && !run::busy()) {
    const bool ok = writeBook(storage::fs(storage::FLASH));
    if (!ok && !g_failFlMs) evlog::add("airspy book: flash write failed, again in %lu s", static_cast<unsigned long>(AIRSPY_BOOK_RETRY_MS / 1000));
    if (ok && g_failFlMs) evlog::add("airspy book: flash write ok again");
    g_failFlMs = ok ? 0 : (millis() | 1);
    g_dirtyFlash = !ok;
  }
}

}  // namespace

void service() {
  if (!g_loaded && storage::info(storage::FLASH).state == storage::READY) {
    calc::AirBook b;
    readBook(storage::fs(storage::FLASH), b);
    portENTER_CRITICAL(&g_mux); g_book = b; portEXIT_CRITICAL(&g_mux);
    g_loaded = true; g_ver++;
  }
  if (!g_loaded) return;
  // Only while Setup is open and no run (builder 2026-12-23: its SD write held the main loop up to 365 ms in a
  // run). What is due waits; the book keeps what it had.
  if (run::busy() || !g_setupMs || millis() - g_setupMs > AIRSPY_BOOK_SETUP_MS) return;
  track();
  save();
}

void setupSeen() { g_setupMs = millis() | 1; }

bool forget(const char* name) {
  const uint32_t now = wallclock::now();
  portENTER_CRITICAL(&g_mux); const bool ok = g_book.forget(name, now ? now : 1); portEXIT_CRITICAL(&g_mux);
  if (ok) { changed(); evlog::add("airspy %s removed from the list", name); }
  return ok;
}

void json(String& out) {
  calc::AirBook b;
  portENTER_CRITICAL(&g_mux); b = g_book; portEXIT_CRITICAL(&g_mux);
  const uint32_t now = wallclock::now();
  // newest first
  int ord[AIRSPY_BOOK_MAX], n = 0;
  for (int i = 0; i < AIRSPY_BOOK_MAX; i++) if (b.e[i].shown()) ord[n++] = i;
  for (int i = 1; i < n; i++) for (int k = i; k > 0 && b.e[ord[k]].last > b.e[ord[k - 1]].last; k--) { const int t = ord[k]; ord[k] = ord[k - 1]; ord[k - 1] = t; }
  out = "[";
  char q[2 * AIRSPY_NAME_LEN + 8], v[24];
  for (int i = 0; i < n; i++) {
    const calc::AirKnown& k = b.e[ord[i]];
    calc::jsonStr(q, sizeof(q), k.name);
    if (i) out += ",";
    out += "["; out += q; out += ",";
    if (now && k.last && now >= k.last) { snprintf(v, sizeof(v), "%lu", static_cast<unsigned long>(now - k.last)); out += v; } else out += "null";
    out += ",";
    if (std::isfinite(k.batt)) { snprintf(v, sizeof(v), "%.0f", k.batt); out += v; } else out += "null";
    out += ",";
    if (std::isfinite(k.bar)) { snprintf(v, sizeof(v), "%.2f", k.bar); out += v; } else out += "null";
    out += "]";
  }
  out += "]";
}

uint16_t version() { return g_ver; }

}  // namespace airspybook
