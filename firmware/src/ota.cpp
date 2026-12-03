#include "ota.h"

#include <atomic>
#include <Update.h>
#include <WiFi.h>
#include <esp_ota_ops.h>
#include <mbedtls/md.h>
#include <mbedtls/sha256.h>

#include "brake.h"
#include "build_id.h"
#include "calc/otaline.h"
#include "calib.h"
#include "config.h"
#include "evlog.h"
#include "net.h"
#include "rawlog.h"
#include "relaytest.h"
#include "revsrc.h"
#include "run.h"
#include "speedctl.h"
#include "state.h"
#include "storage.h"
#include "tirepressure.h"
#include "upload.h"
#include "vesc/vesc.h"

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

constexpr bool KEY_OK = sizeof(OTA_KEY) > OTA_KEY_MIN_LEN;

// Why no update now, nullptr = fine. Main loop only.
const char* blocked() {
  if (g_unconfirmed) return "firmware not confirmed yet";
  if (run::busy()) return "run open";
  // Also while the drum coasts (builder 2026-12-03): nothing is driven, the restart only lets it coast on.
  if (state::phase() != state::IDLE && state::phase() != state::COAST) return "stand not idle";
  if (speedctl::running() || speedctl::slowingDown() || speedctl::crawling() || speedctl::breakingAway() || speedctl::learning() || vesc::driving())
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

bool readLine(WiFiClient& c, char* out, size_t n) {
  size_t k = 0;
  for (const uint32_t t0 = millis(); millis() - t0 < OTA_LINE_MS;) {
    const int ch = c.available() ? c.read() : -1;
    if (ch == '\n') { out[k] = '\0'; return true; }
    if (ch >= 0) { if (k + 1 >= n) return false; out[k++] = static_cast<char>(ch); }
    else if (!c.connected()) return false;
    else vTaskDelay(1);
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
const char* receive(WiFiClient& c, const calc::OtaCmd& cmd) {
  if (!Update.begin(cmd.size, U_FLASH)) return Update.errorString();
  say(c, "GO");
  static uint8_t buf[OTA_CHUNK];
  mbedtls_sha256_context h;
  mbedtls_sha256_init(&h);
  mbedtls_sha256_starts_ret(&h, 0);
  const char* why = nullptr;
  uint32_t left = cmd.size, last = millis();
  while (left && !why) {
    g_pct = static_cast<uint8_t>(100ULL * (cmd.size - left) / cmd.size);
    if (g_serveWeb) g_serveWeb();   // not nested: this task is not in a request here
    if (g_cancel) { why = "cancelled"; break; }
    const int av = c.available();
    if (av <= 0) {
      if (!c.connected()) why = "connection lost";
      else if (millis() - last > OTA_STALL_MS) why = "no data";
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
  if (!why && !calc::otaSame(sha, cmd.sha, sizeof(sha))) why = "checksum wrong";
  if (why) { Update.abort(); return why; }
  return Update.end() ? nullptr : Update.errorString();   // checks the image, then switches the slot
}

void put(WiFiClient& c, const calc::OtaCmd& cmd) {
  g_pct = 0;
  g_cancel = false;
  g_req = ASKED;
  for (const uint32_t t0 = millis(); g_req == ASKED && millis() - t0 < OTA_GRANT_MS;) vTaskDelay(1);
  Req r = ASKED;
  g_req.compare_exchange_strong(r, NONE);   // timed out: withdrawn, unless the answer came just now (then r holds it)
  if (r != GRANTED) {
    const char* why = r == DENIED ? g_why : "main loop busy";
    g_req = NONE;
    err(c, why);
    return;
  }
  evlog::add("ota start %lu bytes from %s", static_cast<unsigned long>(cmd.size), c.remoteIP().toString().c_str());
  g_transfer = true;
  // Bluetooth off as for the upload: internal RAM, and the WLAN gets the radio.
  const bool wasPaused = tirepressure::pauseRequested();
  tirepressure::pause(true);
  for (const uint32_t t0 = millis(); !tirepressure::paused() && millis() - t0 < UPLOAD_BLE_PAUSE_MS;) {
    if (g_serveWeb) g_serveWeb();
    vTaskDelay(pdMS_TO_TICKS(50));
  }
  const char* why = receive(c, cmd);
  g_transfer = false;
  if (why) {
    if (!wasPaused) tirepressure::pause(false);
    err(c, why);
    // Take what is still on its way: closing on unread data would reset the connection and lose the reason.
    for (const uint32_t t0 = millis(); c.connected() && millis() - t0 < OTA_LINE_MS;) {
      uint8_t junk[64];
      if (c.available() > 0) c.read(junk, sizeof(junk)); else vTaskDelay(1);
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
  if (!macOk(nonce, cmd)) { vTaskDelay(pdMS_TO_TICKS(OTA_DENY_MS)); err(c, "wrong key"); return; }
  if (cmd.put) { put(c, cmd); return; }
  if (strcmp(cmd.shaHex, elf) != 0) { err(c, "other firmware running"); return; }
  if (g_unconfirmed) {
    g_confirm = true;
    for (const uint32_t t0 = millis(); g_unconfirmed && millis() - t0 < OTA_GRANT_MS;) vTaskDelay(1);
    g_confirm = false;
    if (g_unconfirmed) { say(c, "ERR ", "controller not answering"); return; }   // the tool tries again
  }
  say(c, "OK");
}

}  // namespace

void begin() {
  esp_ota_img_states_t st;
  g_unconfirmed = esp_ota_get_state_partition(esp_ota_get_running_partition(), &st) == ESP_OK && st == ESP_OTA_IMG_PENDING_VERIFY;
  if (g_unconfirmed) evlog::add("ota new firmware, waiting for confirmation");
  if (!KEY_OK) Serial.println("# OTA: no OTA_KEY in secrets.h (or too short), off");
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
    else if (now - g_restartAt > OTA_RESTART_MS) { vesc::release(); ESP.restart(); }   // lets OK and the event line out
    return;
  }
  if (!g_unconfirmed) return;
  if (g_confirm && vesc::connected()) {
    if (esp_ota_mark_app_valid_cancel_rollback() == ESP_OK) { g_unconfirmed = false; evlog::add("ota firmware confirmed"); }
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
