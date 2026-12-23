#pragma once
//
// GUIDED MEASUREMENT RUN ("Measurement" on the measurement page), since 2026-11-23.
//
// Steps, rationale in docs/11-review.md §3 (numbers fixed, UI and protocols use them):
//
//   A Preparation (hands)        1 Create run  3 System check  4 Zeroing (wheel lifted, rotor
//                                free)  6 Idle-loss and wheel model (one spin-down)
//                                7 Wheel model (only when missing)  8 Wheel placed
//   B Measurement drive (alone)  9 Warm-up  10 Reference point + plateaus
//                                11 Reference point after  12 Stopping
//                                15 Next pressure, 16 letting air out (pressure series)
//   C Completion                 13 Zero point + idle-loss post-run (optional)  14 Report
//
// 2 (visual inspection, dropped 2026-11-29) and 5 (load-cell end stop, dropped 2026-11-28: the
// stop is checked in every spin-up, live.h) are never entered; nor is the quarter-turn zero
// check that followed step 4 until 2026-11-28.
//
// Since 2026-11-24 (docs/11-review.md): every point is corrected for J*dw/dt, the
// reference point (the selected speed nearest WARMUP_KMH, 2026-12-08) is driven right after the warm-up and after the
// plateaus (anchor drift over the whole measurement drive), pressure and tire
// temperature come with every point from the AirSpy, and the uncertainty per plateau
// uses the pooled spread of all plateaus.
//
// Everything that needs hands comes before the warm-up. After that the stand runs
// without an operator, and at the end report (.md) and data (.csv) are in the flash
// (LittleFS, /runs/<id>.*), retrievable via the user interface.
//
// The run sits ABOVE the state machine (state.h): it starts sequences and gets every
// measurement point back with its spread. Everything that deviates during the run
// becomes a numbered warning (W01 ...) in the report; none of it disappears in the
// console.
//
// Commands (console and user interface, prefix 'R'):
//   R          start               Rk  main button of the step (Continue, Confirmed, New)
//   Rs         secondary button (Skip, Adopt)
//   Rn         Again (end stop, zero, system check)
//   Rb         Back, one preparation step (only while nothing is driving)
//   Rw         Wake the AirSpy: step 1 with the lift, the wheel turns on the drum until it reports
//   Rx         abort and close
//   Rm<k>=<v>  metadata: t tire, w wheel, b pressure bar, c room °C (start),
//              e room °C (end), p position of the sliding weight mm (-> wheel load from
//              the lever balance, settings::loadFromPosN), l wheel load MEASURED kg
//              (hanging scale, overrides the calculation, empty = calculation), n note,
//              d Unix time s, z pressure series 0/1, f end pressure bar (automatic series,
//              empty = by hand), g pressure step bar, j window +- bar
//
#include <Arduino.h>
#include "config.h"
#include "bleeder.h"

