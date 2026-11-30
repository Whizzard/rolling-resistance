#include "statusled.h"
#include "config.h"
#include "webui.h"
#include "net.h"

namespace statusled {

// Network only (builder, 2026-11-30), first match wins:
//   green steady   -- a browser checks in within LINK_TIMEOUT_MS
//   red steady     -- network fault: home WLAN without internet, fell back to the access point
//                     although the home WLAN is wanted, or the access point did not start
//   blue blinking  -- looking for the home WLAN
//   blue steady    -- WLAN up (home WLAN, or the own access point in autark mode)
// Nothing about the drum or the raw data any more.
//
// Written only when the colour changes. neopixelWrite() occupies the RMT and takes
// about 30 us; doing that on every loop pass would be a waste.

void begin() {
  neopixelWrite(PIN_STATUS_LED, 0, 0, 0);
}

void service() {
  static const uint8_t OFF[3] = {0, 0, 0};
  const bool blink = (millis() / STATUS_BLINK_MS) % 2 == 0;
  const uint8_t* c = STATUS_RGB_WLAN;
  if (webui::clientSeen() && webui::linkAlive()) c = STATUS_RGB_LINK;
  else if (net::fault())                         c = STATUS_RGB_FAULT;
  else if (net::link() == net::JOINING || (net::link() == net::STA && !net::online())) c = blink ? STATUS_RGB_WLAN : OFF;   // looking / reconnecting
  constexpr uint8_t D = STATUS_LED_DIV;
  const uint8_t r = c[0] / D, g = c[1] / D, b = c[2] / D;
  static uint32_t last = 0xFFFFFFFFu;
  const uint32_t rgb = (static_cast<uint32_t>(r) << 16) | (static_cast<uint32_t>(g) << 8) | b;
  if (rgb != last) { neopixelWrite(PIN_STATUS_LED, r, g, b); last = rgb; }
}

bool busy() { return false; }

}  // namespace statusled
