#pragma once
//
// NETWORK MODE (2026-11-30): which WLAN the stand is in.
//
//   AUTARK  own access point WEBUI_SSID on 4.3.2.1, as since 2026-11-18 (docs/04-hardware.md §13).
//   HOME    joins the home WLAN (HOME_SSID / HOME_PASSWORD, secrets.h), the access point stays up next
//           to it (since 2026-12-11), and STAYS there, also
//           during a run: a lost link is reconnected, never replaced by the access point
//           (2026-11-30). Only if the home WLAN is not found within NET_STA_CONNECT_MS (start,
//           N1) the access point comes up as in AUTARK. From there the home WLAN is tried again
//           every NET_STA_RETRY_MS, but only
//           while no device is on the access point and the drum stands (state IDLE; an open
//           run wizard does not block it) -- the station's scan hops channels and would cut the
//           access point's clients off for a while.
//
// Both at once since 2026-12-11 (builder: the iPad straight on the stand, whatever the home WLAN does;
// until then only one, so that the iPad would not pick the access point and lose the internet). One
// radio: the access point runs on the home access point's channel and moves with it when the stand
// roams to the other home access point (its clients reconnect); both home access points on one fixed
// channel avoid that.
//
// In both the stand answers as WEBUI_HOSTNAME.local (mDNS), so the browser keeps one address.
// Online, NTP sets the wall clock (the browser still wins) and upload.h pushes the runs.
//
// Runs in the web task (core 0) like the web server; the main loop only requests a mode.
//
#include <Arduino.h>
#include <IPAddress.h>

namespace net {

enum Mode : uint8_t { AUTARK = 0, HOME = 1 };
enum Link : uint8_t { AP = 0, JOINING, STA };

void begin();             // from webui::begin(), before the web server starts
void service();           // web task only
bool requestMode(uint8_t m, const char** why);   // main loop (console N0/N1); stored in NVS
Mode mode();
Link link();
bool online();            // in the home WLAN with an address
bool homeConfigured();    // HOME_SSID set in secrets.h
size_t json(char* out, size_t n);   // the "net" object of /api/state, without the upload
IPAddress ip();           // 4.3.2.1 on the access point, the DHCP address at home
const char* linkName();   // "ap" | "joining" | "home"
int8_t rssi();            // dBm at home, 0 otherwise
uint8_t apClients();      // devices on the access point (up in both modes since 2026-12-11)
void internet(bool ok);   // upload / push / NTP: did the last connection to the internet work
bool fault();             // red LED: home WLAN without internet, fallback access point, AP failed
void printDiag();         // console i: link, BSSID, channel, power save, heap (main loop)
bool setSleep(bool on);   // console Ns0/Ns1: Wi-Fi modem sleep; off only with Bluetooth paused (Qp)

}  // namespace net
