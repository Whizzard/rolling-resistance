#include "statusled.h"
#include "config.h"
#include "webui.h"
#include "rawlog.h"
#include "net.h"

namespace statusled {

// Operator connection and raw-data recording (config.h, since 2026-11-26):
//   blinking slowly       -- nobody checks in (yet), dead man's switch open; the colour is the
//                            network (net.h, 2026-11-30): blue = own access point (autark),
//                            cyan = in the home WLAN, yellow = looking for the home WLAN or
//                            fell back to the access point
//   green steady          -- an operator computer checks in within LINK_TIMEOUT_MS
//   red blinking fast     -- raw data are recorded
//   red / blue alternating -- recording without an operator computer
//
// Written only when the colour changes. neopixelWrite() occupies the RMT and takes
// about 30 us; doing that on every loop pass would be a waste.

void begin() {
  neopixelWrite(PIN_STATUS_LED, 0, 0, 0);
}

void service() {
  const bool up  = webui::clientSeen() && webui::linkAlive();
  const bool rec = rawlog::active();
  const uint32_t t = millis();
  const bool fast = (t / STATUS_REC_BLINK_MS) % 2 == 0;
  const bool slow = (t / STATUS_BLINK_MS) % 2 == 0;
  constexpr uint8_t D = STATUS_LED_DIV;
  static const uint8_t OFF[3] = {0, 0, 0};
  const bool fallback = net::mode() == net::HOME && net::link() != net::STA;
  const uint8_t* waitRgb = fallback ? STATUS_RGB_FALLBACK : net::link() == net::STA ? STATUS_RGB_HOME : STATUS_RGB_AP;
  const uint8_t* c = OFF;
  if (rec && up)      { if (fast) c = STATUS_RGB_REC; }
  else if (rec)       { c = fast ? STATUS_RGB_REC : waitRgb; }
  else if (up)        { c = STATUS_RGB_LINK; }
  else if (slow)      { c = waitRgb; }
  const uint8_t r = c[0] / D, g = c[1] / D, b = c[2] / D;
  static uint32_t last = 0xFFFFFFFFu;
  const uint32_t rgb = (static_cast<uint32_t>(r) << 16) | (static_cast<uint32_t>(g) << 8) | b;
  if (rgb != last) { neopixelWrite(PIN_STATUS_LED, r, g, b); last = rgb; }
}

bool busy() { return false; }

}  // namespace statusled
