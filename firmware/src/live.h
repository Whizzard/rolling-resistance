#pragma once
// Live values at steady speed: torque, power loss and Crr, averaged over
// LIVE_WINDOW_MS and corrected for idle and wheel losses (config.h STEADY_*).
// Part of main.cpp until 2026-11-25.
#include <Arduino.h>

#include "calc/armcheck.h"
#include "run.h"

namespace live {

struct Result { float mNm, pW, crr; bool corrected; uint16_t n; float dvdtNet; bool wheelCorrected; };   // corrected: idle loss subtracted, wheelCorrected: wheel loss

void   service(bool newSample);   // every pass; newSample: a new cell value is available
Result result();                  // all NAN while not steady, not calibrated or window empty
bool   steady();                  // speed counts as steady
// Load arm on its stop (calc/armcheck.h, 2026-11-29): last window of raw cell torque against
// kt·I_motor at steady speed. bad: ARM_BAD_WINDOWS windows in a row outside the band.
// seq counts the evaluated windows.
struct Arm { float ratio, sdNm; bool bad; uint32_t seq; };
Arm    arm();
// End-stop test (calc::StopTest) in every spin-up, guided or manual (builder 2026-12-03).
// Result of the last or current one; seq counts the finished ones.
enum SpinState : uint8_t { SPIN_NONE, SPIN_RUNNING, SPIN_OK, SPIN_BAD, SPIN_NOT_JUDGED };
struct Spin { SpinState st; float ratio, peakPct; uint16_t blocks; uint32_t seq; };   // ratio: lowest block cell/motor
const Spin& spin();
bool   armOnStop();               // finding of the spin-up under way: state.cpp stops the drive
void   armClear();                // forget (start of a run)
bool   forRun(run::LiveVals& out);// live values for the guided measurement run (run.h)

}  // namespace live
