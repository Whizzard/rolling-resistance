#pragma once
//
// Status LED of the DevKit -- addressable RGB LED (WS2812) on PIN_STATUS_LED.
//
// It shows the NETWORK, nothing else (builder, 2026-11-30): green browser connected, red
// network fault (no internet, fallback AP), blue blinking looking for the WLAN, blue steady
// WLAN up. statusled.cpp has the details.
//
#include <Arduino.h>

namespace statusled {

void begin();    // LED off
void service();  // call cyclically; non-blocking
bool busy();     // always false; kept for the caller

}  // namespace statusled