namespace run {

// Sizes of the run record (run.cpp). Public because they bound the answer of json().
constexpr uint8_t CHECK_N     = 14;    // system-check lines
constexpr uint8_t CHECK_VAL_LEN = 160; // text of one check line
constexpr uint8_t WARN_N      = 16;    // warnings per run
constexpr uint8_t WARN_LEN    = 120;   // text of one warning
constexpr uint8_t WARM_N      = WARMUP_MS / WARMUP_SERIES_STEP_MS + 1;   // warm-up values (every minute, in a series' later stages every 30 s)
constexpr uint8_t PRE_N       = PLATEAU_MAX * RUN_BASELINE_POINTS;   // idle-loss points pre and post
constexpr uint8_t MEAS_N      = PLATEAU_MAX * RUN_POINTS_PER_PLATEAU >= RUN_REF_ONLY_POINTS ? PLATEAU_MAX * RUN_POINTS_PER_PLATEAU : RUN_REF_ONLY_POINTS;

// Longest answer of json(), bytes: every list full, every number at its widest. Per entry the
// bytes it prints at most (a measured point with Crr and power about 110, strings escaped
// twice their length). The buffer of /api/run (webui.cpp) is this big; json() falls back to
// a minimal object should it ever not fit (review 2026-12-06: 16384 B were short of ~17 kB).
constexpr size_t JSON_FIXED_MAX  = 4096;   // step texts, buttons, meta, scalars, file URLs
constexpr size_t JSON_POINT_MAX  = 160;    // [v,k,M,sd,Crr raw,Crr corr,ok,M_inert,dv/dt,P,bar,T,T_fet,T_mot]
constexpr size_t JSON_ROW_MAX    = 96;     // a warm-up minute, a plateau result, a post-run line
constexpr size_t JSON_TRACE_MAX  = 12;     // one raw-value deviation of the zero trace
constexpr size_t JSON_MAX = JSON_FIXED_MAX
    + (2 * PRE_N + 2 * MEAS_N + 2 * RUN_POINTS_PER_PLATEAU) * JSON_POINT_MAX
    + (WARM_N + 2 * PLATEAU_MAX) * JSON_ROW_MAX
    + WARN_N * (2 * WARN_LEN + 4) + CHECK_N * (2 * CHECK_VAL_LEN + 2 * JSON_ROW_MAX)
    + TRACE_N * JSON_TRACE_MAX;

// Live values come from main.cpp (power loss and Crr at steady speed).
struct LiveVals { float mNm, pW, crr; bool corr, corrW; };   // corr: idle loss subtracted, corrW: wheel loss
typedef bool (*LiveFn)(LiveVals& out);

void begin(LiveFn live);
void service();                       // cyclic, non-blocking

bool command(const char* text);       // everything after the 'R'; false = refused
bool active();                        // step 1..14 or abort visible
// A run that is still measuring: active() minus the report / abort page at the end.
// Downloads, the SD listing, formatting and the raw log go by this (2026-11-26).
bool busy();
bool pendulumOk();                   // nothing turns: no run, or a run still in step 1 (the wheel's J is measured there, 2026-12-15)
bool bleeding();   // step S_BLEED: the dosing loop owns the valve servo
const char* id();                     // run id = session directory under storage::ROOT_DIR, "" if none
// Earlier runs of this run's tire at its cold pressure (refruns.h), for /api/refs; web task.
void refsJson(char* buf, size_t n);
uint8_t step();                       // 0 off, 1..14, 99 aborted
const bleeder::Doser* doser();         // the dosing loop while the automatic pressure change runs, else nullptr

// State of the run for /api/run, JSON into the buffer (JSON_MAX is always enough).
// The steps of the guided run, name and number, in ONE place (2026-12-06): the enum in
// run_internal.h, the "steps" object of /api/state ui and /api/status (stepsJson), and through it
// the page and tools/fake_stand.py. S_PRESSURE: pressure series (2026-11-30), S_BLEED: automatic
// (2026-12-03). VISUAL and CTRL are never entered any more; their numbers stay.
#define RUN_STEPS(X) X(OFF, 0) X(META, 1) X(VISUAL, 2) X(CHECKS, 3) X(TARE, 4) X(CTRL, 5) X(BASE, 6) \
  X(WHEEL, 7) X(READY, 8) X(WARMUP, 9) X(PLATEAUS, 10) X(ANCHOR, 11) X(STOP, 12) X(POST, 13)          \
  X(REPORT, 14) X(PRESSURE, 15) X(BLEED, 16) X(ABORT, 99)
void stepsJson(char* buf, size_t len);   // {"OFF":0,"META":1,...}
void json(char* buf, size_t len);
// Pressure and drum speed of the open run (builder 2026-12-12): {"ms":RUN_HIST_MS,"d":[[s,bar,kmh,step],...]},
// s from the run's start, bar null without a fresh AirSpy value; at most RUN_HIST_SEND_N points.
void histJson(char* buf, size_t len);
constexpr size_t HIST_JSON_MAX = 64 + RUN_HIST_SEND_N * 28;
void statusJson(char* buf, size_t len);   // short, for the viewers (/api/status)

}  // namespace run
