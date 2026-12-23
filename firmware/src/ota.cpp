#include "ota.h"
#include "settings.h"

#include <atomic>
#include <Preferences.h>
#include <Update.h>
#include <WiFi.h>
#include <esp_heap_caps.h>
#include <esp_ota_ops.h>
#include <mbedtls/md.h>
#include <mbedtls/sha256.h>

#include "brake.h"
#include "build_id.h"
#include "calc/otaline.h"
#include "calc/otapull.h"
#include "profiles.h"
#include "netread.h"
#include "calib.h"
#include "config.h"
#include "evlog.h"
#include "net.h"
#include "pendulum.h"
#include "rawlog.h"
#include "relaytest.h"
#include "revsrc.h"
#include "run.h"
#include "speedctl.h"
#include "state.h"
#include "storage.h"
#include "tirepressure.h"
#include "torque.h"
#include "uifile.h"
#include "upload.h"
#include "vesc/vesc.h"
#include "wheel.h"

// The Arduino core would confirm a new image by itself before setup(); ours is confirmed below.
extern "C" bool verifyRollbackLater() { return true; }

namespace ota {
namespace {

enum Req : uint8_t { NONE = 0, ASKED, GRANTED, DENIED };
std::atomic<Req>  g_req{NONE};         // web task asks, main loop answers
const char* volatile g_why = "";       // reason with DENIED
volatile bool     g_unconfirmed = false;
volatile bool     g_confirm = false;   // web task: the tool has confirmed
volatile bool     g_restart = false;   // web task: image complete
uint32_t          g_restartAt = 0;
bool              g_cancel = false;    // web task only: Cancel in the web UI
bool              g_transfer = false;  // web task only: from the grant to the last byte
uint8_t           g_pct = 0;           // web task only: image received, percent
void            (*g_serveWeb)() = nullptr;
WiFiServer        g_srv(OTA_PORT, 1);
bool              g_open = false;
// Pull (2026-12-05). NVS namespace "ota": "try" = version of a pulled image until it is confirmed,
// "bad" = a pulled version that fell back (never taken again).
volatile bool     g_pullOk = false;    // pull task: vmrr.de answered since boot (confirms a new firmware)
uint32_t          g_try = 0, g_bad = 0;
volatile bool     g_clearTry = false;  // main loop: confirmed, "try" to be cleared

constexpr bool KEY_OK = sizeof(OTA_KEY) > OTA_KEY_MIN_LEN;

// Why no update now, nullptr = fine. Main loop only.
const char* blocked() {
  if (g_unconfirmed) return "firmware not confirmed yet";
  if (run::busy()) return "run open";
  // Also while the drum coasts (builder 2026-12-03): nothing is driven, the restart only lets it coast on.
  if (state::phase() != state::IDLE && state::phase() != state::COAST) return "stand not idle";
  if (speedctl::driving() || speedctl::slowingDown() || speedctl::learning() || vesc::driving())
    return "drive active";
  if (!vesc::connected()) return "controller not answering";   // the confirmation afterwards needs it too
  if (brake::active() || relaytest::active()) return "relays active";
  if (calib::state() != calib::OFF) return "calibration open";
  if (rawlog::active() || rawlog::draining()) return "recording";
  if (storage::info(storage::SD_CARD).formatting || storage::info(storage::FLASH).formatting) return "formatting";
  if (upload::busy()) return "upload running";
  return nullptr;
}

void say(WiFiClient& c, const char* a, const char* b = "") { c.printf("%s%s\n", a, b); c.flush(); }
void err(WiFiClient& c, const char* why) { evlog::add("ota refused: %s", why); say(c, "ERR ", why); }

// One wait tick of the push handshake. It runs in the web task, so the page, the WebSocket and
// the dead-man check-ins are served meanwhile (review 2026-12-06: they stalled for up to
// OTA_LINE_MS + OTA_GRANT_MS). Not nested: this task is never inside a request here.
void waitTick() {
  if (g_serveWeb) g_serveWeb();
  vTaskDelay(1);
}

bool readLine(WiFiClient& c, char* out, size_t n) {
  size_t k = 0;
  for (const uint32_t t0 = millis(); millis() - t0 < OTA_LINE_MS;) {
    const int ch = c.available() ? c.read() : -1;
    if (ch == '\n') { out[k] = '\0'; return true; }
    if (ch >= 0) { if (k + 1 >= n) return false; out[k++] = static_cast<char>(ch); }
    else if (!c.connected()) return false;
    else waitTick();
  }
  return false;
}

void runningElf(char* hex) {
  const esp_app_desc_t* d = esp_ota_get_app_description();
  calc::otaHex(d->app_elf_sha256, calc::OTA_SHA_LEN, hex);
}

bool macOk(const char* nonce, const calc::OtaCmd& cmd) {
  char msg[2 * OTA_NONCE_LEN + calc::OTA_HEX_LEN + 32];
  const int n = calc::otaSigned(msg, sizeof(msg), nonce, cmd);
  uint8_t mac[calc::OTA_SHA_LEN];
  return n > 0 && static_cast<size_t>(n) < sizeof(msg)
      && mbedtls_md_hmac(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), reinterpret_cast<const uint8_t*>(OTA_KEY), sizeof(OTA_KEY) - 1,
                         reinterpret_cast<const uint8_t*>(msg), n, mac) == 0
      && calc::otaSame(mac, cmd.mac, sizeof(mac));
}

// Image into the idle slot. nullptr = complete, hash right, slot set for the next boot.
// push: from flash_wlan.py over OTA_PORT (web task, keeps the web UI served); otherwise the pull task.
const char* receive(WiFiClient& c, uint32_t size, const uint8_t* want, bool push) {
  if (!Update.begin(size, U_FLASH)) return Update.errorString();
  if (push) say(c, "GO");
  static uint8_t buf[OTA_CHUNK];
  mbedtls_sha256_context h;
  mbedtls_sha256_init(&h);
  mbedtls_sha256_starts_ret(&h, 0);
  const char* why = nullptr;
  uint32_t left = size, last = millis();
  const uint32_t stallMs = push ? OTA_STALL_MS : OTA_PULL_TIMEOUT_MS;
  while (left && !why) {
    g_pct = static_cast<uint8_t>(100ULL * (size - left) / size);
    if (push && g_serveWeb) g_serveWeb();   // not nested: this task is not in a request here
    if (g_cancel) { why = "cancelled"; break; }
    const int av = c.available();
    if (av <= 0) {
      if (!c.connected()) why = "connection lost";
      else if (millis() - last > stallMs) why = "no data";
      else vTaskDelay(1);
      continue;
    }
    const size_t want = left < sizeof(buf) ? left : sizeof(buf);
    const int got = c.read(buf, want);
    if (got <= 0) continue;
    last = millis();
    mbedtls_sha256_update_ret(&h, buf, got);
    if (Update.write(buf, got) != static_cast<size_t>(got)) why = Update.errorString();
    left -= got;
  }
  g_transfer = false;   // from here on the image is checked and the slot switched: no cancel
  uint8_t sha[calc::OTA_SHA_LEN];
  mbedtls_sha256_finish_ret(&h, sha);
  mbedtls_sha256_free(&h);
  if (!why && !calc::otaSame(sha, want, sizeof(sha))) why = "checksum wrong";
  if (why) { Update.abort(); return why; }
  return Update.end() ? nullptr : Update.errorString();   // checks the image, then switches the slot
}

// Ask the main loop for the update. nullptr = granted (g_req stays GRANTED: locked), else why not.
// web: called in the web task (push), which keeps serving while it waits; the pull task must not.
const char* grant(bool web) {
  Req r = NONE;
  if (!g_req.compare_exchange_strong(r, ASKED)) return "update running";   // push and pull at once
  g_pct = 0;
  g_cancel = false;
  for (const uint32_t t0 = millis(); g_req == ASKED && millis() - t0 < OTA_GRANT_MS;) { if (web) waitTick(); else vTaskDelay(1); }
  r = ASKED;
  g_req.compare_exchange_strong(r, NONE);   // timed out: withdrawn, unless the answer came just now (then r holds it)
  if (r == GRANTED) return nullptr;
  g_req = NONE;
  return r == DENIED ? g_why : "main loop busy";
}

void put(WiFiClient& c, const calc::OtaCmd& cmd) {
  if (const char* why = grant(true)) { err(c, why); return; }
  evlog::add("ota start %lu bytes from %s", static_cast<unsigned long>(cmd.size), c.remoteIP().toString().c_str());
  g_transfer = true;
  // Bluetooth off as for the upload: internal RAM, and the WLAN gets the radio.
  tirepressure::hold(tirepressure::HOLD_OTA, true);
  for (const uint32_t t0 = millis(); !tirepressure::paused() && millis() - t0 < UPLOAD_BLE_PAUSE_MS;) {
    if (g_serveWeb) g_serveWeb();
    vTaskDelay(pdMS_TO_TICKS(50));
  }
  const char* why = receive(c, cmd.size, cmd.sha, true);
  g_transfer = false;
  if (why) {
    tirepressure::hold(tirepressure::HOLD_OTA, false);
    err(c, why);
    // Take what is still on its way: closing on unread data would reset the connection and lose the reason.
    for (const uint32_t t0 = millis(); c.connected() && millis() - t0 < OTA_LINE_MS;) {
      uint8_t junk[64];
      if (c.available() > 0) c.read(junk, sizeof(junk)); else waitTick();
    }
    g_req = NONE;
    return;
  }
  g_pct = 100;
  evlog::add("ota image complete, restart (web task stack free %u)", static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
  say(c, "OK");
  g_restart = true;   // stays locked until the restart
}

void client(WiFiClient& c) {
  // A run or a driven drum (coasting is fine): refuse at once, never wait for the other side (dead-man check).
  if (run::busy() || (state::phase() != state::IDLE && state::phase() != state::COAST) || speedctl::running() || vesc::driving()) { say(c, "ERR ", "stand not idle"); return; }
  if (!net::online()) { say(c, "ERR ", "only in the home WLAN"); return; }
  uint8_t rnd[OTA_NONCE_LEN]; char nonce[2 * OTA_NONCE_LEN + 1], elf[calc::OTA_HEX_LEN + 1];
  esp_fill_random(rnd, sizeof(rnd));
  calc::otaHex(rnd, sizeof(rnd), nonce);
  runningElf(elf);
  c.printf("VMRR-OTA 1 %s %s %s %s\n", nonce, elf, FW_COMMIT, g_unconfirmed ? "unconfirmed" : "run");
  char line[2 * calc::OTA_HEX_LEN + 32];
  calc::OtaCmd cmd;
  if (!readLine(c, line, sizeof(line))) return;
  if (!calc::otaParse(line, cmd)) { err(c, "bad request"); return; }
  if (!macOk(nonce, cmd)) {
    for (const uint32_t t0 = millis(); millis() - t0 < OTA_DENY_MS;) waitTick();
    err(c, "wrong key"); return;
  }
  if (cmd.put) { put(c, cmd); return; }
  if (strcmp(cmd.shaHex, elf) != 0) { err(c, "other firmware running"); return; }
  if (g_unconfirmed) {
    g_confirm = true;
    for (const uint32_t t0 = millis(); g_unconfirmed && millis() - t0 < OTA_GRANT_MS;) waitTick();
    g_confirm = false;
    if (g_unconfirmed) { say(c, "ERR ", "controller not answering"); return; }   // the tool tries again
  }
  say(c, "OK");
}

// ---------------------------------------------------------------- pull from vmrr.de (2026-12-05)

void nvsPut(const char* key, uint32_t v) {
  Preferences p;
  if (p.begin("ota", false)) { p.putUInt(key, v); p.end(); }
}

// GET path on UPLOAD_HOST:OTA_PULL_PORT. Content length, or -1 (logged as why).
long httpGet(WiFiClient& c, const char* path, const char** why) {
  if (!c.connect(UPLOAD_HOST, OTA_PULL_PORT, OTA_PULL_TIMEOUT_MS)) { *why = "no connection"; return -1; }
  c.printf("GET %s HTTP/1.1\r\nHost: %s\r\nConnection: close\r\n\r\n", path, UPLOAD_HOST);
  String line = netread::line(c, OTA_PULL_TIMEOUT_MS);
  if (!line.startsWith("HTTP/1.")) { *why = "no answer"; return -1; }
  const int code = line.substring(9, 12).toInt();
  long len = -1;
  for (;;) {
    String h = netread::line(c, OTA_PULL_TIMEOUT_MS); h.trim();
    if (!h.length()) break;
    if (h.substring(0, 15).equalsIgnoreCase("Content-Length:")) len = h.substring(15).toInt();
  }
  if (code != 200) { *why = code == 404 ? "no release" : "server error"; return -1; }
  if (len < 0) { *why = "no length"; return -1; }
  return len;
}

// HMAC-SHA256 with OTA_KEY over the signed text (n = its snprintf length) equals want.
bool macOk(const char* msg, int n, size_t cap, const uint8_t* want) {
  uint8_t mac[calc::OTA_SHA_LEN];
  return n > 0 && static_cast<size_t>(n) < cap
      && mbedtls_md_hmac(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), reinterpret_cast<const uint8_t*>(OTA_KEY), sizeof(OTA_KEY) - 1,
                         reinterpret_cast<const uint8_t*>(msg), n, mac) == 0
      && calc::otaSame(mac, want, sizeof(mac));
}

bool pullMacOk(const calc::PullInfo& r) {
  char msg[calc::OTA_HEX_LEN + 48];
  return macOk(msg, calc::pullSigned(msg, sizeof(msg), r), sizeof(msg), r.mac);
}

// Worth a look now? Only in the home WLAN with the drive off and no run, upload or update -- and only
// while the stand sits in plain manual mode (builder 2026-12-23: updates are pulled in Manual only, never
// during a calibration, the run wizard, learning, direction detection, a pendulum or a tare).
bool pullIdle() {
  return net::online() && !run::busy() && (state::phase() == state::IDLE || state::phase() == state::COAST)
      && !upload::busy() && g_req == NONE && !g_restart
      && calib::state() == calib::OFF && (state::wizardStep() == state::WS_OFF || state::wizardStep() >= state::WS_DONE) && !speedctl::learning()
      && !speedctl::detectingDirection() && !torque::tareBusy() && !wheel::spindownActive()
      && !pendulum::requested() && !tirepressure::scanning();
}

// The event log gets a pull reason once, not with every check.
void note(const char* fmt, ...) {
  static char last[64] = "";
  char t[64]; va_list ap; va_start(ap, fmt); vsnprintf(t, sizeof(t), fmt, ap); va_end(ap);
  if (strcmp(t, last)) { snprintf(last, sizeof(last), "%s", t); evlog::add("ota pull %s", t); }
}

// The parts list from vmrr.de (profiles.h, 2026-12-13): with every release check, taken over when it
// changed. Plain HTTP as the release index; nothing in it is secret, and a forged list could only
// name wrong wheels.
void partsPull() {
  if (run::busy()) return;
  WiFiClient c; const char* why = "";
  const long len = httpGet(c, PARTS_PATH, &why);
  if (len <= 0 || len > static_cast<long>(PARTS_MAX_BYTES)) { c.stop(); if (len > 0) note("parts: too long"); return; }
  char* buf = static_cast<char*>(malloc(len + 1));
  if (!buf) { c.stop(); return; }
  const size_t got = netread::bytes(c, buf, len, OTA_PULL_TIMEOUT_MS);
  c.stop();
  if (got == static_cast<size_t>(len)) profiles::offerServer(buf, got);   // parsed in the main loop
  else free(buf);
}

// The web UI alone (uifile.h, 2026-12-13): released against this firmware, newer, signed, intact.
void uiPull() {
  static char js[OTA_PULL_JSON_MAX];
  calc::UiInfo r;
  {
    WiFiClient c; const char* why = "";
    const long len = httpGet(c, UI_PULL_JSON, &why);
    if (len < 0 || len >= static_cast<long>(sizeof(js))) { c.stop(); return; }   // none released: the usual case
    const size_t got = netread::bytes(c, js, len, OTA_PULL_TIMEOUT_MS);
    js[got] = '\0';
    c.stop();
    if (got != static_cast<size_t>(len) || !calc::uiParse(js, r)) { note("ui: unreadable"); return; }
  }
  if (!calc::uiWanted(r, FW_EPOCH, uifile::version(), UI_MAX_BYTES)) return;
  char msg[calc::OTA_HEX_LEN + 64];
  if (!macOk(msg, calc::uiSigned(msg, sizeof(msg), r), sizeof(msg), r.mac)) { note("ui %s: signature wrong", r.build); return; }
  uint8_t* buf = static_cast<uint8_t*>(heap_caps_malloc(r.size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
  if (!buf) { note("ui %s: no memory", r.build); return; }
  WiFiClient c; const char* why = nullptr;
  const long len = httpGet(c, r.bin, &why);
  if (!why && len != static_cast<long>(r.size)) why = "size differs";
  if (!why && netread::bytes(c, reinterpret_cast<char*>(buf), r.size, OTA_PULL_TIMEOUT_MS) != r.size) why = "incomplete";
  c.stop();
  if (why) { free(buf); note("ui %s: %s", r.build, why); return; }
  if ((why = uifile::offer(buf, r.size, r))) note("ui %s: %s", r.build, why);
  else evlog::add("ota pull ui %s (%lu bytes)", r.build, static_cast<unsigned long>(r.size));
}

// One check; when a newer signed release is there and the main loop grants it, the update.
void pullOnce() {
  static char js[OTA_PULL_JSON_MAX];
  calc::PullInfo r;
  {
    WiFiClient c; const char* why = "";
    const long len = httpGet(c, OTA_PULL_LATEST, &why);
    if (len < 0 || len >= static_cast<long>(sizeof(js))) { c.stop(); note("check: %s", len < 0 ? why : "too long"); net::internet(false); return; }
    const size_t got = netread::bytes(c, js, len, OTA_PULL_TIMEOUT_MS);
    js[got] = '\0';
    c.stop();
    net::internet(true);
    g_pullOk = true;   // vmrr.de reached: a new firmware may confirm itself (service())
    if (got != static_cast<size_t>(len) || !calc::pullParse(js, r)) { note("check: unreadable"); return; }
  }
  partsPull();
  if (!calc::pullWanted(r, FW_EPOCH, g_bad)) { if (!g_unconfirmed) uiPull(); return; }
  if (!pullMacOk(r)) { note("%s %lu: signature wrong", r.date, static_cast<unsigned long>(r.version)); return; }
  if (g_unconfirmed) return;
  if (const char* why = grant(false)) { note("%s waiting: %s", r.date, why); return; }
  evlog::add("ota pull start %s (%lu), %lu bytes", r.date, static_cast<unsigned long>(r.version), static_cast<unsigned long>(r.size));
  g_transfer = true;
  tirepressure::hold(tirepressure::HOLD_OTA, true);   // as for the push: the WLAN gets the radio
  for (const uint32_t t0 = millis(); !tirepressure::paused() && millis() - t0 < UPLOAD_BLE_PAUSE_MS;) vTaskDelay(pdMS_TO_TICKS(50));
  WiFiClient c; const char* why = nullptr;
  const long len = httpGet(c, r.bin, &why);
  if (len >= 0 && len != static_cast<long>(r.size)) why = "size differs";
  if (!why) why = receive(c, r.size, r.sha, false);
  c.stop();
  g_transfer = false;
  if (why) {
    tirepressure::hold(tirepressure::HOLD_OTA, false);
    evlog::add("ota pull failed: %s", why);
    g_req = NONE;
    return;
  }
  nvsPut("try", r.version);   // the next boot knows which release this was (fallback: "bad")
  g_pct = 100;
  evlog::add("ota pull image complete, restart");
  g_restart = true;
}

void pullTask(void*) {
  bool wasOnline = false;
  uint32_t lastCheck = 0;
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(OTA_PULL_TICK_MS));
    const bool on = net::online();
    const bool due = (on && !wasOnline) || !lastCheck || millis() - lastCheck >= OTA_PULL_CHECK_MS;
    if (!on) { wasOnline = false; continue; }
    if (!due || !pullIdle()) continue;   // a due check waits until the stand is idle
    wasOnline = true;
    lastCheck = millis() | 1;
    pullOnce();
  }
}

}  // namespace

