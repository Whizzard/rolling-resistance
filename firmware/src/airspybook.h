#pragma once
//
// AirSpy book (builder 2026-12-23): every sensor the stand ever heard, with the time it was last heard, and
// battery and pressure from its last connection or scan. /vmrr/airspy.csv on the SD, mirrored in the flash (like the
// calibration book): loaded from the flash at boot, merged with the card's at every SD mount, written to
// both when it changed -- the flash only at standstill (storage.h), the SD when its lock is free.
// Pure part: calc/airspybook.h. Shown and edited in Setup › AirSpy (/api/airspy, console Qd<name>).
//
// Main loop only, except json() (web task, copies under a lock).
//
#include <Arduino.h>

namespace airspybook {

void service();
void setupSeen();   // web task: an open Setup page reported in; the book is kept only then (AIRSPY_BOOK_SETUP_MS)
// Delete a sensor from the list (it comes back when connected again); false if unknown.
bool forget(const char* name);
// [[name, s since last heard | null, battery % | null, bar | null], ...], newest first.
void json(String& out);
// Counts up with every change of the list: the page fetches /api/airspy again.
uint16_t version();

}  // namespace airspybook
