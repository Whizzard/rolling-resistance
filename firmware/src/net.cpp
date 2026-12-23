#include "net.h"
#include "evlog.h"

#include <WiFi.h>
#include <esp_wifi.h>
#include <ESPmDNS.h>
#include <time.h>

#include "config.h"
#include "settings.h"
#include "state.h"
#include "wallclock.h"
#include "calc/json.h"

namespace net {
namespace {

const IPAddress AP_IP(WEBUI_AP_IP[0], WEBUI_AP_IP[1], WEBUI_AP_IP[2], WEBUI_AP_IP[3]);

volatile Link  g_link = AP;
volatile uint8_t g_req = 0xFF;   // mode requested by the main loop, 0xFF = none
uint32_t g_since = 0;            // JOINING: start; STA: when the link was lost (0 = up)
uint16_t g_lostTries = 0;   // rejoins since the home WLAN was lost
uint32_t g_lastTry = 0;          // last attempt at the home WLAN (0 = none yet)
uint32_t g_ntpAt = 0;
bool     g_ntpOn = false;
volatile bool g_joinFailed = false;
volatile bool g_apFailed = false;
volatile bool g_netBad = false;    // in the home WLAN, but the last connection to the internet failed

// Idle on a weak access point: scan for the home SSID now and then and move to a clearly stronger one
// (2026-12-10: after a drop the stand stayed on the far one at -79 dBm).
void roam(uint32_t now) {
  static uint32_t lastMs = 0;
  static bool scanning = false;
  if (scanning) {
    const int16_t n = WiFi.scanComplete();
    if (n == WIFI_SCAN_RUNNING) return;
    scanning = false;
    const int32_t cur = WiFi.RSSI();
    int best = -1;
    for (int16_t i = 0; i < n; i++)
      if (WiFi.SSID(i) == HOME_SSID && memcmp(WiFi.BSSID(i), WiFi.BSSID(), 6) != 0 && (best < 0 || WiFi.RSSI(i) > WiFi.RSSI(best))) best = i;
    if (best >= 0 && WiFi.RSSI(best) >= cur + NET_ROAM_GAIN_DB && state::phase() == state::IDLE) {
      evlog::add("wlan roam %d -> %d dBm (%s, channel %ld)", static_cast<int>(cur), static_cast<int>(WiFi.RSSI(best)),
                 WiFi.BSSIDstr(best).c_str(), static_cast<long>(WiFi.channel(best)));
      uint8_t bssid[6]; memcpy(bssid, WiFi.BSSID(best), 6);
      const int32_t ch = WiFi.channel(best);
      WiFi.scanDelete();
      WiFi.begin(HOME_SSID, HOME_PASSWORD[0] ? HOME_PASSWORD : nullptr, ch, bssid);
      return;
    }
    WiFi.scanDelete();
    return;
  }
  if (state::phase() != state::IDLE || WiFi.RSSI() >= NET_ROAM_RSSI_DBM || (lastMs && now - lastMs < NET_ROAM_CHECK_MS)) return;
  lastMs = now ? now : 1;
  scanning = WiFi.scanNetworks(true, false, false, NET_ROAM_SCAN_CH_MS, 0, HOME_SSID) == WIFI_SCAN_RUNNING;
}

void announce() {
  MDNS.end();
  if (MDNS.begin(WEBUI_HOSTNAME)) {
    MDNS.addService("http", "tcp", WEBUI_PORT);
    Serial.print("# mDNS: http://"); Serial.print(WEBUI_HOSTNAME); Serial.println(".local/");
  }
}

// The access point, also next to the home WLAN (builder 2026-12-11: the iPad straight on the stand, whatever
// the home WLAN does). Same SSID and address as autark; its channel follows the home access point's.
bool apUp() {
  WiFi.softAPConfig(AP_IP, AP_IP, IPAddress(255, 255, 255, 0));
  const char* pw = (sizeof(WEBUI_PASSWORD) > 8) ? WEBUI_PASSWORD : nullptr;  // <8 → open
  return WiFi.softAP(WEBUI_SSID, pw, WEBUI_CHANNEL, 0, WEBUI_MAX_CLIENTS);
}

void startAp() {
  WiFi.disconnect(false);          // the station only: the access point stays up for its clients
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(AP_IP, AP_IP, IPAddress(255, 255, 255, 0));
  const char* pw = (sizeof(WEBUI_PASSWORD) > 8) ? WEBUI_PASSWORD : nullptr;  // <8 → open
  const bool ok = WiFi.softAP(WEBUI_SSID, pw, WEBUI_CHANNEL, 0, WEBUI_MAX_CLIENTS);
  evlog::add("wlan access point \"%s\" channel %u %s %s ip=%s mac=%s", WEBUI_SSID, static_cast<unsigned>(WEBUI_CHANNEL),
             pw ? "WPA2" : "OPEN", ok ? "ok" : "FAILED", WiFi.softAPIP().toString().c_str(), WiFi.softAPmacAddress().c_str());
  g_apFailed = !ok;
  g_link = AP;
  announce();
}

void startJoin() {
  evlog::add("wlan joining \"%s\"", HOME_SSID);
  WiFi.mode(WIFI_AP_STA);
  if (!apUp()) { evlog::add("wlan access point FAILED next to home"); g_apFailed = true; } else g_apFailed = false;
  WiFi.setHostname(WEBUI_HOSTNAME);
  WiFi.setAutoReconnect(true);
  // Two access points carry the home SSID: the default fast scan takes the first one heard, and the
  // stand sat on the far one at -80 dBm (iPad could not connect, heap down to 5 kB; 2026-12-10).
  // Scan every channel and join the strongest, also on every reconnect.
  WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);
  WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);
  // Modem sleep stays ON: with BLE (AirSpy) running the WLAN driver aborts without it
  // ("Should enable WiFi modem sleep when both WiFi and Bluetooth are enabled", boot loop
  // 2026-11-30). It costs latency at home: the station wakes at the router's DTIM beacons.
  WiFi.begin(HOME_SSID, HOME_PASSWORD[0] ? HOME_PASSWORD : nullptr);
  g_link = JOINING;
  g_since = g_lastTry = millis();
  if (!g_lastTry) g_lastTry = 1;
}