void begin() {
  esp_ota_img_states_t st;
  g_unconfirmed = esp_ota_get_state_partition(esp_ota_get_running_partition(), &st) == ESP_OK && st == ESP_OTA_IMG_PENDING_VERIFY;
  if (g_unconfirmed) evlog::add("ota new firmware, waiting for confirmation");
  if (!KEY_OK) { Serial.println("# OTA: no OTA_KEY in secrets.h (or too short), off"); return; }
  // Pull bookkeeping: a "try" that is not this firmware fell back, so it is never taken again.
  Preferences p;
  if (p.begin("ota", false)) {
    g_try = p.getUInt("try", 0); g_bad = p.getUInt("bad", 0);
    if (g_try && g_try != FW_EPOCH) { g_bad = g_try; g_try = 0; p.putUInt("bad", g_bad); p.putUInt("try", 0); evlog::add("ota pulled release %lu fell back, not again", static_cast<unsigned long>(g_bad)); }
    p.end();
  }
  xTaskCreatePinnedToCore(pullTask, "otapull", OTA_PULL_STACK, nullptr, OTA_PULL_TASK_PRIO, nullptr, 0);
}

size_t json(char* out, size_t len) {
  const int n = locked() ? snprintf(out, len, "{\"p\":%u,\"boot\":%s}", g_pct, g_unconfirmed ? "true" : "false") : snprintf(out, len, "null");
  return n > 0 && static_cast<size_t>(n) < len ? n : 0;
}

