#include "net.h"

#include <WiFi.h>
#include <ESPmDNS.h>
#include <time.h>

#include "config.h"
#include "settings.h"
#include "run.h"
#include "state.h"
#include "wallclock.h"
#include "calc/json.h"

namespace net {
namespace {

const IPAddress AP_IP(WEBUI_AP_IP[0], WEBUI_AP_IP[1], WEBUI_AP_IP[2], WEBUI_AP_IP[3]);

volatile Link  g_link = AP;
volatile uint8_t g_req = 0xFF;   // mode requested by the main loop, 0xFF = none
uint32_t g_since = 0;            // JOINING: start; STA: when the link was lost (0 = up)
uint32_t g_lastTry = 0;          // last attempt at the home WLAN (0 = none yet)
uint32_t g_ntpAt = 0;
bool     g_ntpOn = false;
volatile bool g_joinFailed = false;

void announce() {
  MDNS.end();
  if (MDNS.begin(WEBUI_HOSTNAME)) {
    MDNS.addService("http", "tcp", WEBUI_PORT);
    Serial.print("# mDNS: http://"); Serial.print(WEBUI_HOSTNAME); Serial.println(".local/");
  }
}

void startAp() {
  WiFi.disconnect(true);
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(AP_IP, AP_IP, IPAddress(255, 255, 255, 0));
  const char* pw = (sizeof(WEBUI_PASSWORD) > 8) ? WEBUI_PASSWORD : nullptr;  // <8 → open
  const bool ok = WiFi.softAP(WEBUI_SSID, pw, WEBUI_CHANNEL, 0, WEBUI_MAX_CLIENTS);
  Serial.print("# softAP(\""); Serial.print(WEBUI_SSID);
  Serial.print("\", channel "); Serial.print(WEBUI_CHANNEL);
  Serial.print(pw ? ", WPA2" : ", OPEN");
  Serial.print(") = "); Serial.print(ok ? "ok" : "FAILED");
  Serial.print("  IP "); Serial.print(WiFi.softAPIP());
  Serial.print("  MAC "); Serial.println(WiFi.softAPmacAddress());
  g_link = AP;
  announce();
}

void startJoin() {
  Serial.print("# WLAN: joining \""); Serial.print(HOME_SSID); Serial.println("\"");
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(WEBUI_HOSTNAME);
  WiFi.setAutoReconnect(true);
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
  Serial.println("# NTP: wall clock set");
}

bool homeWanted() { return settings::netMode() == HOME && homeConfigured(); }

void onEvent(arduino_event_id_t ev, arduino_event_info_t) {
  switch (ev) {
    case ARDUINO_EVENT_WIFI_AP_STACONNECTED:
      Serial.print("# WLAN: client connected, now "); Serial.println(WiFi.softAPgetStationNum()); break;
    case ARDUINO_EVENT_WIFI_AP_STADISCONNECTED:
      Serial.print("# WLAN: client disconnected, now "); Serial.println(WiFi.softAPgetStationNum()); break;
    case ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED:
      Serial.println("# WLAN: address assigned via DHCP"); break;
    case ARDUINO_EVENT_WIFI_STA_GOT_IP:
      Serial.print("# WLAN: home, IP "); Serial.println(WiFi.localIP()); break;
    case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
      if (g_link == STA) Serial.println("# WLAN: home link lost");
      break;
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
      if (up) { g_link = STA; g_since = 0; g_joinFailed = false; announce(); ntp(); }
      else if (now - g_since > NET_STA_CONNECT_MS) {
        Serial.println("# WLAN: home not found, access point");
        g_joinFailed = true;
        startAp();
      }
      break;
    case STA:
      if (up) { g_since = 0; ntp(); }
      else if (!g_since) g_since = now ? now : 1;
      else if (now - g_since > NET_STA_LOST_MS) { Serial.println("# WLAN: home gone, access point"); startAp(); }
      break;
    case AP:
      if (homeWanted() && (!g_lastTry || now - g_lastTry > NET_STA_RETRY_MS) && WiFi.softAPgetStationNum() == 0
          && !run::busy() && state::phase() == state::IDLE)
        startJoin();
      break;
  }
}

bool requestMode(uint8_t m, const char** why) {
  if (m > HOME) { *why = "N0 autark, N1 home"; return false; }
  if (m == HOME && !homeConfigured()) { *why = "No home WLAN in secrets.h"; return false; }
  if (run::busy() || state::phase() != state::IDLE) { *why = "Not during a run"; return false; }
  settings::setNetMode(m);
  g_req = m;
  return true;
}

Mode mode() { return static_cast<Mode>(settings::netMode()); }
Link link() { return g_link; }
bool online() { return g_link == STA && WiFi.status() == WL_CONNECTED; }
bool homeConfigured() { return HOME_SSID[0] != '\0'; }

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
int8_t rssi() { return online() ? static_cast<int8_t>(WiFi.RSSI()) : 0; }

}  // namespace net
