#pragma once
//
// Servo of the valve bleeder (docs/04-hardware.md §16), since 2026-12-03. Two positions: ZERO
// (bearing concentric, the valve is not touched) and PRESS (one push per wheel turn).
//
// Failing to ZERO: every press carries its own longest time, service() ends it by itself. At ZERO
// the signal is switched off after BLEED_SERVO_OFF_MS, so the servo does not hum next to the load
// cell during a measurement; any other position is held (builder 2026-12-09); at boot it is driven
// to ZERO once. Setup and Manual have full control, also while the drum turns (builder 2026-12-09):
// only a run and the bleed test take it to ZERO when they start.
//
// The positions are taught at the stand (settings bleedZeroUs / bleedPressUs, since 2026-12-07;
// defaults BLEED_ZERO_US, BLEED_PRESS_US = 0 = not taught): until both are set positionsKnown() is
// false and the automatic series refuses. Setup -> Valve servo (step buttons store and move live,
// builder 2026-12-09), or the console: V<us> moves, V0 signal off, Vz<us> / Vp<us> store and move
// there (calc::bleedServoParse).
//
#include <Arduino.h>

#include "calc/bleed.h"

namespace bleeder {

void begin();
void service();
bool positionsKnown();
void press(uint32_t maxMs);   // no effect without known positions
void zero();                  // any time, also when already there
bool pressed();
bool testUs(uint16_t us);     // console V: 0 = off; false = outside BLEED_US_MIN..MAX
uint16_t atUs();              // last pulse driven (0 = none since boot): Setup shows rest / press
bool shot();                  // Manual Bleed (console Vo): pushed from one wheel pulse to the next; false = refused
bool shooting();

// The dosing loop at BLEED_KMH, ONE copy for the run (S_BLEED) and the Setup test (bleedtest.h; builder
// 2026-12-09: the same method as in the run). ph 1 judge after the AirSpy settles (calc::bleedStep),
// 2 wait for a wheel pulse, 3 valve pushed for b.turns turns. step() returns 1 done, -1 given up (why),
// 0 busy; judged is the outcome of a judgement made in this call (BLEED_WAIT: none), for the logs.
// The AirSpy silent while the valve is pushed: released and given up at
// once (nothing would stop an overshoot). Wait after a dose: settings::bleedWaitMs.
uint32_t maxMs(uint16_t turns);   // longest time for n wheel turns at BLEED_KMH, largest wheel, one spare
uint32_t lastSettleMs();          // AirSpy lag at the last judgement after a dose: dose end to steady value (0 = none yet)
struct Doser {
  calc::Bleed b;
  uint8_t ph = 0;
  uint32_t rev0 = 0, phMs = 0;
  calc::BleedOut judged = calc::BLEED_WAIT;
  const char* why = "";
  // c: the valve constant learned so far in this series, NAN = none: probe dose of one turn first.
  void arm(float target, float win, uint32_t now, float vol, float c) { calc::bleedArm(b, target, win, now, vol, c); ph = 1; phMs = now; }
  int8_t step(uint32_t now, uint32_t rev, float bar);
};

}  // namespace bleeder
