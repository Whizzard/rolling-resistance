#pragma once
// Internals of the guided run, shared by run.cpp (steps, buttons, files), run_report.cpp
// (protocol.md, points.csv, timing.md) and run_json.cpp (/api/run, /api/status). Split
// 2026-12-06 (review); not for other modules, they use run.h.
#include <Arduino.h>
#include <FS.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#include "config.h"
#include "run.h"
#include "settings.h"
#include "profiles.h"
#include "calc/bleed.h"
#include "bleeder.h"
#include "calc/drift.h"
#include "calc/runstats.h"
#include "calc/warmup.h"
#include "calc/ratewatch.h"

namespace run {
namespace detail {

// ------------------------------------------------------------- Steps
// S_VISUAL (visual inspection, dropped 2026-11-29) and S_CTRL (load-cell end stop, dropped
// 2026-11-28: checked in every spin-up, live.h) are never entered. Their numbers stay so the step
// numbers of the UI, the fake stand and the protocols do not shift.
// The list is in run.h (RUN_STEPS): the page and the fake stand take the numbers from /api/state.
enum Step : uint8_t {
#define RUN_STEP_ENUM(name, num) S_##name = num,
  RUN_STEPS(RUN_STEP_ENUM)
#undef RUN_STEP_ENUM
};

// ------------------------------------------------------------- Run record
struct Meta {
  char tire[40] = "", rim[32] = "", note[64] = "", hub[32] = "";   // rim: "wheel" until 2026-11-26
  char etrto[16] = "", tube[32] = "";   // ETRTO size and inner tube: since 2026-11-25, the tube accounts for up to 14 %
  float bar = NAN, tempC = NAN, tempEndC = NAN, loadKg = NAN;
  float loadCalcKg = NAN, loadMeasKg = NAN;   // calculated from the position / measured with the hanging scale
  float load0Kg = NAN, wheelKg = NAN;          // load without wheel (measured once) + weighed wheel of the profile (2026-11-30)
  int posMm = 0;
  int8_t tireNew = -1;                 // 1 new, 0 already ridden, -1 not stated (since 2026-11-26)
  float treadMm = NAN;                 // measured thickness of the tire (casing + tread), mm, optional
  // Step 1 (builder 2026-12-15): a comment on an unknown wheel's tire, the wheel mass entered (overrides the
  // profile's or UNKNOWN_WHEEL_KG) and J from the bifilar pendulum (overrides the profile's).
  char  tireNote[64] = "";
  bool  massEntered = false;
  float jWheel = NAN;
  char  jSrc[48] = "";                 // where the J in use comes from, for the protocol (2026-12-21)
  uint32_t epoch = 0, epochMs = 0;   // Unix time from the browser and millis() at that moment
};
// res 1 ok, 0 due, -1 missing, 2 recorded (no limit yet); ack: a red one may be acknowledged (W24)
struct Check { const char* name; int8_t res; char val[CHECK_VAL_LEN]; bool ack; };
using Point = calc::Point;   // calc/runstats.h
struct Warm { float min; float m, p, crr, bar, tTire; };   // min: time in the warm-up, minutes (0.5 steps in a series' later stages)

// Slots kept free for the end-of-run warnings (W04 drift, W08, W14 zero ...): step stops (W23)
// and acknowledged checks (W24) repeat with every Repeat and must not push them out.
constexpr uint8_t  WARN_KEEP_FOR_END = 6;
constexpr uint8_t  WARN_CODE_LEN = 3;   // "W08"

struct Record {
  char     id[RUN_ID_LEN] = "";          // tire + date + time (calc/runid.h), since 2026-11-28
  Meta     meta;
  Check    checks[CHECK_N];
  uint8_t  checkN = 0;
  float    tareSigma = NAN;
  long     tarePp = 0;                    // peak-to-peak of the tare values, counts (the noise record since 2026-11-26)
  long     tareRaw = 0;                   // zero point taken in step 4, raw counts
  bool     tareTaken = false;
  char     rawFile[160] = "";              // raw-data file of this run ("" = none, no SD)
  float    stRatio = NAN, stPeakPct = NAN;   // end-stop test, all spin-ups of this pressure: lowest cell/motor block, highest cell load
  Point    pre[PRE_N];  uint8_t preN = 0;
  Point    post[PRE_N]; uint8_t postN = 0;
  float    a0 = NAN, b0 = NAN, a0Old = NAN, b0Old = NAN;   // idle-loss model of this run and the one before
  bool     baseTaken = false;   // adopted instead of driven
  bool     wheelUsed = false;
  bool     rolled = false;                // the drum turned in this run: an abort lifts the wheel (builder 2026-12-15)
  bool     wheelFresh = false;           // wheel model from the pre-run of this run (step 6)
  float    a1Old = NAN, b1Old = NAN;      // wheel model stored before this run, and where it came from
  settings::WheelOrigin woOld = {};
  int      profile = -1;                  // wheel profile of this run (profiles.h), from step 1
  bool     prevSame = false;              // a1Old/b1Old come from this profile (same wheel)
  Warm     warm[WARM_N]; uint8_t warmN = 0;
  float    warmSettledMin = 0.0f;         // minutes at which the warm-up was found settled, 0 = not (ran to the end or skipped)
  LiveVals liveLast = {NAN, NAN, NAN, false}; uint32_t liveLastMs = 0;   // last valid live value in the warm-up
  calc::WarmAvg wAvg;                     // live values of the current warm-up minute
  float    barWarm = NAN, tTireWarm = NAN;   // pressure and tire temperature at the end of the warm-up
  Point    meas[MEAS_N]; uint8_t measN = 0;
  Point    anchorPre[RUN_POINTS_PER_PLATEAU]; uint8_t anchorPreN = 0;   // reference point right after the warm-up
  Point    anchor[RUN_POINTS_PER_PLATEAU]; uint8_t anchorN = 0;         // the same point after the plateaus
  Point    mid[MEAS_N]; uint8_t midN = 0;   // reference points between the plateaus (2026-11-28), plateau = sequence index
  float    anchorKmh = NAN;
  float    zeroEndN = NAN;               // zero point after the spin-down, wheel lifted, on F_roll
  char     warn[WARN_N][WARN_LEN]; uint8_t warnN = 0;
  char     abortWhy[96] = "";
  uint32_t warmStartMs = 0; bool warmCut = false;   // warm-up start, cut short by the operator (no time sample)
  bool     armBad = false, armPtWarned = false;   // load arm on its stop (W25): live state, point warning given
  bool     endEarly = false;             // pressure lost below the series' end: no further plateau or pressure, straight to the post-run
  bool     lost = false;                 // the tire lost pressure in the measurement; decided once the drum stands (pressureLost)
  float    bleedTo = NAN;                // after a loss: the stage to let down to (NAN = the next one)
  bool     stopped = false;              // STOP or FAULT ended the current step (builder 2026-11-29): Repeat, Back or Cancel
  char     stopWhy[96] = "";
  uint32_t startMs = 0, endMs = 0, stopMs = 0;
  uint32_t readsStart = 0, readsEnd = 0;   // HX711 values at start and end: the rate actually reached
  calc::RateWatch rate;                   // per point: lowest load-cell rate, points below the limit, longest loop round (W30)
  uint32_t rawDropBase = 0, rawDropEnd = 0;   // rawlog::droppedTotal() at start and end of this record (W31)
  uint32_t rawFailBase = 0;                   // rawlog::runFails() at start of this record
  bool     rawDropWarned = false, rawFailWarned = false;   // W31 given for drops / for a stop
  float    plateaus[PLATEAU_MAX]; uint8_t plateauN = 0;
  float    seq[SEQ_MAX]; uint8_t seqN = 0;   // measurement drive: reference, plateau, reference, plateau, ...
  int8_t   seqPl[SEQ_MAX];                   // per sequence index: plateau index, or -1 for a reference point
  float    loadN = NAN;
  char     fileMd[112] = "", fileCsv[112] = "";   // full paths on fileMedia
  uint8_t  fileMedia = 0;                        // storage::Media of the two files
  // Pressure series (builder 2026-11-30): one wheel, several pressures, high to low. Idle loss,
  // wheel model and tare once; per pressure warm-up, measurement and a zero check; idle loss
  // after the last pressure for all. One report per pressure.
  bool     series = false;                // ticked in step 1
  uint8_t  seriesK = 0;                   // index of this pressure in the series
  char     seriesId[RUN_ID_LEN] = "";     // id of the series' first run
  // Automatic series (2026-12-03, calc/bleed.h): with an end pressure the servo lets the air out
  // while the wheel turns; without one each pressure is set by hand with the drum stopped.
  float    endBar = NAN, stepBar = BLEED_STEP_BAR, winBar = BLEED_WIN_BAR;   // step 1
  float    startBar = NAN;                // automatic series: start pressure entered in step 1 (builder 2026-12-11), NAN = the tire's
  bool     preBleed = false;              // S_BLEED lets the air out down to startBar before the first warm-up
  float    nomBar = NAN;                  // nominal pressure of this stage: start pressure, then the targets
  bool     byServo = false;               // this stage was set by the servo
  float    blVolM3 = NAN, blCM3 = NAN;    // byServo: air volume and valve constant of the dose model (calc/bleed.h), NAN = none
  float    seriesCM3 = NAN;               // valve constant of THIS series [m³ per turn], kept from stage to stage; never from an earlier series or test: the first stage starts with a probe dose (builder 2026-12-07, again 2026-12-09)
  char     bleedWhy[64] = "";             // why the automatic gave up; the rest of the series is by hand
};
// Finished pressures of the series, waiting for the idle loss after the last one (PSRAM).
struct SeriesStore { Record r[RUN_SERIES_MAX]; uint8_t n = 0; };

extern Step     g_step;
extern uint8_t  g_sub;
extern uint32_t g_subMs;
uint32_t airRollMs();     // step 1: the wheel rolls on the drum for the AirSpy since this long, 0 = not yet
extern LiveFn   g_live;
extern SeriesStore& g_ser;
extern Record&  g_r;          // the run the UI shows
extern bleeder::Doser g_dose;   // automatic pressure change under way (bleeder.h)

// ------------------------------------------------------------- Lock
// json() and statusJson() run in the web task on core 0 while the main loop changes g_r
// (review 2026-12-06). Appends publish their count only after the entry is complete; what
// rewrites the record in bulk (new run, next pressure, warning list compacted, system check
// copied) holds this lock, and so does json() while it reads. The main loop waits at most one
// json() (a few ms), the files are never written under it.
extern SemaphoreHandle_t g_mx;
struct Lock {
  Lock()  { if (g_mx) xSemaphoreTake(g_mx, portMAX_DELAY); }
  ~Lock() { if (g_mx) xSemaphoreGive(g_mx); }
};
// The entry is complete before the reader on the other core sees the count grow.
inline void publish(uint8_t& n) { __sync_synchronize(); n++; }

// ------------------------------------------------------------- Shared helpers (run.cpp)
uint32_t inSubMs();
uint32_t epochNow(const Record& r);   // Unix time now, 0 without a clock
void fmtTime(uint32_t t, char* out, size_t n, bool withTime);
float rDrum();
float countsToFrollN(float counts);
void originText(const settings::WheelOrigin& o, char* out, size_t n);
settings::WheelOrigin profileOrigin(const profiles::Profile& p);
bool storedBaselineUsable();
bool storedWheelUsable();
String wheelMissing();   // what the wheel of step 1 lacks, "" = nothing
bool autoStarts();          // steps 4 and 5 start by themselves with the lift (run.cpp)
bool wheelCompare(float& mNew, float& mOld);
bool checksBlock();
bool checksHard();
bool canBack();
uint32_t warmMinMs();
// The warm-up's settle test (builder 2026-12-11): in a series' later stages a value every 30 s and 4 of them.
inline uint32_t warmStepMs(const Record& r) { return r.seriesK ? WARMUP_SERIES_STEP_MS : MS_PER_MIN; }
inline uint8_t warmStableN(const Record& r) { return r.seriesK ? WARMUP_SERIES_STABLE_N : WARMUP_STABLE_MIN; }
float seriesNext();
bool bleedPending();
bool bleedAuto();       // automatic series: end pressure and the valve servo

// Statistics of a record (calc/runstats.h) with the models and settings in use now.
calc::RunData view(const Record& r);
using calc::Drift;
using calc::PlStat;
inline float lossNm(const Record& r, float kmh) { return calc::lossNm(view(r), kmh); }
inline float crrRaw(const Record& r, float mNm) { return calc::crrRaw(view(r), mNm); }
inline float crrKor(const Record& r, float kmh, float mNm) { return calc::crrCorr(view(r), kmh, mNm); }
inline bool refOnly(const Record& r) { return calc::refOnly(view(r), calc::RUN_CFG); }
inline Drift drift(const Record& r, uint8_t k) { return calc::drift(view(r), k); }
inline PlStat plateauStat(const Record& r, uint8_t k) { return calc::plateauStat(view(r), calc::RUN_CFG, k); }
inline void anchorDrift(const Record& r, float& dNm, bool& have) { calc::anchorDrift(view(r), calc::RUN_CFG, dNm, have); }
inline int refSamples(const Record& r, calc::RefSample* out, int max) { return calc::refSamples(view(r), calc::RUN_CFG, out, max); }

// ------------------------------------------------------------- Files (run_report.cpp)
void writeMd(Print& o, const Record& r);
void writeCsv(Print& o, const Record& r);
void writeTimingMd(fs::FS& f);

// ------------------------------------------------------------- JSON (run_json.cpp)
constexpr size_t PROG_TXT = 120;
float progress(char* ptxt, size_t n);   // fraction 0..1 (NAN = none) and a line of text
float etaS();                           // remaining machine time, s; NAN outside a run

}  // namespace detail
}  // namespace run
