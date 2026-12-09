#pragma once
//
// Setup test of the valve bleeder (builder 2026-12-09): let a given pressure drop out of the mounted
// wheel by the same method as the run's automatic pressure change. The drum runs to BLEED_KMH
// (state::startHold: with the lift the wheel is lifted first and lowered at LIFT_LOWER_KMH), then
// the shared dosing loop (bleeder::Doser) lets air out down to the AirSpy pressure at the start minus
// the delta, within BLEED_WIN_BAR, and the drum stops. Air volume from the ETRTO of the last run
// inputs (settings::runMeta); probe dose first, valve constant learned from this test's doses only.
// Console Vb<bar> starts, Vx or the stand's STOP stop it quietly; any failure stops it with an URGENT push.
// Lift buttons, runs and m0/m1 are refused while it runs (console.cpp).
#include <stdint.h>

#include "bleeder.h"

namespace bleedtest {

enum Phase : uint8_t { IDLE, SPIN, DOSE };
bool start(float deltaBar);   // false with the reason in logger::lastNote()
void stop();
void service();
Phase phase();
float target();               // NAN until the pressure at the start is known
uint8_t doserPhase();         // bleeder::Doser ph while dosing (1 judge, 2 pulse, 3 pushed)
float startBar();             // AirSpy pressure at the start, NAN until known
const bleeder::Doser& doser();
uint32_t phaseS();            // s since the last dose ended (dosing) or the phase began

}  // namespace bleedtest