// Local time in s since 1970 from broken-down local time (days from civil, H. Hinnant).
uint32_t localEpoch(const struct tm& t) {
  int y = t.tm_year + 1900; const unsigned m = t.tm_mon + 1, d = t.tm_mday;
  y -= m <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = static_cast<unsigned>(y - era * 400);
  const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  const long days = era * 146097L + static_cast<long>(doe) - 719468L;
  return static_cast<uint32_t>(days * 86400L + t.tm_hour * 3600L + t.tm_min * 60L + t.tm_sec);
}

void ntp() {
  if (!g_ntpOn) { configTzTime(NET_TZ, NET_NTP_SERVER); g_ntpOn = true; g_ntpAt = 0; }
  if (g_ntpAt && millis() - g_ntpAt < NET_NTP_RESYNC_MS) return;
  const time_t now = time(nullptr);
  if (now < static_cast<time_t>(WALLCLOCK_MIN_EPOCH)) return;   // not synced yet
  struct tm lt; localtime_r(&now, &lt);
  wallclock::set(localEpoch(lt));
  g_ntpAt = millis(); if (!g_ntpAt) g_ntpAt = 1;
  g_netBad = false;
  evlog::add("ntp wall clock set");
}

bool homeWanted() { return settings::netMode() == HOME && homeConfigured(); }

void onEvent(arduino_event_id_t ev, arduino_event_info_t info) {
  switch (ev) {
    case ARDUINO_EVENT_WIFI_AP_STACONNECTED:
      Serial.print("# WLAN: client connected, now "); Serial.println(WiFi.softAPgetStationNum()); break;
    case ARDUINO_EVENT_WIFI_AP_STADISCONNECTED:
      Serial.print("# WLAN: client disconnected, now "); Serial.println(WiFi.softAPgetStationNum()); break;
    case ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED:
      Serial.println("# WLAN: address assigned via DHCP"); break;
    case ARDUINO_EVENT_WIFI_STA_GOT_IP:
      evlog::add("wlan home ip=%s rssi=%d", WiFi.localIP().toString().c_str(), static_cast<int>(WiFi.RSSI())); break;
    case ARDUINO_EVENT_WIFI_STA_DISCONNECTED: {
      // Every disconnect with the driver's reason (wifi_err_reason_t: 2 auth expired, 15 4-way
      // handshake timeout = wrong password, 200 beacon timeout = out of range, 201 no AP found).
      // While joining the driver retries on its own and repeats it: only the first one counts.
      const uint8_t r = info.wifi_sta_disconnected.reason;
      static uint8_t lastR = 0; static uint32_t lastMs = 0;
      if (r != lastR || millis() - lastMs > NET_STA_CONNECT_MS) evlog::add("wlan %s reason=%u rssi=%d", g_link == STA ? "lost" : "join failed", static_cast<unsigned>(r), static_cast<int>(info.wifi_sta_disconnected.rssi));
      lastR = r; lastMs = millis();
      break; }
    default: break;
  }
}


}  // namespace

void begin() {
  WiFi.persistent(false);
  WiFi.onEvent(onEvent);
  if (homeWanted()) startJoin(); else startAp();
}

