#pragma once
//
// State machine of the test stand.
//
//   IDLE ──t──> TARE ──> IDLE
//   IDLE ──m0/m1/run──> SPINUP ──> SETTLE ──> POINT ──┐
//                          ^                          │ next plateau
//                          └──────────────────────────┘
//                                       │ done
//                                       v
//                         COAST ──> IDLE   (or HOLD: sequence without coastAtEnd)
//   IDLE/HOLD ──startHold──> HOLD (driving at a target, nothing measured; run.cpp ends it)
//   IDLE ──u──> WIZ_SPINUP ──> WIZ_LIFT ──> SPINUP ... (idle-loss run, wheel lifted)
//
//   From any state on a fault: FAULT. It holds while the drum turns and clears itself
//   FAULT_CLEAR_STILL_MS after a MEASURED standstill; 'q' acknowledges early, also only at
//   standstill. No drive starts while it stands (speedctl::setTargetKmh).
//
// Measurement happens exclusively in state POINT, on a speed plateau and over a
// whole number of drum revolutions. Rationale:
// docs/09-measurement-theory.md §1.7 and §3.5.
//
#include <Arduino.h>
#include "calc/runtime.h"

namespace state {

enum Phase : uint8_t { IDLE = 0, TARE, SPINUP, SETTLE, POINT, COAST, FAULT,
                       WIZ_SPINUP, WIZ_LIFT, HOLD };
enum RunMode : uint8_t { RUN_NONE = 0, RUN_BASELINE, RUN_MEASURE };

// SEQUENCES (since 2026-11-23, for the guided measurement run in run.h): a run is
// a list of speeds with pointsPer measurement points each. Every finished point
// goes with its spread to onPoint; at the end onDone(true). With coastAtEnd the
// drum then coasts down (commands m0/m1), otherwise it stays at the last speed in
// HOLD, and the caller decides.
// HOLD is "driving with a setpoint, but not in a run": the shutdown criteria apply,
// nothing is measured. Warm-up of the measurement run.
struct PointStats {
  float    v;        // km/h, mean of the revolutions
  float    vSd;      // km/h, spread of the revolution means
  float    raw;      // counts, mean
  float    mNm;      // Nm, CORRECTED for inertia: mRawNm - mInertNm. NAN without calibration
  float    mRawNm;   // Nm, as measured
  float    mInertNm; // Nm, J_eff * net dw/dt over the point (docs/12 K1)
  float    dvdtNet;  // km/h/s, slope of the regression line v(t) over the point
  float    sdNm;     // Nm, spread of the revolution means (type A)
  float    rippleNm; // Nm, peak-to-peak of the single values in the point (ripple)
  float    uSyncNm;  // Nm, residual error of the averaging without a real index: ripple/2/revs, otherwise 0
  float    dvdtMax;  // km/h/s, largest acceleration during the point (diagnostics)
  float    imot, vin, tfet, tmot;
  uint8_t  revs, plateau, k;   // k: point within the plateau, from 0
  bool     ok;       // inertia residual < POINT_INERT_RESID_MAX (baseline: |dvdtNet| < limit), at target, no controller fault
  bool     realRevs; // revolutions from a real sensor
  uint32_t tMs;
  float    sps;      // load-cell values per second over the point (calc/ratewatch.h)
  uint32_t loopMs;   // longest main-loop round during the point, ms
  const char* loopSect;   // longest timed loop section during the point
  uint32_t loopSectMs;    // ... and its time, ms
};
typedef void (*PointFn)(const PointStats&);
typedef void (*SeqDoneFn)(bool completed);
bool startSequence(RunMode mode, const float* kmh, uint8_t n, uint8_t pointsPer,
                   bool coastAtEnd, PointFn onPoint, SeqDoneFn onDone);
bool liftStaging();            // the wheel lift is still bringing the wheel to where a drive wants it (lift.h)
bool startHold(float kmh);     // from IDLE or HOLD; false with the reason in logger::lastNote()
void tireWatch(bool on);       // tire watch on/off (run.cpp: wheel on the driven drum), calc/tirewatch.h
void tireWatchNewRun();        // next arming starts with a new pressure/circumference reference

// WIZARD spin-down + idle loss (config.h WIZ_*): startWizard() runs the drum up to
// WIZ_KMH with the wheel resting (WIZ_SPINUP), then waits for the lift (WIZ_LIFT):
// if the wheel turns slower than it would via the drum, it is lifted. Then the wheel
// spin-down (wheel::spindownBegin) AND the idle-loss run over all plateaus begin --
// the drum is in exactly the state that run needs. Both models are stored at the
// end. wizardStep() for the user interface (JSON "wiz", mirrored as WIZ in index.html), WizStep.
// With callbacks (guided measurement run, run.cpp step 6): the idle-loss points go
// to onPoint, the end to onDone, and the drum then stays in HOLD instead of coasting
// down -- the caller brakes. Without callbacks as before (Setup).
// kmh/n: the plateaus of the guided run (its speed choice); null = all Setup speeds.
void startWizard(PointFn onPoint = nullptr, SeqDoneFn onDone = nullptr, const float* kmh = nullptr, uint8_t n = 0);
enum WizStep : uint8_t { WS_OFF = 0, WS_SPINUP = 1, WS_LIFT = 2, WS_COAST = 3, WS_DONE = 4, WS_ABORTED = 9 };   // 3: spin-down and idle loss running
uint8_t wizardStep();
void wizardAck();      // acknowledge step 4

void begin();
void service();

Phase phase();
// Dead-man (builder 2026-12-09): only manual driving needs the operator's page. A guided run, the bleed test
// and a measuring sequence (m0/m1) go on without it; the emergency stop stays. operatorGone() = page silent
// past LINK_TIMEOUT_MS while driving by hand.
bool unattended();
bool operatorGone();
const char* name();
RunMode runMode();

// Runs
void startBaseline();   // wheel LIFTED — idle-loss curve
void startMeasure();    // wheel resting — measurement
void startTare();       // only at standstill
void stopRun();         // end and BRAKE (relay; without RELAY_BRAKE_WIRED controller 20 A)
const char* stopWhy();   // reason when the state machine stopped a sequence itself (point timeout), else nullptr; read once
void coastRun();        // end and release — drum coasts down freely
void clearFault();      // only at standstill

// Parameters from the operator
void setLoadN(float n);
float loadN();

// Progress (for display)
uint8_t plateauIndex();
uint32_t plateauChangeMs();     // millis() of the last plateau change (sequence start included)
// Machine-time samples of the guided run (calc/runtime.h, 2026-11-29): run.cpp resets them at
// the run start, adds the warm-up and commits them at the end of a completed run.
calc::RunTimes& runTimes();
void runTimesReset();
uint8_t pointIndex();          // point within the plateau, from 0
uint8_t seqLength();           // speeds of the running sequence
uint8_t pointsPerPlateau();
uint32_t settleElapsedMs();    // in SETTLE: since the start of settling
uint8_t revsInPoint();

const char* faultReason();
constexpr const char* FAULT_TIRE_PRESSURE = "FAULT: tire pressure drop";   // the run handles it itself (run.cpp pressureLost)

}  // namespace state