bool cancel() {
  if (g_transfer) g_cancel = true;
  return g_transfer;
}

bool locked() { return g_unconfirmed || g_req == GRANTED || g_restart; }

void service() {
  if (g_req == ASKED) {
    const char* why = blocked();
    g_why = why ? why : "";
    Req r = ASKED;
    g_req.compare_exchange_strong(r, why ? DENIED : GRANTED);   // not if the web task has given up meanwhile
  }
  if (g_restart) {
    const uint32_t now = millis();
    if (!g_restartAt) g_restartAt = now ? now : 1;
    else if (now - g_restartAt > OTA_RESTART_MS) { vesc::release(); settings::service(true); ESP.restart(); }   // lets OK and the event line out; pending settings first
    return;
  }
  if (!g_unconfirmed) return;
  // Confirmed by flash_wlan.py, or (2026-12-05) by reaching vmrr.de again: either way it can be updated.
  if ((g_confirm || g_pullOk) && vesc::connected()) {
    if (esp_ota_mark_app_valid_cancel_rollback() == ESP_OK) {
      g_unconfirmed = false;
      evlog::add(g_confirm ? "ota firmware confirmed" : "ota firmware confirmed (vmrr.de reached)");
      if (g_try) { nvsPut("try", 0); g_try = 0; }
    }
  } else if (millis() > OTA_CONFIRM_MS) {
    evlog::add("ota not confirmed, back to the previous firmware");
    esp_ota_mark_app_invalid_rollback_and_reboot();
    // Only returns when there is no previous firmware: keep this one rather than none.
    esp_ota_mark_app_valid_cancel_rollback();
    g_unconfirmed = false;
    evlog::add("ota no previous firmware, this one stays");
  }
}

void netService(void (*serveWeb)()) {
  g_serveWeb = serveWeb;
  if (!KEY_OK) return;
  // The server socket is opened once the stand is in the home WLAN and closed on the access point.
  const bool want = net::online();
  if (want != g_open) { if (want) { g_srv.begin(); g_srv.setNoDelay(true); } else g_srv.end(); g_open = want; }
  if (!g_open) return;
  WiFiClient c = g_srv.available();
  if (!c) return;
  client(c);
  c.stop();
}

}  // namespace ota
