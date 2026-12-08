#pragma once
//
// Revolution source of the drum -- one interface, two sources.
//
// The state machine needs speed, revolutions and an angular position.
// There are two ways to get them, and they are NOT equivalent:
//
//   SRC_MARKS  the eight drum marks (speed.cpp). The right way: it measures the
//              drum itself, counts real revolutions (every 8th edge, so "10
//              revolutions" are ten real ones and the synchronous averaging really
//              cancels the rotational orders, docs/11-review.md K4), knows the
//              angular position and notices when it stands.
//   SRC_VESC   the controller speed, ERPM / MOTOR_POLE_PAIRS. Fallback as long as
//              the mark sensor delivers nothing. The revolutions are INTEGRATED
//              from it (up to one revolution off), and there is no angular position.
// A separate index Hall was never fitted and was removed on 2026-12-07.
//
// Which source applies is decided automatically: as soon as marks arrive, the
// marks apply. The source is in the JSON and in the log header -- whoever reads a measurement series later
// should not have to guess where the speed came from.
//
// angleReference() is the reason why this is a module of its own and not
// switching logic in state.cpp: without marks there are no angle bins, and a mark
// number computed from the controller speed would be an invented number.
//
#include <Arduino.h>

namespace revsrc {

enum Source : uint8_t { SRC_NONE = 0, SRC_MARKS, SRC_VESC };

void begin();
void service();            // cyclic, non-blocking

Source     source();
const char* sourceName();  // "marks" | "controller" | "none"
bool       angleReference();   // true ONLY with SRC_MARKS

float    revPerSec();      // drum; signed from the controller, NAN without any source
bool     standing();       // |revPerSec()| below STANDSTILL_RPS; false with NAN
float    kmh();
float    omega();          // rad/s
float    dvdtKmhS();       // over DVDT_WINDOW_MS, NAN until the window is full
uint32_t revCount();       // whole revolutions since begin()

// Consumed by the state machine: true exactly once per revolution.
bool consumeRevFlag();
// true if the revolutions come from a real sensor (the marks).
bool realRevolutions();

// Number of the last seen mark within the revolution. Without marks
// speed::marksPerRev(), and that is the invalid value for torque::accumulate().
uint8_t markIndexInRev();

}  // namespace revsrc
