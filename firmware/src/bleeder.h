#pragma once
//
// Servo of the valve bleeder (docs/04-hardware.md §16), since 2026-12-03. Two positions: ZERO
// (bearing concentric, the valve is not touched) and PRESS (one push per wheel turn).
//
// Failing to ZERO: every press carries its own longest time, service() ends it by itself. At ZERO
// the signal is switched off after BLEED_SERVO_OFF_MS, so the servo does not hum next to the load
// cell during a measurement; at boot it is driven to ZERO once.
//
// The positions are taught at the stand (settings bleedZeroUs / bleedPressUs, since 2026-12-07;
// defaults BLEED_ZERO_US, BLEED_PRESS_US = 0 = not taught): until both are set positionsKnown() is
// false and the automatic series refuses. Setup -> Valve servo (step buttons store and move live,
// builder 2026-12-09), or the console: V<us> moves, V0 signal off, Vz<us> / Vp<us> store and move
// there (calc::bleedServoParse).
//
#include <Arduino.h>

namespace bleeder {

void begin();
void service();
bool positionsKnown();
void press(uint32_t maxMs);   // no effect without known positions
void zero();                  // any time, also when already there
bool pressed();
bool testUs(uint16_t us);     // console V: 0 = off; false = outside BLEED_US_MIN..MAX
uint16_t atUs();              // last pulse driven (0 = none since boot): Setup shows rest / press

}  // namespace bleeder
