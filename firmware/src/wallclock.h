#pragma once
//
// Date and time from the web client: the stand has no clock of its own and no internet.
// The browser appends its local time in seconds to every state request
// (/api/state?now=...), from then on millis() keeps counting.
// Both from any task; the clock survives the wrap of millis() as long as now() is called at
// least once in 49.7 days (it is called every second).
//
#include <Arduino.h>

namespace wallclock {
void     set(uint32_t localEpochS);   // from the browser or NTP, local time in s since 1970
uint32_t now();                       // local time in s; 0 as long as no browser has been there
}  // namespace wallclock
