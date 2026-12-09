#pragma once
//
// Setup test of the valve bleeder (builder 2026-12-09): let a given pressure drop out of the mounted
// wheel by the same method as the run's automatic pressure change. The drum runs to BLEED_KMH
// (state::startHold: with the lift the wheel is lifted first and lowered at LIFT_LOWER_KMH), then
// the shared dosing loop (bleeder::Doser) lets air out down to the AirSpy pressure at the start minus
// the delta, within BLEED_WIN_BAR, and the drum stops. Air volume from the ETRTO of the last run
// inputs (settings::runMeta), valve constant learned from the doses of this test only.
// Console Vb<bar> starts, Vx stops (also STOP of the stand).
#include <stdint.h>

namespace bleedtest {

enum Phase : uint8_t { IDLE, SPIN, DOSE };
bool start(float deltaBar);   // false with the reason in logger::lastNote()
void stop();
void service();
Phase phase();
float target();               // NAN until the pressure at the start is known
uint8_t doserPhase();         // bleeder::Doser ph while dosing (1 judge, 2 pulse, 3 pushed)

}  // namespace bleedtest