void service() {
  const uint32_t now = millis();
  if (g_req != 0xFF) {
    const uint8_t m = g_req; g_req = 0xFF;
    if (m == HOME && g_link == AP) startJoin();            // asked for: also with a client on the AP
    else if (m == AUTARK && g_link != AP) startAp();
    return;
  }
  const bool up = WiFi.status() == WL_CONNECTED;
  switch (g_link) {
    case JOINING:
      if (up) { g_link = STA; g_since = 0; g_joinFailed = false; g_netBad = false; announce(); ntp(); }
      else if (now - g_since > NET_STA_CONNECT_MS) {
        evlog::add("wlan home not found, access point");
        g_joinFailed = true;
        startAp();
      }
      break;
    case STA:
      if (up) {
        if (g_lostTries) evlog::add("wlan home back after %u rejoins", static_cast<unsigned>(g_lostTries));
        g_since = 0; g_lostTries = 0; ntp(); roam(now);
      }
      // Lost: stay in the home WLAN, no access point, which would only cut the stand off from home
      // (builder, 2026-11-30). The driver's auto-reconnect alone is not enough: on 2026-12-23 the stand sat
      // 30 min at status 6 (disconnected) during a run, one WiFi.reconnect() after 30 s had not helped. So:
      // every NET_STA_LOST_MS a full rejoin (begin again), logged at tries 1, 2, 4, 8, ...
      else if (!g_since) g_since = now ? now : 1;
      else if (now - g_since > NET_STA_LOST_MS) {
        g_lostTries++;
        if ((g_lostTries & (g_lostTries - 1)) == 0)
          evlog::add("wlan home gone, rejoin %u (status %d)", static_cast<unsigned>(g_lostTries), static_cast<int>(WiFi.status()));
        WiFi.disconnect(false, false);
        WiFi.begin(HOME_SSID, HOME_PASSWORD[0] ? HOME_PASSWORD : nullptr);
        g_since = now ? now : 1;
      }
      break;
    case AP:
      // Drum at standstill is enough: an open run wizard waits for the builder, who sits at home
      // and cannot reach the access point anyway (stuck on the AP after a link loss, 2026-11-30).
      if (homeWanted() && (!g_lastTry || now - g_lastTry > NET_STA_RETRY_MS) && WiFi.softAPgetStationNum() == 0
          && state::phase() == state::IDLE)
        startJoin();
      break;
  }
}

bool requestMode(uint8_t m, const char** why) {
  if (m > HOME) { *why = "N0 autark, N1 home"; return false; }
  if (m == HOME && !homeConfigured()) { *why = "No home WLAN in secrets.h"; return false; }
  if (state::phase() != state::IDLE) { *why = "Not while turning"; return false; }
  settings::setNetMode(m);
  g_req = m;
  return true;
}

Mode mode() { return static_cast<Mode>(settings::netMode()); }
Link link() { return g_link; }
bool online() { return g_link == STA && WiFi.status() == WL_CONNECTED; }
bool homeConfigured() { return HOME_SSID[0] != '\0'; }
void internet(bool ok) { g_netBad = !ok; }
void printDiag() {
  wifi_ps_type_t ps = WIFI_PS_NONE; esp_wifi_get_ps(&ps);
  Serial.printf("# Net      link %s | status %d | ip %s | bssid %s | channel %ld | rssi %d | sleep %s | internet %s\n",
                linkName(), static_cast<int>(WiFi.status()), ip().toString().c_str(), WiFi.BSSIDstr().c_str(),
                static_cast<long>(WiFi.channel()), static_cast<int>(WiFi.RSSI()),
                ps == WIFI_PS_NONE ? "off" : ps == WIFI_PS_MIN_MODEM ? "min-modem" : "max-modem", g_netBad ? "FAILED" : "ok");
  Serial.printf("#          heap %u free, %u min, %u largest | psram %u free\n",
                static_cast<unsigned>(ESP.getFreeHeap()), static_cast<unsigned>(ESP.getMinFreeHeap()),
                static_cast<unsigned>(ESP.getMaxAllocHeap()), static_cast<unsigned>(ESP.getFreePsram()));
}
bool setSleep(bool on) {
  const esp_err_t e = esp_wifi_set_ps(on ? WIFI_PS_MIN_MODEM : WIFI_PS_NONE);
  evlog::add("wlan sleep %s: %s", on ? "on" : "off", esp_err_to_name(e));
  return e == ESP_OK;
}
bool fault() {
  if (g_link == AP) return g_apFailed || mode() == HOME;   // home WLAN wanted, but on the fallback
  return g_apFailed || (g_link == STA && g_netBad && WiFi.status() == WL_CONNECTED);
}

size_t json(char* out, size_t n) {
  char ssid[2 * sizeof(HOME_SSID) + 4];
  calc::jsonStr(ssid, sizeof(ssid), HOME_SSID);
  size_t k = snprintf(out, n, "{\"mode\":%u,\"link\":\"%s\",\"ip\":\"%s\",\"home\":%s,\"ssid\":%s,\"fail\":%s,\"rssi\":%d,\"host\":\"%s\"}",
    static_cast<unsigned>(mode()), linkName(), ip().toString().c_str(), homeConfigured() ? "true" : "false", ssid,
    g_joinFailed ? "true" : "false", static_cast<int>(rssi()), WEBUI_HOSTNAME);
  return k < n ? k : 0;
}
IPAddress ip() { return g_link == AP ? WiFi.softAPIP() : WiFi.localIP(); }
const char* linkName() { return g_link == AP ? "ap" : g_link == JOINING ? "joining" : "home"; }
uint8_t apClients() { return WiFi.softAPgetStationNum(); }
int8_t rssi() { return online() ? static_cast<int8_t>(WiFi.RSSI()) : 0; }

}  // namespace net
