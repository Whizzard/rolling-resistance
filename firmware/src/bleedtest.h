#pragma once
//
// Setup test of the valve bleeder (builder 2026-12-09; a whole series since 2026-12-12): one pressure
// series' letting-down without measuring, with the run's parameters and method: start, end, step and
// window as in the run form, the same dosing loop (bleeder::Doser) and the same order: down to the
// start pressure first when the tire is above its window, then stage by stage (calc::bleedNext) to the
// end; the valve constant learned at the first dose goes on to the next stage as in a series. The
// drum runs to BLEED_KMH (state::startHold: with the lift the wheel is lifted first and lowered at
// LIFT_LOWER_KMH) and stops at the end. Air volume from the ETRTO of the last run inputs
// (settings::runMeta). Not as in a run: no warm-up and no measurement between the stages, so the
// tire stays cool. Every test is recorded in detail (builder 2026-12-12): a raw log of its own
// (rawlog, unless one is running already) with the AirSpy readings, the wheel edges, every valve
// pass and every judgement (bleeder::Doser::log), plus the judgements in events.log.
// Console Vb<start>,<end>,<step>,<win> starts (start empty = the tire as it is), Vx or the stand's
// STOP stop it quietly; any failure stops it with an URGENT push.
// Lift buttons, runs and m0/m1 are refused while it runs (console.cpp).
#include <stdint.h>

#include "bleeder.h"

namespace bleedtest {

enum Phase : uint8_t { IDLE, SPIN, DOSE };
// startBar NAN = the tire as it is; false with the reason in logger::lastNote()
bool start(float startBar, float endBar, float stepBar, float winBar);
void stop();
void service();
Phase phase();
float target();               // of the stage under way, NAN until the pressure at the start is known
uint8_t doserPhase();         // bleeder::Doser ph while dosing (1 judge, 2 pulse, 3 pushed)
float startBar();             // AirSpy pressure at the start, NAN until known
float endBar();               // of the test under way or the last
uint8_t stage();              // stages done (0 = going down to the start pressure or the first)
bool pre();                   // going down to the start pressure
const bleeder::Doser& doser();
uint32_t phaseS();            // s since the last dose ended (dosing) or the phase began

}  // namespace bleedtest
