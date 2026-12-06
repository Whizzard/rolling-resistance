#include "run.h"
#include "psram.h"
#include "evlog.h"
#include "build_id.h"
#include "speed.h"
#include "calib.h"
#include "wallclock.h"
#include "calc/warmup.h"
#include "calc/json.h"
#include "calc/linfit.h"
#include "calc/loss.h"
#include "calc/timefmt.h"
#include "calc/runid.h"
#include "calc/report_pdf.h"
#include "upload.h"
#include "notify.h"
#include "calc/drift.h"
#include <LittleFS.h>
#include "refruns.h"
#include "storage.h"
#include "rawlog.h"
#include "profiles.h"
#include <stdarg.h>
#include <new>
#include <memory>
#include "config.h"
#include "settings.h"
#include "state.h"
#include "torque.h"
#include "speedctl.h"
#include "revsrc.h"
#include "vesc/vesc.h"
#include "wheel.h"
#include "logger.h"
#include "tirepressure.h"
#include "live.h"
#include "calc/armcheck.h"
#include "calc/bleed.h"
#include "bleeder.h"

namespace run {
namespace {

// ------------------------------------------------------------- Steps
// S_CTRL (load-cell end stop, before that the check weight) is no longer entered since
// 2026-11-28 (builder): the end stop is checked on the live graph of the Manual page.
// The number stays so the step numbers in UI and protocols do not shift.
enum Step : uint8_t { S_OFF = 0, S_META = 1, S_VISUAL, S_CHECKS, S_TARE, S_CTRL, S_BASE,
                      S_WHEEL, S_READY, S_WARMUP, S_PLATEAUS, S_ANCHOR, S_STOP, S_POST,
                      S_REPORT, S_PRESSURE, S_BLEED, S_ABORT = 99 };   // S_PRESSURE: pressure series (2026-11-30), S_BLEED: automatic (2026-12-03)
Step     g_step = S_OFF;
uint8_t  g_sub = 0;
uint32_t g_subMs = 0;          // since when in the sub-step
LiveFn   g_live = nullptr;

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
  uint32_t epoch = 0, epochMs = 0;   // Unix time from the browser and millis() at that moment
};
// res 1 ok, 0 due, -1 missing, 2 recorded (no limit yet); ack: a red one may be acknowledged (W24)
struct Check { const char* name; int8_t res; char val[CHECK_VAL_LEN]; bool ack; };
struct Point {
  float v = NAN, vSd = NAN, m = NAN, mRaw = NAN, mInert = NAN, dvdtNet = NAN, sd = NAN, ripple = NAN, uSync = NAN;
  float imot = NAN, vin = NAN, tfet = NAN, tmot = NAN, dvdt = NAN, bar = NAN, tTire = NAN;
  uint8_t plateau = 0, k = 0, revs = 0; bool ok = false, realRevs = false; uint32_t tMs = 0;
};
struct Warm { uint8_t min; float m, p, crr, bar, tTire; };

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
  float    tareCheckN = NAN;             // zero check by turning further, on F_roll
  bool     tareCheckOk = false;
  int32_t  turnTacho0 = 0;                // tachometer at the start of turning further
  float    turnDeg = NAN;                 // turned so far, degrees (NAN without controller)
  uint32_t turnStandstillMs = 0;               // since when still after the quarter turn
  bool     turnReady = false;                  // quarter turn done and still long enough: button shown
  float    stRatio = NAN, stPeakPct = NAN;   // end-stop test, all spin-ups of this pressure: lowest cell/motor block, highest cell load
  float    stopPeakPct = NAN;             // end-stop check: peak in % of the cell's full scale
  bool     stopSkipped = false;
  float    stopZeroN = NAN;               // zero point after the end-stop press, N on F_roll (overload bias)
  Point    pre[PRE_N];  uint8_t preN = 0;
  Point    post[PRE_N]; uint8_t postN = 0;
  float    a0 = NAN, b0 = NAN, a0Old = NAN, b0Old = NAN;   // idle-loss model of this run and the one before
  bool     baseTaken = false;   // adopted instead of driven
  bool     wheelUsed = false;
  bool     wheelFresh = false;           // wheel model from the pre-run of this run (step 6)
  float    a1Old = NAN, b1Old = NAN;      // wheel model stored before this run, and where it came from
  settings::WheelOrigin woOld = {};
  int      profile = -1;                  // wheel profile of this run (profiles.h), from step 1
  bool     prevSame = false;              // a1Old/b1Old come from this profile (same wheel)
  Warm     warm[WARM_N]; uint8_t warmN = 0;
  uint8_t  warmSettledMin = 0;            // minute at which the warm-up was found settled, 0 = not (ran to the end or skipped)
  LiveVals liveLast = {NAN, NAN, NAN, false}; uint32_t liveLastMs = 0;   // last valid live value in the warm-up
  double   wSumM = 0, wSumP = 0, wSumC = 0; uint32_t wCnt = 0;           // live values of the current warm-up minute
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
  bool     stopped = false;              // STOP or FAULT ended the current step (builder 2026-11-29): Repeat, Back or Cancel
  char     stopWhy[96] = "";
  uint32_t startMs = 0, endMs = 0, stopMs = 0;
  uint32_t readsStart = 0, readsEnd = 0;   // HX711 values at start and end: the rate actually reached
  float    plateaus[PLATEAU_MAX]; uint8_t plateauN = 0;
  float    seq[SEQ_MAX]; uint8_t seqN = 0;   // measurement drive: reference, plateau, reference, plateau, ...
  int8_t   seqPl[SEQ_MAX];                   // per sequence index: plateau index, or -1 for a reference point
  float    loadN = NAN;
  char     fileMd[112] = "", fileCsv[112] = "", filePdf[112] = "";   // full paths on fileMedia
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
  float    nomBar = NAN;                  // nominal pressure of this stage: start pressure, then the targets
  bool     byServo = false;               // this stage was set by the servo
  char     bleedWhy[64] = "";             // why the automatic gave up; the rest of the series is by hand
};
// Finished pressures of the series, waiting for the idle loss after the last one (PSRAM).
struct SeriesStore { Record r[RUN_SERIES_MAX]; uint8_t n = 0; };
SeriesStore& g_ser = psram<SeriesStore>();
Record& g_r = psram<Record>();   // 19 kB, PSRAM (psram.h)

// ------------------------------------------------------------- Lock
// json() and statusJson() run in the web task on core 0 while the main loop changes g_r
// (review 2026-12-06). Appends publish their count only after the entry is complete; what
// rewrites the record in bulk (new run, next pressure, warning list compacted, system check
// copied) holds this lock, and so does json() while it reads. The main loop waits at most one
// json() (a few ms), the files are never written under it.
SemaphoreHandle_t g_mx = nullptr;
struct Lock {
  Lock()  { if (g_mx) xSemaphoreTake(g_mx, portMAX_DELAY); }
  ~Lock() { if (g_mx) xSemaphoreGive(g_mx); }
};
// The entry is complete before the reader on the other core sees the count grow.
inline void publish(uint8_t& n) { __sync_synchronize(); n++; }

// ------------------------------------------------------------- Helpers
void vwarnTo(Record& r, const char* code, const char* fmt, va_list ap) {
  const bool repeating = !strcmp(code, "W23") || !strcmp(code, "W24");
  if (r.warnN >= (repeating ? WARN_N - WARN_KEEP_FOR_END : WARN_N)) {
    Serial.print("# warning list full, dropped "); Serial.println(code);
    return;
  }
  char* dst = r.warn[r.warnN];
  const int n = snprintf(dst, sizeof(r.warn[0]), "%s ", code);
  vsnprintf(dst + n, sizeof(r.warn[0]) - n, fmt, ap);
  publish(r.warnN);
  logger::note(dst);
}
// A warning into a given record (the pressures of a series are written from a copy).
void warnTo(Record& r, const char* code, const char* fmt, ...) {
  va_list ap; va_start(ap, fmt); vwarnTo(r, code, fmt, ap); va_end(ap);
}
void warn(const char* code, const char* fmt, ...) {
  va_list ap; va_start(ap, fmt); vwarnTo(g_r, code, fmt, ap); va_end(ap);
}
// Drops the warnings whose code drop() names, keeps the order of the rest.
template <typename F> void dropWarnings(F drop) {
  Lock l;
  uint8_t k = 0;
  for (uint8_t i = 0; i < g_r.warnN; i++) {
    if (drop(g_r.warn[i])) continue;
    if (k != i) memcpy(g_r.warn[k], g_r.warn[i], sizeof(g_r.warn[0]));
    k++;
  }
  g_r.warnN = k;
}
bool isWarn(const char* w, const char* code) { return !strncmp(w, code, WARN_CODE_LEN); }

// The system check is rebuilt every second while its page is open (2026-11-29): built into a
// scratch list and copied in one go, so the web task never shows a half-built list.
Check   g_chk[CHECK_N];
uint8_t g_chkN = 0;
void addCheck(const char* name, int8_t res, const char* fmt, ...) {
  if (g_chkN >= CHECK_N) return;
  Check& c = g_chk[g_chkN++];
  c.name = name; c.res = res; c.ack = false;
  va_list ap; va_start(ap, fmt);
  vsnprintf(c.val, sizeof(c.val), fmt, ap);
  va_end(ap);
}

// Every step change also goes into the raw log as a note line "run <step>.<sub>", so
// the noise window, zeroing, end stop and so on can be found in the raw stream later.
void rawMark() { char t[24]; snprintf(t, sizeof(t), "run %u.%u", static_cast<unsigned>(g_step), static_cast<unsigned>(g_sub)); rawlog::text(t); }
// A result in the raw log, next to the samples it came from.
void rawNote(const char* fmt, ...) {
  char t[96]; va_list a; va_start(a, fmt); vsnprintf(t, sizeof(t), fmt, a); va_end(a);
  rawlog::text(t);
}
void go(Step s, uint8_t sub = 0) {
  g_step = s; g_sub = sub; g_subMs = millis(); rawMark();
  state::tireWatch(s == S_WARMUP || s == S_PLATEAUS || s == S_ANCHOR);   // wheel on the driven drum
}
void sub(uint8_t s) { g_sub = s; g_subMs = millis(); rawMark(); }
uint32_t inSubMs() { return millis() - g_subMs; }

// Unix time now, 0 without browser time.
// Clock time from the web client (wallclock.h); the time stamp from step 1 only as a fallback.
uint32_t epochNow(const Record& r) {
  const uint32_t w = wallclock::now();
  if (w) return w;
  return r.meta.epoch ? r.meta.epoch + (millis() - r.meta.epochMs) / 1000 : 0;
}
// Unix time -> "YYYY-MM-DD HH:MM" (Howard Hinnant's civil_from_days); the browser already
// sends the time as local time in seconds.
void fmtTime(uint32_t t, char* out, size_t n, bool withTime) { calc::fmtTime(t, out, n, withTime); }

float omegaOf(float kmh) { return kmh * KMH_TO_MS / settings::drumRadiusM(); }
// Raw-value difference of the cell as force on F_roll, N. NAN without calibration.
float countsToFrollN(float counts) {
  if (!settings::calibrated() || isnan(counts)) return NAN;
  return counts * settings::loadcellNPerCount() * settings::torqueArmM() / settings::drumRadiusM();
}
float rDrum() { return settings::drumRadiusM(); }
// Raw-value mean of the sample as torque above the tare, Nm. NAN without calibration.
float sampleOffsetNm() {
  if (!settings::calibrated() || torque::sampleN() == 0) return NAN;
  return (torque::sampleMean() - torque::tareOffset()) * settings::loadcellNPerCount() * settings::torqueArmM();
}

// Loss models for the correction: idle loss from this run (or adopted),
// wheel from the settings with the stored circumference.
float lossNm(const Record& r, float kmh) {
  return calc::lossNm(omegaOf(kmh), rDrum(), r.a0, r.b0, !isnan(r.a0),
                      settings::wheelA1(), settings::wheelB1(), r.wheelUsed, settings::wheelCircM());
}
float crrRaw(const Record& r, float mNm) { return (isnan(mNm) || isnan(r.loadN)) ? NAN : mNm / rDrum() / r.loadN; }
float crrKor(const Record& r, float kmh, float mNm) { return isnan(mNm) ? NAN : crrRaw(r, mNm - lossNm(r, kmh)); }

// Fit M = a + b w^2 over points
bool fitAB(const Point* p, uint8_t n, float& a, float& b) {
  calc::LinFit fit;
  for (uint8_t i = 0; i < n; i++) {
    if (isnan(p[i].m)) continue;
    const double x = omegaOf(p[i].v);
    fit.add(x * x, p[i].m);
  }
  return fit.solve(a, b);   // three points, otherwise false
}

// Mean of the valid points of a list, Nm. NAN without valid ones.
float meanM(const Point* p, uint8_t n, uint8_t& cnt) {
  double s = 0; cnt = 0;
  for (uint8_t i = 0; i < n; i++) if (p[i].ok && !isnan(p[i].m)) { s += p[i].m; cnt++; }
  return cnt ? static_cast<float>(s / cnt) : NAN;
}

// Pooled standard deviation of the points within the plateaus (docs/12 W5): with
// three points per plateau a single spread is uncertain to +-50 %; pooled over all
// plateaus it has Sum(n_i - 1) degrees of freedom.
float pooledSd(const Record& r, uint8_t& dof) {
  double ssq = 0; dof = 0;
  for (uint8_t pl = 0; pl < r.plateauN; pl++) {
    double s = 0, ss = 0; uint8_t n = 0;
    for (uint8_t i = 0; i < r.measN; i++) {
      const Point& p = r.meas[i];
      if (p.plateau != pl || !p.ok || isnan(p.m)) continue;
      s += p.m; ss += p.m * p.m; n++;
    }
    if (n > 1) { ssq += ss - s * s / n; dof += n - 1; }
  }
  return dof ? static_cast<float>(sqrt(ssq / dof)) : NAN;
}

// Pre/post idle loss of plateau k: means over its points (RUN_BASELINE_POINTS each), the
// spread within each, and the drift post - pre on F_roll. NaN where a side has no point.
struct Drift { float pre = NAN, post = NAN, preSpread = NAN, postSpread = NAN, n = NAN; };
// Speed range of the valid pre-run points (km/h).
void preRange(float& lo, float& hi) {
  lo = NAN; hi = NAN;
  for (uint8_t i = 0; i < g_r.preN; i++) { const Point& p = g_r.pre[i]; if (!p.ok || isnan(p.v)) continue;
    if (isnan(lo) || p.v < lo) lo = p.v; if (isnan(hi) || p.v > hi) hi = p.v; }
}
void meanOf(const Point* p, uint8_t cnt, uint8_t k, float& mean, float& spread) {
  float s = 0, lo = INFINITY, hi = -INFINITY; uint8_t c = 0;
  for (uint8_t i = 0; i < cnt; i++) if (p[i].plateau == k && !isnan(p[i].m)) { s += p[i].m; c++; lo = fminf(lo, p[i].m); hi = fmaxf(hi, p[i].m); }
  mean = c ? s / c : NAN; spread = c ? hi - lo : NAN;
}
Drift drift(const Record& r, uint8_t k) {
  Drift d;
  meanOf(r.pre, r.preN, k, d.pre, d.preSpread);
  meanOf(r.post, r.postN, k, d.post, d.postSpread);
  // Pre-run skipped (stored model adopted): the post-run is checked against the model at this
  // plateau (2026-11-30); before, drift and its uncertainty silently came out as nothing.
  if (isnan(d.pre) && r.baseTaken && k < r.plateauN) {
    const float w = r.plateaus[k] * KMH_TO_MS / rDrum();
    d.pre = r.a0 + r.b0 * w * w; d.preSpread = NAN;
  }
  if (!isnan(d.pre) && !isnan(d.post)) d.n = (d.post - d.pre) / rDrum();
  return d;
}

// Idle-loss uncertainty on F_roll: largest drift pre-/post-run, otherwise the criterion.
float baselineUncN(const Record& r) {
  if (!r.postN) return RUN_DRIFT_LIMIT_N;
  float u = 0;
  for (uint8_t k = 0; k < r.plateauN; k++) { Drift d = drift(r, k);
    if (isnan(d.n)) return RUN_DRIFT_LIMIT_N;   // a plateau without a comparison: the criterion
    if (fabsf(d.n) > u) u = fabsf(d.n); }
  return u;
}

// Statistics per plateau over the measurement points
int refSamples(const Record& r, calc::RefSample* out, int max);   // below, at buildSeq
struct PlStat { float v, m, sd, froll, cRaw, cCorr, u, uA, mInert, uIdleRel, uSyncRel, uInertRel, kDrift, cNorm, nuEff; uint8_t n, all, dof; };   // u parts relative (report.pdf)
PlStat plateauStat(const Record& r, uint8_t plateau) {
  PlStat s = {NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, 0, 0, 0};
  double sm = 0, smm = 0, sv = 0, sdIn = 0, sSync = 0, sIn = 0, sT = 0; uint8_t n = 0;
  for (uint8_t i = 0; i < r.measN; i++) {
    const Point& p = r.meas[i];
    if (p.plateau != plateau) continue;
    s.all++;
    if (!p.ok || isnan(p.m)) continue;
    sm += p.m; smm += p.m * p.m; sv += p.v; sT += (p.tMs - r.startMs) / 1000.0; n++;
    if (!isnan(p.sd)) sdIn += p.sd / sqrtf(p.revs ? p.revs : 1);
    if (!isnan(p.uSync)) sSync += p.uSync;
    if (!isnan(p.mInert)) sIn += fabsf(p.mInert);
  }
  s.n = n;
  if (!n) return s;
  s.m = static_cast<float>(sm / n); s.v = static_cast<float>(sv / n);
  s.sd = calc::sdFromSums(sm, smm, n);
  s.mInert = static_cast<float>(sIn / n);
  const float mR = s.m - lossNm(r, s.v);
  s.froll = mR / rDrum();
  s.cRaw = crrRaw(r, s.m);
  s.cCorr = crrRaw(r, mR);
  // Uncertainty (docs/11 R9, docs/12 D3), k = 1:
  //   Type A   pooled spread of the points over all plateaus / sqrt(n); without
  //            pool the spread within the point
  //   Type B   calibration factor, cell arm, wheel load, tire pressure, drum bearing
  //   Idle     drift pre-/post-run, otherwise the criterion
  //   Wheel    measured or estimated J_wheel
  //   Sync     residual of the averaging without a real index (ripple/2/N)
  //   Inertia  UNC_J_REL of the subtracted apparent torque
  //   Remount  UNC_REMOUNT_REL, reproducibility after remounting the wheel (review 2026-11-30)
  //   Drift    UNC_DRIFT_FRAC of the drift normalisation |k - 1|
  // nu_eff after Welch-Satterthwaite (type B with infinite degrees of freedom).
  calc::RefSample rs[SEQ_MAX + 2]; const int nr = refSamples(r, rs, SEQ_MAX + 2);
  s.kDrift = nr >= 2 ? calc::driftFactor(rs, nr, static_cast<float>(sT / n)) : NAN;
  s.cNorm = isnan(s.kDrift) ? NAN : s.cCorr * s.kDrift;
  const float uDrift = isnan(s.kDrift) ? 0.0f : UNC_DRIFT_FRAC * fabsf(s.kDrift - 1.0f);
  uint8_t dof = 0;
  const float sPool = pooledSd(r, dof);
  s.dof = dof;
  s.uA = !isnan(sPool) ? sPool / sqrtf(n)
       : (n > 1 && !isnan(s.sd)) ? s.sd / sqrtf(n) : static_cast<float>(sdIn / n);
  const float uIdleNm = baselineUncN(r) * rDrum();
  const float uWheel = r.wheelUsed ? (wheel::jWheelMeasured() ? UNC_WHEEL_REL : UNC_WHEEL_EST_REL) : 0.0f;
  const float rel = sqrtf(sq(s.uA / mR) + sq(UNC_K_REL) + sq(UNC_ARM_REL) + sq(UNC_N_REL)
                        + sq(UNC_P_REL) + sq(UNC_BEARING_REL)
                        + sq(uIdleNm / mR) + sq(uWheel)
                        + sq(static_cast<float>(sSync / n) / mR)
                        + sq(UNC_J_REL * s.mInert / mR)
                        + sq(UNC_REMOUNT_REL) + sq(uDrift));
  s.u = fabsf(s.cCorr) * rel;
  s.nuEff = calc::nuEff(rel, s.uA / mR, s.dof, UNC_REMOUNT_REL, UNC_REMOUNT_DOF);
  s.uIdleRel = uIdleNm / mR; s.uSyncRel = static_cast<float>(sSync / n) / mR; s.uInertRel = UNC_J_REL * s.mInert / mR;
  return s;
}

// ------------------------------------------------------------- Sequence callbacks
void fromStats(Point& p, const state::PointStats& st) {
  p.v = st.v; p.vSd = st.vSd; p.m = st.mNm; p.mRaw = st.mRawNm; p.mInert = st.mInertNm; p.dvdtNet = st.dvdtNet;
  p.sd = st.sdNm; p.ripple = st.rippleNm; p.uSync = st.uSyncNm; p.imot = st.imot; p.vin = st.vin;
  p.tfet = st.tfet; p.tmot = st.tmot; p.dvdt = st.dvdtMax; p.plateau = st.plateau; p.k = st.k;
  p.revs = st.revs; p.ok = st.ok; p.realRevs = st.realRevs; p.tMs = st.tMs;
  p.bar = tirepressure::bar(); p.tTire = tirepressure::tempC();
  // Load arm on its stop (calc/armcheck.h): the cell must see what the motor drives.
  if (!isnan(p.imot) && fabsf(p.imot) >= ARM_MIN_A && !isnan(p.mRaw)) {
    const float r = p.mRaw / (MOTOR_KT_NM_PER_A * p.imot);
    if (!calc::armRatioOk(r, ARM_RATIO_MIN, ARM_RATIO_MAX)) {
      p.ok = false;
      if (!g_r.armPtWarned) { g_r.armPtWarned = true; warn("W25", "Point at %.1f km/h invalid: cell/motor %.2f, load arm on its stop?", p.v, r); }
    }
  }
}
// A point into a list: filled first, then counted (the web task reads the count).
void addPoint(Point* list, uint8_t& n, uint8_t max, const Point& p) {
  if (n >= max) return;
  list[n] = p;
  publish(n);
}
void addStats(Point* list, uint8_t& n, uint8_t max, const state::PointStats& st) {
  if (n >= max) return;
  Point p; fromStats(p, st); addPoint(list, n, max, p);
}
void onPrePoint(const state::PointStats& st)  { addStats(g_r.pre, g_r.preN, PRE_N, st); }
void onPostPoint(const state::PointStats& st) { addStats(g_r.post, g_r.postN, PRE_N, st); }
// Measurement drive: sequence index 0 is the reference point, then plateaus with reference
// points between them (buildSeq); seqPl says which is which.
void onMeasPoint(const state::PointStats& st) {
  const int8_t role = st.plateau < g_r.seqN ? g_r.seqPl[st.plateau] : -1;
  if (role < 0) {
    if (st.plateau == 0) addStats(g_r.anchorPre, g_r.anchorPreN, RUN_POINTS_PER_PLATEAU, st);
    else addStats(g_r.mid, g_r.midN, MEAS_N, st);   // keeps the sequence index as plateau
    return;
  }
  if (g_r.measN >= MEAS_N) return;
  Point p;
  fromStats(p, st);
  p.plateau = static_cast<uint8_t>(role);
  addPoint(g_r.meas, g_r.measN, MEAS_N, p);
  if (!p.ok) warn("W03", "Point %.1f km/h #%u invalid: net dv/dt %.3f km/h/s", p.v, p.k + 1, p.dvdtNet);
}
void onAnchorPoint(const state::PointStats& st) { addStats(g_r.anchor, g_r.anchorN, RUN_POINTS_PER_PLATEAU, st); }

void writeFiles(Record& r, bool completed);
void originText(const settings::WheelOrigin& o, char* out, size_t n);
void abortRun(const char* why);
void stepStop(const char* why);
void startAnchor();
void seqDone(bool completed);
void postDriftCheck(Record& r);
void startWarmup();
// Learned machine times (calc/runtime.h): committed at the end of a completed run, the drum
// stands (one NVS write per run), and mirrored to the SD as /vmrr/timing.md by writeFiles.
void commitTiming() {
  calc::Timing t = settings::timing();
  calc::timeCommit(t, state::runTimes(), settings::timingStart(), epochNow(g_r), RT_SAME_KMH);
  settings::setTiming(t);
}
// Push message at the end of a run (notify.h): Crr per plateau, the warning codes.
void pushDone() {
  char t[NOTIFY_TEXT_LEN]; size_t p = snprintf(t, sizeof(t), "%s", g_r.id);
  for (uint8_t k = 0; k < g_r.plateauN && p < sizeof(t); k++) {
    const PlStat s = plateauStat(g_r, k); const float c = isnan(s.cNorm) ? s.cCorr : s.cNorm;
    p += snprintf(t + p, sizeof(t) - p, isnan(c) ? "\n%.1f km/h: -" : "\n%.1f km/h: Crr %.5f", s.v, c);
  }
  bool any = false;
  for (uint8_t i = 0; i < g_r.warnN && p < sizeof(t); i++)
    p += snprintf(t + p, sizeof(t) - p, "%s%.3s", any ? " " : (any = true, "\n"), g_r.warn[i]);
  notify::send(notify::HIGH_PRIO, "checkered_flag", "Run done", "%s", t);
}
// Completed runs only go to vmrr.de (upload.h); an aborted one stays on the card.
void writeAndQueue(Record& r) {
  writeFiles(r, true);
  if (r.fileMd[0]) {
    char dir[96]; snprintf(dir, sizeof(dir), "%s/%s", storage::ROOT_DIR, r.id);
    upload::queue(dir, static_cast<storage::Media>(r.fileMedia));
  }
}
// Scratch record for the earlier pressures of a series (PSRAM): their reports are written from
// here, g_r stays the record the web task shows (review 2026-12-06: g_r was swapped for each
// stored pressure while its files were written, the UI showed other pressures' data).
Record& g_out = psram<Record>();
void finishRun() {
  commitTiming();
  // Pressure series: the idle loss after the last pressure (and its zero check) belongs to every
  // pressure of the series; each gets its own report and upload, the current one last (it stays
  // on the report page). Start and end temperature stay each pressure's own.
  if (g_r.series && g_ser.n) {
    for (uint8_t i = 0; i < g_ser.n; i++) {
      Record& r = g_out;
      r = g_ser.r[i];
      memcpy(r.post, g_r.post, sizeof(r.post)); r.postN = g_r.postN;
      // Left by servo: the wheel was not lifted, its zero check is the one after the series.
      if (isnan(r.zeroEndN)) { r.zeroEndN = g_r.zeroEndN;
        if (!isnan(r.zeroEndN) && fabsf(r.zeroEndN) > RUN_ZERO_LIMIT_N) warnTo(r, "W14", "Zero point shifted by %.3f N on F_roll over the rest of the series", r.zeroEndN); }
      postDriftCheck(r);
      writeAndQueue(r);
    }
    g_ser.n = 0;
  }
  writeAndQueue(g_r);
  go(S_REPORT);
  pushDone();
}
// Warnings of the measurement are each pressure's own; those of the preparation stay with the
// next pressure (W02, W20, W24, W26 ...).
constexpr const char* PRESSURE_OWN_WARN[] = {"W03", "W04", "W11", "W14", "W23", "W25", "W28"};
bool pressureOwnWarn(const char* w) {
  for (const char* c : PRESSURE_OWN_WARN) if (isWarn(w, c)) return true;
  return false;
}
// Next pressure of a series: this one is done (the zero is checked once, after the series); the next one
// shares tare, idle loss and wheel model and gets its own id, warm-up and measurement.
void nextPressure() {
  if (g_ser.n >= RUN_SERIES_MAX) { logger::fail("Series full: end it"); return; }
  g_r.meta.tempEndC = tirepressure::tempC();
  g_r.endMs = millis(); g_r.readsEnd = torque::readsTotal();
  g_ser.r[g_ser.n++] = g_r;
  const uint32_t epochPrev = g_r.meta.epoch, epochPrevMs = g_r.meta.epochMs;
  {
    Lock l;
    // The next record: everything of the measurement afresh, the shared parts kept.
    g_r.seriesK++;
    g_r.measN = g_r.anchorPreN = g_r.anchorN = g_r.midN = g_r.warmN = 0;
    g_r.warmSettledMin = 0; g_r.warmCut = false; g_r.barWarm = g_r.tTireWarm = NAN;
    g_r.zeroEndN = g_r.stRatio = g_r.stPeakPct = NAN; g_r.meta.tempEndC = NAN;
    g_r.armBad = g_r.armPtWarned = false;
    g_r.byServo = g_step == S_BLEED;
    g_r.startMs = millis(); g_r.readsStart = torque::readsTotal();
    g_r.endMs = 0; g_r.readsEnd = 0;   // set when this pressure ends (writeFiles keeps a set one)
    // Without a clock the time base of the pressure before goes on (review 2026-12-06: it was
    // overwritten with 0, and the id grew "-p2-p3" or overran its end).
    const uint32_t clock = wallclock::now(), now = millis();
    g_r.meta.epoch = clock ? clock : epochPrev ? epochPrev + (now - epochPrevMs) / 1000 : 0;
    g_r.meta.epochMs = now;
    g_r.meta.tempC = tirepressure::tempC();
    g_r.meta.bar = tirepressure::liveBar();
    if (clock) calc::runId(g_r.id, sizeof(g_r.id), g_r.meta.tire, g_r.meta.etrto, g_r.meta.epoch);
    else calc::seriesStageId(g_r.id, sizeof(g_r.id), g_r.seriesId, g_r.seriesK);
  }
  dropWarnings(pressureOwnWarn);
  rawNote("event series_next k=%u id=%s bar=%.2f", static_cast<unsigned>(g_r.seriesK), g_r.id, g_r.meta.bar);
  evlog::add("event series_next k=%u id=%s", static_cast<unsigned>(g_r.seriesK), g_r.id);
  // The pressure was lowered on purpose: the tire watch takes this pressure and circumference as
  // its new reference (2026-11-30: the first series stopped at once with "tire pressure drop").
  state::tireWatchNewRun();
  go(S_WARMUP);   // first: a refused start must repeat the warm-up, not change the pressure again (2026-12-03)
  startWarmup();
}

// ---- Automatic pressure change (S_BLEED, 2026-12-03). Sub-steps: 0 slowing to BLEED_KMH,
// 1 waiting for the AirSpy (first reading, then after every dose), 2 waiting for the next wheel
// pulse, 3 valve pushed for the dose.
calc::Bleed g_bl;
uint32_t    g_blRev = 0;   // wheel revolution at the start of sub 2 and 3
constexpr calc::BleedCfg BLEED_CFG = {TIRE_DROP_BAR, BLEED_MIN_DROP_BAR, BLEED_GAIN, BLEED_GROW, BLEED_TURNS_MAX, BLEED_TRIES_MAX,
                                      BLEED_NO_DROP_MAX, BLEED_WAIT_MIN_MS, BLEED_WAIT_MAX_MS, BLEED_STABLE_MS, BLEED_STABLE_BAR};
// Window at most half the floor: "too much" must be told from the floor.
constexpr calc::BleedLim BLEED_LIM = {BLEED_MIN_END_BAR, BLEED_MIN_DROP_BAR, TIRE_DROP_BAR / 2.0f, RUN_SERIES_MAX};
bool bleedAuto() { return g_r.series && !isnan(g_r.endBar) && !g_r.bleedWhy[0]; }
// Nominal next pressure, by servo or by hand; NAN = none (end reached, or too low).
float seriesNext() {
  if (!isnan(g_r.endBar)) return calc::bleedMore(g_r.nomBar, g_r.endBar, g_r.winBar) ? calc::bleedNext(g_r.nomBar, g_r.endBar, g_r.stepBar, g_r.winBar) : NAN;
  const float n = g_r.nomBar - g_r.stepBar;
  return g_r.stepBar > 0.0f && n >= BLEED_MIN_END_BAR ? n : NAN;
}
// Set by hand, wheel down: straight on with the warm-up (builder 2026-12-03). In the window the
// target stays the nominal pressure, else the one read.
void pressureSet() {
  const float t = seriesNext(), bar = tirepressure::liveBar();
  const float nom = isnan(bar) || fabsf(bar - t) <= g_r.winBar ? t : bar;
  nextPressure();
  if (g_step == S_WARMUP) g_r.nomBar = nom;
}
bool bleedPending() { return bleedAuto() && calc::bleedMore(g_r.nomBar, g_r.endBar, g_r.winBar); }
// Longest time for n wheel turns: the largest wheel at BLEED_KMH, one turn spare.
uint32_t bleedMaxMs(uint16_t n) { return static_cast<uint32_t>((n + 1) * WHEEL_CIRC_MAX_M / (BLEED_KMH * KMH_TO_MS) * 1000.0f); }
// The tire watch is off in this step (go()); the floor of calc/bleed.h stands in for it, and
// nextPressure() gives it the new pressure as its reference. Also the Repeat: the target stays.
void startBleed() {
  go(S_BLEED);
  if (!state::startHold(BLEED_KMH)) stepStop(logger::lastNote());
}
// Give up: drum stops, the finished pressures stay, the page "Next pressure" takes over by hand.
void bleedGiveUp(const char* why) {
  bleeder::zero();
  snprintf(g_r.bleedWhy, sizeof(g_r.bleedWhy), "%s", why);
  const float bar = tirepressure::liveBar();
  warn("W28", "Automatic pressure change given up: %s (%.2f bar, target %.2f)", why, bar, calc::bleedNext(g_r.nomBar, g_r.endBar, g_r.stepBar, g_r.winBar));
  rawNote("event bleed_giveup why=%s", why);
  evlog::add("event bleed_giveup bar=%.2f why=%s", bar, why);
  notify::send(notify::URGENT, "warning", "Pressure change given up", "%s. Set the next pressure by hand or end the series.", why);
  go(S_STOP); g_r.stopMs = millis();
  state::stopRun();
  logger::fail(g_r.bleedWhy);
}
void serviceBleed() {
  if (state::phase() != state::HOLD) { stepStop("STOP pressed"); return; }
  const uint32_t now = millis(), rev = wheel::revCount();
  const float bar = tirepressure::liveBar();
  if (g_sub >= 2 && calc::bleedFloor(g_bl, BLEED_CFG, bar)) { bleedGiveUp(calc::bleedWhy(calc::BLEED_TOO_MUCH)); return; }
  switch (g_sub) {
    case 0:
      if (fabsf(revsrc::kmh() - BLEED_KMH) < SPEED_TOLERANCE_KMH) {
        calc::bleedArm(g_bl, calc::bleedNext(g_r.nomBar, g_r.endBar, g_r.stepBar, g_r.winBar), g_r.winBar, now);
        sub(1);
      } else if (inSubMs() >= SETTLE_GIVEUP_MS) bleedGiveUp("speed not reached");
      break;
    case 1: {
      const calc::BleedOut o = calc::bleedStep(g_bl, BLEED_CFG, now, bar);
      if (o == calc::BLEED_WAIT) break;
      rawNote("event bleed try=%u turns=%u bar=%.3f target=%.2f out=%u", g_bl.tries, g_bl.turns, bar, g_bl.target, static_cast<unsigned>(o));
      evlog::add("event bleed try=%u turns=%u bar=%.3f target=%.2f out=%u", g_bl.tries, g_bl.turns, bar, g_bl.target, static_cast<unsigned>(o));
      if (o == calc::BLEED_PRESS) { g_blRev = rev; sub(2); }
      else if (o == calc::BLEED_DONE) { const float t = g_bl.target; nextPressure(); g_r.nomBar = t; }
      else bleedGiveUp(calc::bleedWhy(o));
      break; }
    case 2:   // start on a wheel pulse
      if (rev != g_blRev) { g_blRev = rev; bleeder::press(bleedMaxMs(g_bl.turns)); sub(3); }
      else if (inSubMs() >= bleedMaxMs(1)) bleedGiveUp("no wheel pulse");
      break;
    case 3:   // and end on one
      if (rev - g_blRev >= g_bl.turns) { bleeder::zero(); calc::bleedReleased(g_bl, now); sub(1); }
      else if (!bleeder::pressed()) bleedGiveUp("no wheel pulse");   // ended by its own time limit
      break;
  }
}

// Sequence over all plateaus, idle loss (one point per plateau).
bool startBaselineSeq(state::PointFn fn) {
  return state::startSequence(state::RUN_BASELINE, g_r.plateaus, g_r.plateauN, RUN_BASELINE_POINTS, false, fn, seqDone);
}

// Reference speed only (builder 2026-11-30): the one plateau IS the reference. No separate
// reference before and after; one block of RUN_REF_ONLY_POINTS points, its first and last
// third take the place of the references (drift samples, anchor comparison).
// Warm-up minimum: the cold tire needs WARMUP_MIN_MS; after a pressure change in a series the
// tire is warm and only has to settle again (WARMUP_SERIES_MIN_MS).
uint32_t warmMinMs() { return g_r.seriesK ? WARMUP_SERIES_MIN_MS : WARMUP_MIN_MS; }
bool refOnly(const Record& r) { return r.plateauN == 1 && fabsf(r.plateaus[0] - r.anchorKmh) < RUN_REF_MATCH_KMH; }
uint8_t thirdN(const Record& r) { return r.measN / 3; }

void anchorDrift(const Record& r, float& dNm, bool& have) {
  if (refOnly(r)) {
    uint8_t n0 = 0, n1 = 0; const uint8_t t = thirdN(r);
    const float m0 = meanM(r.meas, t, n0), m1 = meanM(r.meas + r.measN - t, t, n1);
    have = t && n0 && n1; dNm = have ? m1 - m0 : NAN; return;
  }
  uint8_t n0 = 0, n1 = 0;
  const float m0 = meanM(r.anchorPre, r.anchorPreN, n0), m1 = meanM(r.anchor, r.anchorN, n1);
  have = n0 && n1; dNm = have ? m1 - m0 : NAN;
}

// W08: idle loss before against after, worst plateau (also for each pressure of a series).
void postDriftCheck(Record& r) {
  float worst = 0;
  for (uint8_t k = 0; k < r.plateauN; k++) { Drift d = drift(r, k); if (!isnan(d.n) && fabsf(d.n) > worst) worst = fabsf(d.n); }
  if ((r.preN || r.baseTaken) && worst > RUN_DRIFT_LIMIT_N) warnTo(r, "W08", "Idle-loss drift %.3f N above %.2f N: discard series", worst, RUN_DRIFT_LIMIT_N);
}

void seqDone(bool completed) {
  if (!completed) {
    if (g_step == S_BASE || g_step == S_PLATEAUS || g_step == S_ANCHOR || g_step == S_POST)
    { const char* w = state::stopWhy();
      stepStop(state::phase() == state::FAULT ? state::faultReason() : w ? w : "STOP pressed"); }
    return;
  }
  switch (g_step) {
    case S_BASE:
      if (fitAB(g_r.pre, g_r.preN, g_r.a0, g_r.b0)) { float lo, hi; preRange(lo, hi); settings::setBaseline(g_r.a0, g_r.b0, lo, hi); }
      else {
        // One speed only (one plateau): its mean is the idle loss there; not stored as a model.
        constexpr uint8_t PN = PRE_N;
        float v[PN], m[PN], kmh = NAN; uint8_t n = 0;
        for (uint8_t i = 0; i < g_r.preN && n < PN; i++) if (g_r.pre[i].ok) { v[n] = g_r.pre[i].v; m[n] = g_r.pre[i].m; n++; }
        if (calc::idleOneSpeed(v, m, n, IDLE_ONE_SPEED_TOL_KMH, g_r.a0, kmh)) {
          g_r.b0 = 0.0f;
          settings::setBaseline(g_r.a0, 0.0f, kmh, kmh);   // adoptable later for runs at this speed only
          warn("W12", "Idle loss from one speed (%.1f km/h): %.4f Nm, valid only there", kmh, g_r.a0);
        } else warn("W12", "Idle-loss model not determinable from the pre-run");
      }
      state::stopRun(); sub(3);   // brake, then lower the wheel
      break;
    case S_PLATEAUS:
      if (!refOnly(g_r)) { startAnchor(); break; }
      [[fallthrough]];   // reference speed only: the block was the whole measurement
    case S_ANCHOR: {
      float d; bool have; anchorDrift(g_r, d, have);
      if (have && fabsf(d) / rDrum() > RUN_ANCHOR_WARN_N)
        warn("W04", refOnly(g_r) ? "Anchor drift %.3f N on F_roll between first and last third of the reference block"
                              : "Anchor drift %.3f N on F_roll between reference point before and after the plateaus", fabsf(d) / rDrum());
      if (bleedPending()) { startBleed(); break; }   // the drum keeps turning (2026-12-03)
      go(S_STOP);
      g_r.stopMs = millis();
      state::stopRun();
      break;
    }
    case S_POST: {
      postDriftCheck(g_r);
      state::stopRun(); sub(3);
      break;
    }
    default: break;
  }
}

// ------------------------------------------------------------- System check
// Only what must be there NOW and can be checked now: controller, motor, cell, factor,
// arm, speed source, pressure, plateaus, wheel load. What later steps take care of
// themselves (zeroing, idle-loss model, wheel model, circumference) is not listed here --
// a list with "comes later" only confuses (2026-11-24).
// Only what is vital for the run (builder 2026-11-29): drive and brake, emergency stop, the
// cell and its factor. All of it live, so the page needs no Again. Entries (wheel load,
// pressure, speeds) are checked in step 1; arm and marks are settings, not checks. Storage
// only when it is not ready (yellow: report to flash, no raw data).
void runChecks() {
  g_chkN = 0;
  const vesc::Values& v = vesc::values();
  if (!vesc::connected()) addCheck("Controller", -1, "no controller");
  else if (v.fault) addCheck("Controller", -1, "Fault: %s", vesc::faultText(v.fault));
  else addCheck("Controller", 1, "%.1f V · no fault", v.vIn);
  addCheck("Motor at controller", (speedctl::motorOpen() || speedctl::estopInput()) ? -1 : 1,
           speedctl::motorOpen() ? "Disconnect detected" : speedctl::estopInput() ? "Emergency stop" : "Connected");
  if (!torque::isResponding()) addCheck("Load cell", -1, "HX711 not responding");
  else if (torque::isSaturated()) addCheck("Load cell", -1, "saturated");
  else {
    const float fN = torque::newtons();
    if (isnan(fN)) addCheck("Load cell", 1, "responding");
    else addCheck("Load cell", 1, "responding · %.1f %% of full scale", fabsf(fN) / LOADCELL_CAPACITY_N * 100.0f);
  }
  // The factor holds only for the conditions it was calibrated under (calib.h): HX711 rate
  // and gain; a lever calibration from before 2026-11-28 counts as unknown. Changed -> red.
  { char why[150]; const int8_t r = calib::validity(why, sizeof(why)); addCheck("Calibration", r, "%s", why); }
  // The AirSpy reports only while the wheel turns now and then (builder 2026-11-29): a value
  // within RUN_CHECK_ALIVE_MS green, else see below; turning the wheel by hand wakes it.
  // This one may be acknowledged when red (a sensor that only reports while something turns);
  // controller, emergency stop, cell and calibration may not (builder default 2026-11-29: no Crr
  // from an invalid factor, no run without brake or cell).
  const uint8_t ackFrom = g_chkN;
  // Drum and wheel Hall are no longer checked here (builder 2026-11-30): a check that wants the
  // drum and the wheel turned by hand before every run; a missing drum pulse stops the spin-up
  // (FAULT), a missing wheel pulse shows in the spin-down and in the tire watch.
  {
    // AirSpy by age (builder 2026-11-29): within RUN_CHECK_ALIVE_MS green, up to RUN_CHECK_AIRSPY_MS orange (shown,
    // does not block), older or none red.
    // By the age of the sensor's own value: the pressure entered in step 1 switches source() to
    // manual after AIRSPY_STALE_MS, which must not turn this red (review 2026-11-29).
    const uint32_t ag = tirepressure::ageMs();
    const int oth = tirepressure::others();
    if (tirepressure::ambiguous())   // several sensors, none chosen (2026-11-29): pick one in step 1
      addCheck("AirSpy", -1, "several sensors in range: choose one in Manual");
    else if (tirepressure::released())
      addCheck("AirSpy", -1, "released: choose one in Manual");
    else if (ag < RUN_CHECK_ALIVE_MS && oth > 0)   // chosen, but others heard: check the serial (orange)
      addCheck("AirSpy", 0, "%s · %.2f bar · +%d other in range", tirepressure::name(), tirepressure::bleBar(), oth);
    else if (ag < RUN_CHECK_ALIVE_MS)
      addCheck("AirSpy", 1, "%s · %.2f bar · %.1f °C · battery %.0f %%", tirepressure::name(), tirepressure::bleBar(), tirepressure::tempC(), tirepressure::battery());
    else if (ag < RUN_CHECK_AIRSPY_MS)
      addCheck("AirSpy", 0, "%.2f bar · %lu s old", tirepressure::bleBar(), static_cast<unsigned long>(ag / 1000));
    else addCheck("AirSpy", -1, "no current value: turn the wheel, wait for fresh values"); }
  for (uint8_t i = ackFrom; i < g_chkN; i++) g_chk[i].ack = true;
  { const storage::Info sd = storage::info(storage::SD_CARD);
    if (sd.state != storage::READY) addCheck("Storage", 0, "SD %s: report to flash, no raw data", storage::stateName(sd.state)); }
  Lock l;
  memcpy(g_r.checks, g_chk, sizeof(Check) * g_chkN);
  g_r.checkN = g_chkN;
}

bool checksBlock() {
  for (uint8_t i = 0; i < g_r.checkN; i++) if (g_r.checks[i].res < 0) return true;
  return false;
}
// Red that must not be acknowledged.
bool checksHard() {
  for (uint8_t i = 0; i < g_r.checkN; i++) if (g_r.checks[i].res < 0 && !g_r.checks[i].ack) return true;
  return false;
}

// ------------------------------------------------------------- Report
void pf(Print& o, float v, uint8_t d) { if (isnan(v)) o.print("—"); else o.print(v, d); }

// Stand build (2026-11-26): everything about the mechanics and electronics that may change
// with a rebuild, so that a protocol can still be placed later. Settings with their value,
// constants with the firmware commit that carries them, and the builder's free text.
void writeBuild(Print& o, const Record& r) {
  const float u = settings::drumCircumferenceM();
  o.println("## Stand build");
  o.print("Stand revision: "); o.println(settings::standRev()[0] ? settings::standRev() : "not entered (Setup)");
  o.println();
  o.println("| Item | Value |"); o.println("|---|---|");
  o.print("| Firmware | commit " FW_COMMIT ", built " FW_BUILD " |\n");
  o.print("| Drum | circumference "); o.print(u, 4); o.print(" m, Ø "); o.print(u / PI * 1000.0f, 1); o.print(" mm, J "); o.print(CELL_INERTIA_KGM2, 3); o.print(" kg·m² (measured from the ramps; calculated "); o.print(DRUM_INERTIA_KGM2, 3); o.println(") |");
  o.print("| Drum marks | "); o.print(MARKS_PER_REV); o.print(" per revolution, "); o.print(speed::pulsesPerRev()); o.print(" seen, revolution from ");
  o.print(speed::revSource() == speed::REV_INDEX_HALL ? "index Hall" : speed::revSource() == speed::REV_PATTERN ? "intermediate magnet" : "counting only (no index)");
  o.print(", echo filter "); o.print(MARK_ECHO_PCT); o.println(" % |");
  o.print("| Test-wheel pulses | "); o.print(WHEEL_MARKS_PER_REV); o.print(" per revolution, echo filter "); o.print(WHEEL_ECHO_PCT); o.println(" % |");
  o.print("| Load cell | "); o.print(LOADCELL_TYPE); o.print(", capacity "); o.print(LOADCELL_CAPACITY_N, 2); o.print(" N; "); o.print(LOADCELL_AMP); o.print(", nominal ");
  o.print(HX711_RATE_SPS); o.print(" SPS, measured ");
  { const uint32_t ms = r.endMs - r.startMs, n = r.readsEnd - r.readsStart;
    if (r.endMs > r.startMs && ms > 0) { o.print(n * 1000.0f / ms, 1); o.print(" values/s over the run"); } else o.print("—"); }
  o.println(" |");
  o.print("| Cell arm | "); o.print(settings::torqueArmM() * 1000.0f, 1); o.println(" mm |");
  o.print("| Wheel-load lever | empty (wheel, arm, fork at the axle) "); o.print(settings::loadEmptyKg(), 2); o.print(" kg, sliding weight "); o.print(settings::loadWeightKg(), 2);
  o.print(" kg, pivot to axle "); o.print(settings::loadArmM() * 1000.0f, 1); o.print(" mm, weight at "); if (r.meta.posMm) { o.print(r.meta.posMm); o.print(" mm"); } else o.print("—"); o.println(" |");
  o.print("| Motor | "); o.print(MOTOR_POLE_PAIRS); o.print(" pole pairs, kt "); o.print(MOTOR_KT_NM_PER_A, 3); o.print(" Nm/A (from the flux linkage), controller FW ");
  o.print(vesc::fwMajor()); o.print("."); o.print(vesc::fwMinor()); o.print(", relay brake "); o.print(RELAY_BRAKE_WIRED ? "wired" : "not wired"); o.println(" |");
  o.println();
}

void writeMd(Print& o, const Record& r) {
  char t[24];
  o.print("# Measurement run "); o.println(r.id);
  o.println();
  o.print("Tire: "); o.print(r.meta.tire); o.print(" · ETRTO: "); o.print(r.meta.etrto[0] ? r.meta.etrto : "—");
  o.print(" · Tube: "); o.print(r.meta.tube[0] ? r.meta.tube : "—"); o.print(" · Rim: "); o.print(r.meta.rim[0] ? r.meta.rim : "—");
  o.print(" · Hub: "); o.print(r.meta.hub[0] ? r.meta.hub : "—");
  { profiles::Hub h;
    if (profiles::hub(r.meta.hub, h)) {
      o.print(" ("); o.print(h.spokes); o.print(" spokes, "); o.print(h.axle); o.print(", brake "); o.print(h.brake);
      o.print(h.drive == 1 ? ", drive wheel" : h.drive == 0 ? ", no drive" : ""); if (h.colour.length()) { o.print(", "); o.print(h.colour); }
      o.print(")"); } }
  { profiles::Attr a;
    // Details only: the names are already in the line above (2026-11-26: printed twice).
    if (profiles::attr(profiles::TUBE, r.meta.tube, a) && a.a[2].length()) { o.print(" · tube material "); o.print(a.a[2]); }
    if (profiles::attr(profiles::RIM, r.meta.rim, a)) { o.print(" · rim inner width "); o.print(a.a[2]); o.print(" mm, BSD "); o.print(a.a[3]); o.print(" mm"); } }
  o.print(" · Wheel mass "); pf(o, settings::wheelMassKg() * 1000.0f, 0); o.print(" g · J_wheel ");
  if (wheel::jWheelMeasured()) { pf(o, settings::wheelJKgm2(), 4); o.print(" kg·m² (bifilar)"); } else o.print("estimated");
  o.print(" · Pressure cold: "); pf(o, r.meta.bar, 2); o.print(" bar · after warm-up: "); pf(o, r.barWarm, 2); o.print(" bar");
  o.print(" · Wheel load: "); pf(o, r.meta.loadKg, 1);
  o.print(" kg ("); pf(o, r.loadN, 1); o.print(" N)");
  if (!isnan(r.meta.load0Kg) && !isnan(r.meta.wheelKg)) {
    char t[24]; const uint32_t e = settings::loadNoWheelEpoch(); fmtTime(e == UINT32_MAX ? 0 : e, t, sizeof(t), false);
    o.print(" = "); pf(o, r.meta.load0Kg, 2); o.print(" kg without wheel, measured "); o.print(t);
    o.print(" + wheel "); pf(o, r.meta.wheelKg, 3); o.print(" kg, weighed");
  } else o.print(", entered");
  if (r.meta.posMm) { o.print(" · sliding weight at "); o.print(r.meta.posMm); o.print(" mm"); }
  o.println("  ");
  o.print("AirSpy temperature start: "); pf(o, r.meta.tempC, 1); o.print(" °C · end: "); pf(o, r.meta.tempEndC, 1);
  o.print(" °C · after warm-up: "); pf(o, r.tTireWarm, 1); o.print(" °C · start ");
  fmtTime(r.meta.epoch, t, sizeof(t), true); o.print(t); o.print(" · end ");
  fmtTime(r.meta.epoch && r.endMs ? r.meta.epoch + (r.endMs - r.meta.epochMs) / 1000 : epochNow(r), t, sizeof(t), true); o.print(t);
  o.print(" · duration "); o.print((r.endMs - r.startMs) / 60000); o.print(" min · firmware " FW_BUILD);
  o.print(" · controller FW "); o.print(vesc::fwMajor()); o.print("."); o.print(vesc::fwMinor());
  o.print(" · speed source "); o.println(revsrc::sourceName());
  o.print("Tire state: "); o.print(r.meta.tireNew == 1 ? "new" : r.meta.tireNew == 0 ? "already ridden" : "not stated");
  o.print(" · thickness "); if (isnan(r.meta.treadMm)) o.print("not measured"); else { pf(o, r.meta.treadMm, 2); o.print(" mm"); } o.println("  ");
  if (r.meta.note[0]) { o.print("Note: "); o.println(r.meta.note); }
  if (r.series) {
    o.print("Pressure series "); o.print(r.seriesId); o.print(": pressure "); o.print(r.seriesK + 1);
    o.println(" (high to low). Zeroing, idle loss before, wheel model and the idle loss after the last pressure are shared;"
              " warm-up, measurement and zero check are this pressure's own. \"Pressure cold\" is the pressure set before this warm-up.  ");
    if (!isnan(r.endBar)) {
      o.print("Automatic series to "); o.print(r.endBar, 2); o.print(" bar, step "); o.print(r.stepBar, 2); o.print(" bar, window ±"); o.print(r.winBar, 2);
      o.print(" bar. This pressure: "); o.print(r.byServo ? "let out by the valve servo at " : "set by hand");
      if (r.byServo) { o.print(BLEED_KMH, 1); o.print(" km/h, nominal "); pf(o, r.nomBar, 2); o.print(" bar, wheel not lifted"); }
      o.println(". Where the wheel was not lifted before the next pressure, the zero check is the one after the series.  "); } }
  o.print("Raw data: "); o.println(r.rawFile[0] ? r.rawFile : "none (no SD card ready)");
  o.print("Online: " REPORT_URL_BASE); o.print(r.id); o.println("  ");
  if (r.abortWhy[0]) { o.println(); o.print("**ABORTED: "); o.print(r.abortWhy); o.println("**"); }
  o.println();
  writeBuild(o, r);
  o.println("## Checks");
  o.println("| Check | Result | Value |"); o.println("|---|---|---|");
  for (uint8_t i = 0; i < r.checkN; i++) {
    const Check& c = r.checks[i];
    o.print("| "); o.print(c.name); o.print(" | "); o.print(c.res == 2 ? "recorded" : c.res > 0 ? "ok" : c.res == 0 ? "due, done" : "MISSING");
    o.print(" | "); o.print(c.val); o.println(" |");
  }
  o.print("| Zeroing, wheel lifted | ok | tare "); if (r.tareTaken) o.print(r.tareRaw); else o.print("—");
  o.print(" counts · peak-to-peak "); o.print(r.tarePp); o.print(" counts ("); pf(o, countsToFrollN(r.tarePp), 4); o.print(" N) · noise σ = "); pf(o, countsToFrollN(r.tareSigma), 4); o.print(" N on F_roll ("); pf(o, r.tareSigma, 0); o.println(" counts) |");
  { const float q = r.stRatio;
    o.print("| End-stop test, spin-ups | "); o.print(isnan(q) ? "not judged" : q < STOPTEST_RATIO_MIN ? "LOW" : "ok"); o.print(" | ");
    if (!isnan(q)) { o.print("cell/motor at least "); pf(o, q, 2); o.print(" (limit "); o.print(STOPTEST_RATIO_MIN, 2); o.print("), cell up to "); o.print(r.stPeakPct, 0); o.print(" % FS"); }
    o.println(" |"); }
  o.print("| Zero point after the run | "); o.print(isnan(r.zeroEndN) ? "not checked" : (fabsf(r.zeroEndN) <= RUN_ZERO_LIMIT_N ? "ok" : "DRIFT (W14)"));
  o.print(" | "); if (!isnan(r.zeroEndN)) { pf(o, r.zeroEndN, 3); o.print(" N on F_roll"); } o.println(" |");
  o.println();
  o.println("## Calibration state");
  o.println("| Quantity | Value | Origin |"); o.println("|---|---|---|");
  o.print("| U drum | "); o.print(settings::drumCircumferenceM(), 4); o.println(" m | settings |");
  o.print("| L cell arm | "); o.print(settings::torqueArmM(), 4); o.print(" m | settings, at calibration "); pf(o, settings::armAtCalM(), 4); o.println(" m |");
  { char ct[24]; fmtTime(settings::calibEpoch(), ct, sizeof(ct), true);
    o.print("| N_per_count | "); o.print(settings::loadcellNPerCount(), 8); o.print(" N/count | ");
    o.print("calibration of "); o.print(settings::calibEpoch() ? ct : "unknown date");
    o.println(" |"); }
  calib::describe(o);
  o.print("| J drum (cell) | "); o.print(CELL_INERTIA_KGM2, 3); o.print(" kg·m² ± "); o.print(UNC_J_REL * 100, 1); o.println(" % | config.h, measured from the ramps; inertia correction per point |");
  o.print("| Tare | "); o.print(torque::tareOffset()); o.print(" counts | "); o.print(r.tareTaken ? "step 4 of this run" : "taken before the run (W20)"); o.println(" |");
  o.print("| A0 / B0 | "); pf(o, r.a0, 5); o.print(" Nm / "); pf(o, r.b0, 7); o.print(" | ");
  o.print(r.baseTaken ? "adopted (W02)" : "pre-run of this run");
  if (!isnan(r.a0Old)) { o.print(", before "); pf(o, r.a0Old, 5); o.print(" / "); pf(o, r.b0Old, 7); } o.println(" |");
  o.print("| A1 / B1 / J_wheel | ");
  if (r.wheelUsed) { o.print(settings::wheelA1(), 5); o.print(" / "); o.print(settings::wheelB1(), 8); o.print(" / "); pf(o, wheel::jWheelKgm2(), 4);
    { char org[140]; originText(settings::wheelOrigin(), org, sizeof(org));
      o.print(r.wheelFresh ? " kg·m² | pre-run of this run (wheel spin-down), J " : " kg·m² | stored, same wheel ("); if (!r.wheelFresh) { o.print(org); o.print("), J "); } } o.print(wheel::jWheelMeasured() ? "measured (bifilar)" : "ESTIMATED (WHEEL_J_FACTOR)"); o.println(" |"); }
  else o.println("— | not applied |");
  if (r.wheelFresh && r.prevSame && !isnan(r.a1Old)) { char org[140]; originText(r.woOld, org, sizeof(org));
    o.print("| A1 / B1 before | "); o.print(r.a1Old, 5); o.print(" / "); o.print(r.b1Old, 8); o.print(" | "); o.print(org);
    o.println(r.prevSame ? ", same wheel |" : ", other set-up |"); }
  o.print("| Wheel circumference | "); pf(o, settings::wheelCircM(), 4); o.println(" m | speed ratio |");
  o.print("| Type B relative | k "); o.print(UNC_K_REL, 4); o.print(" · L "); o.print(UNC_ARM_REL, 4); o.print(" · N "); o.print(UNC_N_REL, 4);
  o.print(" · p "); o.print(UNC_P_REL, 4); o.print(" · bearing "); o.print(UNC_BEARING_REL, 4); o.print(" · wheel ");
  o.print(r.wheelUsed ? (wheel::jWheelMeasured() ? UNC_WHEEL_REL : UNC_WHEEL_EST_REL) : 0.0f, 4);
  o.print(" · remount "); o.print(UNC_REMOUNT_REL, 4); o.print(" · drift "); o.print(UNC_DRIFT_FRAC, 2); o.println("·|k−1| | config.h |");
  o.println();
  if (r.preN) {
    o.println("## Idle loss pre-run");
    o.println("| v km/h | M Nm | M raw Nm | J·dω/dt Nm | σ_U Nm |"); o.println("|---|---|---|---|---|");
    for (uint8_t i = 0; i < r.preN; i++) { const Point& p = r.pre[i]; o.print("| "); pf(o, p.v, 1); o.print(" | "); pf(o, p.m, 4); o.print(" | "); pf(o, p.mRaw, 4);
      o.print(" | "); pf(o, p.mInert, 4); o.print(" | "); pf(o, p.sd, 4); o.println(" |"); }
    o.println();
  }
  if (r.warmN) {
    o.print("## Warm-up "); o.print(WARMUP_KMH, 1); o.println(" km/h");
    o.println("| min | M Nm | P W | Crr corr. | p bar | T AirSpy °C |"); o.println("|---|---|---|---|---|---|");
    for (uint8_t i = 0; i < r.warmN; i++) { const Warm& w = r.warm[i]; o.print("| "); o.print(w.min); o.print(" | "); pf(o, w.m, 4); o.print(" | "); pf(o, w.p, 1);
      o.print(" | "); pf(o, w.crr, 5); o.print(" | "); pf(o, w.bar, 2); o.print(" | "); pf(o, w.tTire, 1); o.println(" |"); }
    if (r.warmN > WARMUP_STABLE_MIN) { const float a = r.warm[r.warmN - 1 - WARMUP_STABLE_MIN].p, b = r.warm[r.warmN - 1].p;
      o.println(); o.print("Change in the last "); o.print(WARMUP_STABLE_MIN); o.print(" min: "); pf(o, (b / a - 1.0f) * 100.0f, 1); o.println(" %"); }
    if (r.warmSettledMin) {
      o.println(); o.print("Ended after "); o.print(r.warmSettledMin); o.print(" min: settled (last ");
      o.print(WARMUP_STABLE_MIN); o.print(" minute values of M within "); o.print(WARMUP_STABLE_NM, 3);
      o.print(" Nm, AirSpy temperature rise at most "); o.print(WARMUP_TTIRE_K_PER_MIN, 1); o.println(" K/min).");
    }
    o.println();
  }
  if (r.measN || r.anchorPreN) {
    o.println("## Measurement points");
    o.println("Order: reference point right after the warm-up, then the plateaus ascending with the reference point between them, then the reference point again (anchor). M is corrected for J·dω/dt.");
    o.println();
    o.println("| Part | v km/h | Point | M Nm | M raw Nm | J·dω/dt Nm | dv/dt net | σ_U Nm | Ripple Nm | I_mot A | U_bus V | p bar | T AirSpy | valid |");
    o.println("|---|---|---|---|---|---|---|---|---|---|---|---|---|---|");
    auto row = [&](const char* kind, const Point& p) {
      o.print("| "); o.print(kind); o.print(" | "); pf(o, p.v, 2); o.print(" | "); o.print(p.k + 1); o.print(" | "); pf(o, p.m, 4); o.print(" | "); pf(o, p.mRaw, 4);
      o.print(" | "); pf(o, p.mInert, 4); o.print(" | "); pf(o, p.dvdtNet, 3); o.print(" | "); pf(o, p.sd, 4); o.print(" | "); pf(o, p.ripple, 3);
      o.print(" | "); pf(o, p.imot, 2); o.print(" | "); pf(o, p.vin, 1); o.print(" | "); pf(o, p.bar, 2); o.print(" | "); pf(o, p.tTire, 1);
      o.print(" | "); o.print(p.ok ? "yes" : "no"); o.println(" |"); };
    for (uint8_t i = 0; i < r.anchorPreN; i++) row("Reference before", r.anchorPre[i]);
    for (uint8_t i = 0; i < r.measN; i++) row("Plateau", r.meas[i]);
    for (uint8_t i = 0; i < r.midN; i++) row("Reference between", r.mid[i]);
    for (uint8_t i = 0; i < r.anchorN; i++) row("Reference after", r.anchor[i]);
    o.println();
    o.println("## Result per plateau");
    o.println("u(Crr) with k = 1; type A from the pooled spread of the points over all plateaus (degrees of freedom ν), type B from config.h incl. remounting and drift normalisation, idle loss from the pre/post drift or the criterion; ν_eff after Welch-Satterthwaite. Not included: drum surface (compare only within one drum revision), calibration above 9.8 N (TBD). Crr norm. = Crr corr. · k: normalised with the reference points to the tire state right after the warm-up (calc/drift.h; same relative drift at every speed assumed).");
    o.println();
    o.println("| v km/h | n | M Nm | σ Nm | F_roll N | Crr raw | Crr corr. | u(Crr) k=1 | ν | u_A/M | k drift | Crr norm. | ν_eff |"); o.println("|---|---|---|---|---|---|---|---|---|---|---|---|---|");
    for (uint8_t i = 0; i < r.plateauN; i++) { const PlStat s = plateauStat(r, i);
      o.print("| "); o.print(r.plateaus[i], 1); o.print(" | "); o.print(s.n); o.print("/"); o.print(s.all); o.print(" | "); pf(o, s.m, 4); o.print(" | "); pf(o, s.sd, 4);
      o.print(" | "); pf(o, s.froll, 3); o.print(" | "); pf(o, s.cRaw, 5); o.print(" | "); pf(o, s.cCorr, 5); o.print(" | ± "); pf(o, s.u, 5);
      o.print(" | "); o.print(s.dof); o.print(" | "); pf(o, isnan(s.uA) || isnan(s.m) ? NAN : s.uA / (s.m - lossNm(r, s.v)) * 100.0f, 2); o.print(" % | ");
      pf(o, s.kDrift, 4); o.print(" | "); pf(o, s.cNorm, 5); o.print(" | "); pf(o, s.nuEff, 0); o.println(" |"); }
    o.println();
  }
  if (r.anchorPreN || r.anchorN || refOnly(r)) {
    o.print("## Anchor "); o.print(r.anchorKmh, 1); o.println(" km/h");
    float d; bool have; anchorDrift(r, d, have);
    if (have) { o.print("ΔM "); pf(o, d, 4); o.print(" Nm · ΔCrr "); pf(o, crrRaw(r, d), 5); o.print(" · "); pf(o, fabsf(d) / rDrum(), 3);
      o.print(" N on F_roll (limit "); o.print(RUN_ANCHOR_WARN_N, 2); o.println(refOnly(r) ? " N), last minus first third of the block" : " N), after minus before"); }
    else o.println("no valid comparison (reference before or after missing)");
    { calc::RefSample rs[SEQ_MAX + 2]; const int nr = refSamples(r, rs, SEQ_MAX + 2);
      if (nr >= 2) { o.println(); o.println("| t s | F_roll N | k |"); o.println("|---|---|---|");
        for (int i = 0; i < nr; i++) { o.print("| "); o.print(rs[i].tS, 0); o.print(" | "); pf(o, rs[i].fN, 3); o.print(" | "); pf(o, rs[0].fN / rs[i].fN, 4); o.println(" |"); } } }
    o.println();
  }
  o.println("## Idle loss pre/post");
  if (r.postN) {
    o.print("Mean of "); o.print(RUN_BASELINE_POINTS); o.println(" points per speed; spread = max − min within pre and post.");
    if (r.baseTaken) o.println("Pre-run skipped: \"pre\" is the stored idle-loss model at the plateau speed.");
    o.println(); o.println("| v km/h | pre Nm | spread | post Nm | spread | Δ on F_roll N |"); o.println("|---|---|---|---|---|---|");
    for (uint8_t k = 0; k < r.plateauN; k++) { const Drift d = drift(r, k); o.print("| "); pf(o, r.plateaus[k], 1); o.print(" | "); pf(o, d.pre, 4); o.print(" | "); pf(o, d.preSpread, 4);
      o.print(" | "); pf(o, d.post, 4); o.print(" | "); pf(o, d.postSpread, 4); o.print(" | "); pf(o, isnan(d.n) ? NAN : fabsf(d.n), 3); o.println(" |"); }
  } else o.println("Post-run not driven (W05).");
  o.println();
  o.println("## Warnings");
  if (!r.warnN) o.println("none");
  for (uint8_t i = 0; i < r.warnN; i++) { o.print("- "); o.println(r.warn[i]); }
  o.println();
  o.println("## Raw data");
  o.print(r.fileCsv); o.println(" · columns:kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok");
}

void csvPoint(Print& o, const Record& r, const char* kind, const Point& p) {
  o.print(kind); o.print(','); o.print(p.plateau); o.print(','); o.print(p.k); o.print(',');
  o.print((p.tMs - r.startMs) / 1000); o.print(',');
  pf(o, p.v, 2); o.print(','); pf(o, p.vSd, 3); o.print(','); pf(o, p.m, 5); o.print(','); pf(o, p.mRaw, 5); o.print(',');
  pf(o, p.mInert, 5); o.print(','); pf(o, p.sd, 5); o.print(','); pf(o, p.ripple, 4); o.print(','); pf(o, p.dvdtNet, 4); o.print(',');
  pf(o, p.imot, 2); o.print(','); pf(o, p.vin, 2); o.print(','); pf(o, p.tfet, 1); o.print(','); pf(o, p.tmot, 1); o.print(',');
  pf(o, p.bar, 2); o.print(','); pf(o, p.tTire, 1); o.print(','); o.print(p.revs); o.print(','); o.print(p.realRevs ? 1 : 0); o.print(','); o.println(p.ok ? 1 : 0);
}
void writeCsv(Print& o, const Record& r) {
  o.print("# Measurement run "); o.print(r.id); o.print("  U="); o.print(settings::drumCircumferenceM(), 4);
  o.print(" r="); o.print(rDrum(), 4); o.print(" L="); o.print(settings::torqueArmM(), 4);
  o.print(" N_per_count="); o.print(settings::loadcellNPerCount(), 8); o.print(" load_N="); pf(o, r.loadN, 1);
  o.print(" tire_new="); o.print(r.meta.tireNew); o.print(" tire_thickness_mm="); pf(o, r.meta.treadMm, 2);   // 2026-11-26
  o.print(" tare_counts="); o.print(torque::tareOffset());
  o.print(" A0="); pf(o, r.a0, 5); o.print(" B0="); pf(o, r.b0, 7);
  if (r.wheelUsed) { o.print(" A1="); o.print(settings::wheelA1(), 6); o.print(" B1="); o.print(settings::wheelB1(), 9);
    o.print(" U_wheel="); o.print(settings::wheelCircM(), 4); o.print(" J_wheel="); o.print(wheel::jWheelKgm2(), 5);
    o.print(" J_wheel_src="); o.print(wheel::jWheelMeasured() ? "meas" : "est"); }
  o.print(" J_drum="); o.print(CELL_INERTIA_KGM2, 3);
  o.print(" unc_k="); o.print(UNC_K_REL, 4); o.print(" unc_arm="); o.print(UNC_ARM_REL, 4); o.print(" unc_n="); o.print(UNC_N_REL, 4);
  o.print(" unc_p="); o.print(UNC_P_REL, 4); o.print(" unc_bearing="); o.print(UNC_BEARING_REL, 4);
  o.print(" unc_rad="); o.print(r.wheelUsed ? (wheel::jWheelMeasured() ? UNC_WHEEL_REL : UNC_WHEEL_EST_REL) : 0.0f, 4);
  o.print(" unc_j="); o.print(UNC_J_REL, 3); o.print(" unc_remount="); o.print(UNC_REMOUNT_REL, 4); o.print(" unc_drift_frac="); o.print(UNC_DRIFT_FRAC, 2); o.print(" drift_limit_N="); o.print(RUN_DRIFT_LIMIT_N, 3);
  o.print(" source="); o.println(revsrc::sourceName());
  o.println("kind,plateau,k,t_s,v_kmh,v_sd,m_Nm,m_raw_Nm,m_inert_Nm,sd_Nm,ripple_Nm,dvdt_net,i_mot,v_in,t_fet,t_mot,p_bar,t_tire,revs,real_revs,ok");
  for (uint8_t i = 0; i < r.preN; i++)    csvPoint(o, r, "baseline_pre", r.pre[i]);
  for (uint8_t i = 0; i < r.warmN; i++) { const Warm& w = r.warm[i];
    o.print("warmup,0,"); o.print(w.min); o.print(','); o.print(w.min * 60); o.print(','); o.print(WARMUP_KMH, 2);
    o.print(",,"); pf(o, w.m, 5); o.print(",,,,,,,,,,"); pf(o, w.bar, 2); o.print(','); pf(o, w.tTire, 1); o.println(",,,1"); }
  for (uint8_t i = 0; i < r.anchorPreN; i++) csvPoint(o, r, "anchor_pre", r.anchorPre[i]);
  for (uint8_t i = 0; i < r.measN; i++)   csvPoint(o, r, "measure", r.meas[i]);
  for (uint8_t i = 0; i < r.midN; i++)    csvPoint(o, r, "anchor_mid", r.mid[i]);
  for (uint8_t i = 0; i < r.anchorN; i++) csvPoint(o, r, "anchor_post", r.anchor[i]);
  for (uint8_t i = 0; i < r.postN; i++)   csvPoint(o, r, "baseline_post", r.post[i]);
}

// report.pdf (2026-11-28): the two-page test report, layout in calc/report_pdf.h, the same
// code as the host tool tools/report_pdf. Fills its Data from the run record.
bool writePdf(const Record& r, fs::FS* fsp) {
  if (!fsp || !r.filePdf[0]) return false;
  std::unique_ptr<calc::report::Data> dp(new (std::nothrow) calc::report::Data());
  if (!dp) { logger::fail("report.pdf: no memory"); return false; }
  calc::report::Data& d = *dp;
  const Meta& m = r.meta;
  snprintf(d.id, sizeof(d.id), "%s", r.id);
  snprintf(d.url, sizeof(d.url), REPORT_URL_BASE "%s", r.id);
  snprintf(d.tire, sizeof(d.tire), "%s", m.tire); snprintf(d.etrto, sizeof(d.etrto), "%s", m.etrto);
  snprintf(d.tube, sizeof(d.tube), "%s", m.tube); snprintf(d.rim, sizeof(d.rim), "%s", m.rim);
  snprintf(d.hub, sizeof(d.hub), "%s", m.hub); snprintf(d.note, sizeof(d.note), "%s", m.note);
  fmtTime(m.epoch, d.start, sizeof(d.start), true);
  if (isnan(m.treadMm)) snprintf(d.tireState, sizeof(d.tireState), "%s · thickness not measured", m.tireNew == 1 ? "new" : m.tireNew == 0 ? "ridden" : "state not stated");
  else snprintf(d.tireState, sizeof(d.tireState), "%s · thickness %.2f mm", m.tireNew == 1 ? "new" : m.tireNew == 0 ? "ridden" : "state not stated", m.treadMm);
  snprintf(d.fw, sizeof(d.fw), "%s", FW_COMMIT);
  snprintf(d.ctrlFw, sizeof(d.ctrlFw), "%u.%u", static_cast<unsigned>(vesc::fwMajor()), static_cast<unsigned>(vesc::fwMinor()));
  snprintf(d.source, sizeof(d.source), "%s", revsrc::sourceName());
  fmtTime(settings::calibEpoch(), d.calWhen, sizeof(d.calWhen), true);
  { char why[150]; calib::validity(why, sizeof(why));   // "23.696 µN/count · 2026-11-28 13:18, direct"
    const char* c = strrchr(why, ','); snprintf(d.calMethod, sizeof(d.calMethod), "%s", c ? c + 2 : "—"); }
  snprintf(d.fileMd, sizeof(d.fileMd), "%s", r.fileMd); snprintf(d.fileCsv, sizeof(d.fileCsv), "%s", r.fileCsv);
  snprintf(d.fileRaw, sizeof(d.fileRaw), "%s", r.rawFile);
  d.barCold = m.bar; d.barWarm = r.barWarm; d.loadKg = m.loadKg; d.loadN = r.loadN; d.loadMeasured = !isnan(m.loadMeasKg);
  d.tTireWarm = r.tTireWarm; d.tAirStart = m.tempC; d.tAirEnd = m.tempEndC; d.durationMin = static_cast<int>((r.endMs - r.startMs) / 60000);
  d.refKmh = r.anchorKmh; d.rDrum = rDrum(); d.uDrum = settings::drumCircumferenceM(); d.jDrum = CELL_INERTIA_KGM2; d.uJRel = UNC_J_REL;
  d.arm = settings::torqueArmM(); d.npc = settings::loadcellNPerCount();
  d.a0 = r.a0; d.b0 = r.b0; d.a0Old = r.a0Old; d.b0Old = r.b0Old; d.haveBase = !isnan(r.a0);
  d.a1 = settings::wheelA1(); d.b1 = settings::wheelB1(); d.uWheel = settings::wheelCircM(); d.wheelUsed = r.wheelUsed;
  d.jWheel = wheel::jWheelKgm2(); d.jMeasured = wheel::jWheelMeasured();
  d.tareSigmaN = countsToFrollN(r.tareSigma); d.tarePpN = countsToFrollN(r.tarePp); d.zeroEndN = r.zeroEndN;
  d.zeroLimitN = RUN_ZERO_LIMIT_N; d.driftLimitN = RUN_DRIFT_LIMIT_N;
  d.uncK = UNC_K_REL; d.uncArm = UNC_ARM_REL; d.uncN = UNC_N_REL; d.uncP = UNC_P_REL; d.uncBearing = UNC_BEARING_REL;
  d.uncWheel = wheel::jWheelMeasured() ? UNC_WHEEL_REL : UNC_WHEEL_EST_REL;
  d.uncRemount = UNC_REMOUNT_REL; d.uncDriftFrac = UNC_DRIFT_FRAC;
  d.warmSettledMin = r.warmSettledMin; d.warmStableMin = WARMUP_STABLE_MIN; d.warmStableNm = WARMUP_STABLE_NM;
  for (uint8_t i = 0; i < r.warmN && d.warmN < calc::report::MAX_WARM; i++) {
    const Warm& w = r.warm[i]; d.warm[d.warmN++] = {w.min, w.m, w.p, w.crr, w.bar, w.tTire}; }
  for (uint8_t i = 0; i < r.plateauN && d.plN < calc::report::MAX_PL; i++) {
    const PlStat s = plateauStat(r, i);
    calc::report::Pl& p = d.pl[d.plN++];
    p.v = s.v; p.vNom = r.plateaus[i]; p.m = s.m; p.sd = s.sd; p.froll = s.froll; p.cRaw = s.cRaw; p.cCorr = s.cCorr; p.u = s.u; p.uA = s.uA;
    p.uIdleRel = s.uIdleRel; p.uSyncRel = s.uSyncRel; p.uInertRel = s.uInertRel; p.n = s.n; p.all = s.all; p.dof = s.dof;
    p.kDrift = s.kDrift; p.nuEff = s.nuEff;
    // The report shows the drift-normalised values, as vmrr.de does (review 2026-11-30).
    if (!isnan(s.kDrift) && !isnan(s.cNorm)) { d.driftNorm = true; p.froll *= s.kDrift; p.cCorr = s.cNorm; p.u *= s.kDrift; p.uA *= s.kDrift; }
  }
  auto add = [&](uint8_t kind, const Point* p, uint8_t n) {
    for (uint8_t i = 0; i < n && d.ptN < calc::report::MAX_PT; i++)
      d.pt[d.ptN++] = {kind, p[i].plateau, p[i].v, p[i].vSd, p[i].m, p[i].mInert, p[i].sd, p[i].ripple, p[i].bar, p[i].tTire, p[i].ok};
  };
  add(calc::report::PRE, r.pre, r.preN); add(calc::report::ANCHOR_PRE, r.anchorPre, r.anchorPreN);
  add(calc::report::MEAS, r.meas, r.measN); add(calc::report::ANCHOR_POST, r.anchor, r.anchorN);
  add(calc::report::POST, r.post, r.postN);
  for (uint8_t i = 0; i < r.warnN && d.warnN < calc::report::MAX_WARN; i++) snprintf(d.warn[d.warnN++], sizeof(d.warn[0]), "%s", r.warn[i]);
  File f = fsp->open(r.filePdf, "w");
  if (!f) return false;
  const bool ok = calc::report::write(d, [](void* ctx, const char* p, size_t n) {
    return static_cast<File*>(ctx)->write(reinterpret_cast<const uint8_t*>(p), n) == n; }, &f);
  f.close();
  if (!ok) logger::fail("report.pdf: write failed");
  return ok;
}

// /vmrr/timing.md: copy of the learned machine times (read only, the flash holds them).
void writeTimingMd(fs::FS& f) {
  char p[48]; snprintf(p, sizeof(p), "%s/timing.md", storage::ROOT_DIR);
  File o = f.open(p, "w");
  if (!o) return;
  const calc::Timing& t = settings::timing();
  const calc::TimeModel m = calc::timeModel(t, settings::timingStart(), RT_SAME_KMH);
  char ts[24] = "unknown"; if (t.epoch) calc::fmtTime(t.epoch, ts, sizeof(ts), true);
  o.println("# Run timing");
  o.println();
  o.println("Machine times of the guided run as the stand has learned them (firmware calc/runtime.h):");
  o.println("per key the means of the last three completed runs, the estimate is their mean; before");
  o.println("the first run the start value from config.h (RT_*). A plateau change takes settle +");
  o.println("rate * |dv|, a point POINT / v. Read only: the stand keeps these in its flash and rewrites");
  o.println("this file at the end of every run.");
  o.println();
  o.printf("Updated: %s\n\n", ts);
  o.println("| Key | Unit | Estimate | Last runs, newest first | Start value |");
  o.println("|---|---|---|---|---|");
  for (uint8_t k = 0; k < calc::TK_N; k++) {
    char last[48] = "—"; size_t n = 0;
    for (uint8_t i = 0; i < t.w[k].n && n < sizeof(last) - 12; i++) n += snprintf(last + n, sizeof(last) - n, "%s%.2f", i ? " · " : "", t.w[k].v[i]);
    o.printf("| %s | %s | %.2f | %s | %.2f |\n", calc::timeKeyName(k), calc::timeKeyUnit(k), m.s[k], last, settings::timingStart()[k]);
  }
  o.close();
}

// completed: the run ended with its report page (not aborted).
void writeFiles(Record& r, bool completed) {
  // The end of an earlier pressure of a series was taken when the next one began (nextPressure).
  if (!r.endMs) { r.endMs = millis(); r.readsEnd = torque::readsTotal(); }
  if (isnan(r.meta.tempEndC)) r.meta.tempEndC = tirepressure::tempC();
  if (!r.rawFile[0] && rawlog::fileName()[0]) {
    snprintf(r.rawFile, sizeof(r.rawFile), "%s (%s)", rawlog::fileName(), storage::name(rawlog::media()));
    rawNote("run end, protocol %s/%s/protocol.md", storage::ROOT_DIR, r.id);
  }
  // Into the run's session directory /vmrr/<id>/ (storage.h, since 2026-11-26), on the SD
  // card when it is ready, otherwise in the flash (storage::protocolMedia).
  char dir[96];
  snprintf(dir, sizeof(dir), "%s/%s", storage::ROOT_DIR, r.id);
  snprintf(r.fileMd, sizeof(r.fileMd), "%s/protocol.md", dir);
  snprintf(r.fileCsv, sizeof(r.fileCsv), "%s/points.csv", dir);
  snprintf(r.filePdf, sizeof(r.filePdf), "%s/report.pdf", dir);
  const storage::Media m = storage::protocolMedia();
  r.fileMedia = static_cast<uint8_t>(m);
  fs::FS* fsp = storage::fs(m);
  if (m == storage::SD_CARD) storage::lockSd();
  if (fsp) storage::makeDir(*fsp, dir);
  File f = fsp ? fsp->open(r.fileMd, "w") : File();
  if (f) { writeMd(f, r); f.close(); } else { r.fileMd[0] = '\0'; logger::fail("Report not written: file system"); }
  f = fsp ? fsp->open(r.fileCsv, "w") : File();
  if (f) { writeCsv(f, r); f.close(); } else r.fileCsv[0] = '\0';
  // report.pdf is no longer written on the stand (builder 2026-11-28): calc::report::write()
  // needs about 5.4 KB of stack and overflowed the 8 KB loopTask at the end of run
  // schwalbe-sx-r-42-406-2026-11-28-1806 (protocol and points were already written). The PDF is
  // made on the PC when the run is pulled off the card (tools/report_pdf, same layout code).
  r.filePdf[0] = '\0'; (void)writePdf;
  if (m == storage::SD_CARD && fsp) writeTimingMd(*fsp);
  // Into the index of reference runs for later warm-ups (refruns.h, 2026-12-05): only a completed
  // run whose warm-up settled or ran its full time; an aborted run or a warm-up cut short (W11)
  // would hand a cold tire's power on as the reference (review 2026-12-06).
  if (fsp && completed && r.warmN && !r.warmCut) {
    calc::refruns::Run rr;
    snprintf(rr.id, sizeof(rr.id), "%s", r.id);
    calc::refruns::put(rr.tire, sizeof(rr.tire), r.meta.tire, strlen(r.meta.tire));
    calc::refruns::put(rr.etrto, sizeof(rr.etrto), r.meta.etrto, strlen(r.meta.etrto));
    fmtTime(r.meta.epoch, rr.start, sizeof(rr.start), true);
    calc::refruns::drumLabel(settings::standRev(), rr.drum, sizeof(rr.drum));
    rr.bar = r.meta.bar; rr.w = r.warm[r.warmN - 1].p;
    refruns::append(*fsp, rr);
  }
  if (m == storage::SD_CARD) storage::unlockSd();
  Serial.print("# Report ("); Serial.print(storage::name(m)); Serial.print("): "); Serial.print(r.fileMd);
  Serial.print("  Data: "); Serial.println(r.fileCsv);
}

void abortRun(const char* why) {
  if (g_step == S_ABORT || g_step == S_OFF) return;
  strncpy(g_r.abortWhy, why ? why : "aborted", sizeof(g_r.abortWhy) - 1);
  if (g_ser.n) warn("W27", "Pressure series cancelled: %u finished pressures without post-run, not written", static_cast<unsigned>(g_ser.n));
  g_ser.n = 0;
  warn("W06", "Run aborted in step %u: %s", static_cast<unsigned>(g_step), g_r.abortWhy);
  bleeder::zero();
  go(S_ABORT);   // first, so that the sequence callback (seqDone) does not land here again
  if (state::phase() != state::IDLE && state::phase() != state::FAULT) state::stopRun();
  state::wizardAck();
  torque::sampleStop();
  writeFiles(g_r, false);
  // No "Aborted" page (builder 2026-11-29): the only caller is Cancel run, the operator knows.
  // The protocol keeps the reason (W06, ABORTED line); the window closes to Manual.
  go(S_OFF);
}

// STOP or FAULT ends only the current step (builder 2026-11-29): the drum brakes, the run
// stays on the step and offers Repeat (the whole step from its start, once the drum stands
// and the fault has cleared), Back and Cancel. Before, both aborted the whole run.
void stepStop(const char* why) {
  if (g_r.stopped || g_step == S_OFF || g_step == S_ABORT || g_step == S_REPORT) return;
  g_r.stopped = true;
  bleeder::zero();
  snprintf(g_r.stopWhy, sizeof(g_r.stopWhy), "%s", why && *why ? why : "STOP pressed");
  warn("W23", "Step %u stopped: %s", static_cast<unsigned>(g_step), g_r.stopWhy);
  rawNote("event step_stopped step=%u sub=%u why=%s", static_cast<unsigned>(g_step), static_cast<unsigned>(g_sub), g_r.stopWhy);
  notify::send(notify::URGENT, "stop_sign", "Stopped", "%s", g_r.stopWhy);
  state::tireWatch(false);
  torque::sampleStop();
  const state::Phase ph = state::phase();
  if (ph != state::IDLE && ph != state::FAULT && ph != state::COAST) state::stopRun();
  state::wizardAck();
}
void startWarmup() {
  if (!state::startHold(WARMUP_KMH)) { stepStop(logger::lastNote()); return; }
  go(S_WARMUP); g_r.warmStartMs = millis(); g_r.warmCut = false; g_r.warmN = 0; g_r.warmSettledMin = 0; g_r.wSumM = g_r.wSumP = g_r.wSumC = 0; g_r.wCnt = 0;
}
void startPlateaus() {
  g_r.measN = 0; g_r.anchorPreN = 0; g_r.midN = 0;
  go(S_PLATEAUS);
  if (!state::startSequence(state::RUN_MEASURE, g_r.seq, g_r.seqN, refOnly(g_r) ? RUN_REF_ONLY_POINTS : RUN_POINTS_PER_PLATEAU, false, onMeasPoint, seqDone))
    stepStop(logger::lastNote());
}
void startAnchor() {
  g_r.anchorN = 0;
  go(S_ANCHOR);
  if (!state::startSequence(state::RUN_MEASURE, &g_r.anchorKmh, 1, RUN_POINTS_PER_PLATEAU, false, onAnchorPoint, seqDone))
    stepStop(logger::lastNote());
}

// ------------------------------------------------------------- Start
// Reference point = warm-up speed; the plateaus follow in ascending order, with the reference
// point again between two plateaus (2026-11-28, calc/drift.h) -- not next to a plateau at the
// reference speed itself, that one serves as a reference sample. The last reference is S_ANCHOR.
void buildSeq() {
  g_r.seqN = 0;
  auto atRef = [](float v) { return fabsf(v - g_r.anchorKmh) < RUN_REF_MATCH_KMH; };
  if (refOnly(g_r)) { g_r.seqPl[0] = 0; g_r.seq[0] = g_r.plateaus[0]; g_r.seqN = 1; return; }
  g_r.seqPl[g_r.seqN] = -1; g_r.seq[g_r.seqN++] = g_r.anchorKmh;
  for (uint8_t i = 0; i < g_r.plateauN && g_r.seqN + 2 <= SEQ_MAX; i++) {
    g_r.seqPl[g_r.seqN] = static_cast<int8_t>(i); g_r.seq[g_r.seqN++] = g_r.plateaus[i];
    if (i + 1 < g_r.plateauN && !atRef(g_r.plateaus[i]) && !atRef(g_r.plateaus[i + 1])) {
      g_r.seqPl[g_r.seqN] = -1; g_r.seq[g_r.seqN++] = g_r.anchorKmh;
    }
  }
}

// Reference samples of this run (calc/drift.h): before, between, the plateau at the reference
// speed, after. F_roll per group, time = mean point time.
int refSamples(const Record& r, calc::RefSample* out, int max) {
  int n = 0;
  auto group = [&](const Point* pts, uint8_t cnt, int key, bool byKey) {
    double sm = 0, sv = 0, st = 0; int k = 0;
    for (uint8_t i = 0; i < cnt; i++) { const Point& p = pts[i];
      if (byKey && p.plateau != key) continue;
      if (!p.ok || isnan(p.m)) continue;
      sm += p.m; sv += p.v; st += (p.tMs - r.startMs) / 1000.0; k++; }
    if (!k || n >= max) return;
    const float v = static_cast<float>(sv / k);
    out[n++] = {static_cast<float>(st / k), (static_cast<float>(sm / k) - lossNm(r, v)) / rDrum()};
  };
  if (refOnly(r)) {   // first, middle and last third of the block
    const uint8_t t = thirdN(r);
    if (t) { group(r.meas, t, 0, false); group(r.meas + t, r.measN - 2 * t, 0, false); group(r.meas + r.measN - t, t, 0, false); }
    calc::sortSamples(out, n);
    return n;
  }
  group(r.anchorPre, r.anchorPreN, 0, false);
  for (uint8_t s = 1; s < r.seqN; s++) if (r.seqPl[s] < 0) group(r.mid, r.midN, s, true);
  for (uint8_t i = 0; i < r.plateauN; i++) if (fabsf(r.plateaus[i] - r.anchorKmh) < RUN_REF_MATCH_KMH) group(r.meas, r.measN, i, true);
  group(r.anchor, r.anchorN, 0, false);
  calc::sortSamples(out, n);
  return n;
}
// Speeds of this run (2026-11-26): bit i = Setup plateau i is measured. Default all; only
// in step 1, and never none. Baseline pre/post, points and report all use this list.
void selectPlateaus(uint32_t mask) {
  const uint8_t n = settings::plateauCount();
  uint8_t k = 0;
  for (uint8_t i = 0; i < n; i++) if (mask & (1UL << i)) k++;
  if (!k) return;
  g_r.plateauN = 0;
  for (uint8_t i = 0; i < n; i++) if (mask & (1UL << i)) g_r.plateaus[g_r.plateauN++] = settings::plateauKmh(i);
  buildSeq();
}

void startRun() {
  {
    Lock l;
    g_r.~Record();
    new (&g_r) Record();   // no temporary on the main loop's stack
  }
  g_r.startMs = millis();
  live::armClear();
  state::runTimesReset();
  state::tireWatchNewRun();
  g_r.readsStart = torque::readsTotal();
  // Preselected: only the reference speed (WARMUP_KMH, builder 2026-11-30); the other Setup
  // speeds are offered in step 1 as options. Without a Setup speed there: all of them.
  g_r.plateauN = 0;
  for (uint8_t i = 0; i < settings::plateauCount(); i++)
    if (fabsf(settings::plateauKmh(i) - WARMUP_KMH) < RUN_REF_MATCH_KMH) g_r.plateaus[g_r.plateauN++] = settings::plateauKmh(i);
  if (!g_r.plateauN) {
    g_r.plateauN = settings::plateauCount();
    for (uint8_t i = 0; i < g_r.plateauN; i++) g_r.plateaus[i] = settings::plateauKmh(i);
  }
  g_r.loadN = state::loadN();
  g_r.meta.loadKg = isnan(g_r.loadN) ? NAN : g_r.loadN / GRAVITY_MS2;
  // Prefill the header data of the last run (NVS): after an abort or restart, don't start from scratch.
  { const settings::RunMeta& rm = settings::runMeta();
    strncpy(g_r.meta.tire, rm.tire, sizeof(g_r.meta.tire) - 1);
    strncpy(g_r.meta.rim, rm.rim, sizeof(g_r.meta.rim) - 1);
    strncpy(g_r.meta.hub, rm.hub, sizeof(g_r.meta.hub) - 1);
    strncpy(g_r.meta.note, rm.note, sizeof(g_r.meta.note) - 1);
    strncpy(g_r.meta.etrto, rm.etrto, sizeof(g_r.meta.etrto) - 1);
    strncpy(g_r.meta.tube, rm.tube, sizeof(g_r.meta.tube) - 1);
    g_r.meta.tempC = rm.tempC; g_r.meta.posMm = rm.posMm;
    if (!isnan(rm.loadKg) && rm.loadKg > 0) { g_r.meta.loadKg = rm.loadKg; g_r.loadN = rm.loadKg * GRAVITY_MS2; }
    g_r.meta.bar = tirepressure::fresh() ? tirepressure::liveBar() : rm.bar; }
  g_r.a0Old = settings::baselineA0(); g_r.b0Old = settings::baselineB0();
  g_r.anchorKmh = WARMUP_KMH;
  buildSeq();
  storage::sessionName(g_r.id, sizeof(g_r.id));   // also the name of the session directory
  go(S_META);
}

void setMeta(char key, const char* val) {
  Meta& m = g_r.meta;
  const float f = atof(val);
  switch (key) {
    case 't': strncpy(m.tire, val, sizeof(m.tire) - 1); break;
    case 'w': strncpy(m.rim, val, sizeof(m.rim) - 1); m.rim[sizeof(m.rim) - 1] = 0; break;     // rim
    case 'h': strncpy(m.hub, val, sizeof(m.hub) - 1); m.hub[sizeof(m.hub) - 1] = 0; break;     // hub
    case 'q': {   // wheel profile by index (profiles.h): takes over its four parts and the ETRTO
      if (g_step != S_META) break;   // the wheel is fixed once the run is past step 1
      profiles::Profile p;
      if (!profiles::get(atoi(val), p)) { g_r.profile = -1; break; }
      g_r.profile = atoi(val);
      snprintf(m.tire, sizeof(m.tire), "%s", p.tire.c_str()); snprintf(m.tube, sizeof(m.tube), "%s", p.tube.c_str());
      snprintf(m.rim, sizeof(m.rim), "%s", p.rim.c_str()); snprintf(m.hub, sizeof(m.hub), "%s", p.hub.c_str());
      snprintf(m.etrto, sizeof(m.etrto), "%s", profiles::etrto(p.tire.c_str()).c_str());
      // Wheel load = load without wheel (measured once) + this wheel, weighed (builder 2026-11-30).
      m.load0Kg = settings::loadNoWheelKg(); m.wheelKg = p.mWheel;
      if (!isnan(m.load0Kg) && !isnan(m.wheelKg)) {
        m.loadMeasKg = NAN; m.loadKg = m.load0Kg + m.wheelKg; g_r.loadN = m.loadKg * GRAVITY_MS2; state::setLoadN(g_r.loadN);
      }
      key = 't';   // saved as the last run's header below
      break; }
    case 'n': strncpy(m.note, val, sizeof(m.note) - 1); break;
    case 'u': m.tireNew = val[0] == '1' ? 1 : val[0] == '0' ? 0 : -1; break;      // tire new / ridden
    case 'k': m.treadMm = (f > TREAD_MIN_MM && f < TREAD_MAX_MM) ? f : NAN; break;              // thickness mm
    case 'r': strncpy(m.etrto, val, sizeof(m.etrto) - 1); break;
    case 's': strncpy(m.tube, val, sizeof(m.tube) - 1); break;
    case 'b': m.bar = f > 0 ? f : NAN; if (f > 0) tirepressure::setManual(f); break;
    case 'l':   // measured (hanging scale): overrides the calculation; empty clears
      // The form sends the load it shows; unchanged from load without wheel + wheel it stays that.
      if (!isnan(m.load0Kg) && !isnan(m.wheelKg) && fabsf(f - (m.load0Kg + m.wheelKg)) <= LOAD_ENTRY_TOL_KG) break;
      m.load0Kg = NAN;   // typed over: an entered load
      m.loadMeasKg = f > 0 ? f : NAN;
      if (f > 0) { m.loadKg = f; g_r.loadN = f * GRAVITY_MS2; state::setLoadN(g_r.loadN); }
      else if (!isnan(m.loadCalcKg)) { m.loadKg = m.loadCalcKg; g_r.loadN = m.loadKg * GRAVITY_MS2; state::setLoadN(g_r.loadN); }
      break;
    case 'p': { m.posMm = static_cast<int>(f);
      const float n = settings::loadFromPosN(f / 1000.0f);
      m.loadCalcKg = isnan(n) ? NAN : n / GRAVITY_MS2;
      if (!isnan(n) && isnan(m.loadMeasKg)) { m.loadKg = m.loadCalcKg; g_r.loadN = n; state::setLoadN(n); }
      break; }
    case 'z': if (g_step == S_META) g_r.series = val[0] == '1'; break;   // pressure series (2026-11-30)
    // Automatic series: f end pressure (empty = by hand), g step, j window +-, all bar (2026-12-03).
    case 'f': if (g_step == S_META) g_r.endBar = f > 0 ? f : NAN; break;
    case 'g': if (g_step == S_META) g_r.stepBar = f; break;
    case 'j': if (g_step == S_META) g_r.winBar = f; break;
    case 'v': if (g_step == S_META) selectPlateaus(static_cast<uint32_t>(strtoul(val, nullptr, 10))); break;   // speeds
    // Browser time: only the time base. The id is fixed when step 1 is committed (tire +
    // time, calc/runid.h); overwriting it here later split run and raw log into two
    // directories (run 2026-11-30-1101: raw data in /vmrr/2026-11-30-110025, not uploaded).
    case 'd': m.epoch = static_cast<uint32_t>(strtoul(val, nullptr, 10)); m.epochMs = millis(); break;
    default: break;
  }
  if (key == 't' || key == 'w' || key == 'h' || key == 'n' || key == 'r' || key == 's' || key == 'b' || key == 'l' || key == 'p') {
    settings::RunMeta rm;
    strncpy(rm.tire, m.tire, sizeof(rm.tire)); strncpy(rm.rim, m.rim, sizeof(rm.rim)); strncpy(rm.hub, m.hub, sizeof(rm.hub)); strncpy(rm.note, m.note, sizeof(rm.note));
    strncpy(rm.etrto, m.etrto, sizeof(rm.etrto)); strncpy(rm.tube, m.tube, sizeof(rm.tube));
    rm.bar = m.bar; rm.tempC = m.tempC; rm.loadKg = m.loadKg; rm.posMm = m.posMm;
    settings::setRunMeta(rm);
  }
}

// Zero check after turning further and zero point after the run: the same calculation.
float zeroDeviationN() {
  const float m = sampleOffsetNm();
  return isnan(m) ? NAN : m / rDrum();
}

// WHEEL MODEL IS PART OF EVERY RUN (builder, 2026-11-26): it depends on tire, tube and
// rim, so it is measured in step 6 together with the idle loss. Exception: a series on
// the same wheel at different pressures -- then the stored model may be taken, but only
// if it came from the same set-up (tire, tube, wheel, ETRTO; the pressure may differ).
// Stored model of THIS profile (profiles.h): same tire, tube, rim and hub.
// Stored idle-loss model (2026-11-30): only from this stand revision and only where it was
// measured -- every plateau of this run within its pre-run's speed range.
bool storedBaselineUsable() {
  if (!settings::haveBaseline() || strcmp(settings::baselineRev(), settings::standRev()) != 0) return false;
  const float lo = settings::baselineVminKmh(), hi = settings::baselineVmaxKmh();
  if (isnan(lo) || isnan(hi)) return false;
  for (uint8_t i = 0; i < g_r.plateauN; i++)
    if (g_r.plateaus[i] < lo - IDLE_ONE_SPEED_TOL_KMH || g_r.plateaus[i] > hi + IDLE_ONE_SPEED_TOL_KMH) return false;
  return true;
}
bool storedWheelUsable() {
  profiles::Profile p;
  return profiles::get(g_r.profile, p) && p.hasModel() && !isnan(p.uWheel);
}
settings::RunMeta metaAsRunMeta() {
  settings::RunMeta m = {};
  snprintf(m.tire, sizeof(m.tire), "%s", g_r.meta.tire); snprintf(m.rim, sizeof(m.rim), "%s", g_r.meta.rim); snprintf(m.hub, sizeof(m.hub), "%s", g_r.meta.hub);
  snprintf(m.note, sizeof(m.note), "%s", g_r.meta.note); snprintf(m.etrto, sizeof(m.etrto), "%s", g_r.meta.etrto);
  snprintf(m.tube, sizeof(m.tube), "%s", g_r.meta.tube);
  m.bar = g_r.meta.bar; m.tempC = g_r.meta.tempC; m.loadKg = g_r.meta.loadKg; m.posMm = g_r.meta.posMm;
  return m;
}
// Origin of a profile's model, in the form the texts and the protocol use.
settings::WheelOrigin profileOrigin(const profiles::Profile& p) {
  settings::WheelOrigin o = {};
  snprintf(o.m.tire, sizeof(o.m.tire), "%s", p.tire.c_str()); snprintf(o.m.tube, sizeof(o.m.tube), "%s", p.tube.c_str());
  snprintf(o.m.rim, sizeof(o.m.rim), "%s", p.rim.c_str()); snprintf(o.m.hub, sizeof(o.m.hub), "%s", p.hub.c_str());
  o.m.bar = p.bar; snprintf(o.run, sizeof(o.run), "%s", p.run.c_str()); o.epoch = p.epoch; o.known = true;
  return o;
}
// "tire · tube · rim · hub, 4.50 bar, run 2026-11-25-183012" for texts and the protocol.
void originText(const settings::WheelOrigin& o, char* out, size_t n) {
  if (!o.known) { snprintf(out, n, "origin unknown (before 2026-11-26)"); return; }
  char bar[16] = "?"; if (!isnan(o.m.bar)) snprintf(bar, sizeof(bar), "%.2f", o.m.bar);
  snprintf(out, n, "%s \xc2\xb7 %s \xc2\xb7 %s \xc2\xb7 %s, %s bar, %s%s", o.m.tire[0] ? o.m.tire : "?", o.m.tube[0] ? o.m.tube : "no tube",
           o.m.rim[0] ? o.m.rim : "?", o.m.hub[0] ? o.m.hub : "?", bar, o.run[0] ? "run " : "spin-down wizard", o.run);
}
// Wheel model for the run: from this run's spin-down, or stored for the same wheel.
bool wheelModelOk() {
  return (g_r.wheelFresh || (g_r.baseTaken && storedWheelUsable())) && !isnan(settings::wheelCircM());
}
// After step 5 (builder 2026-11-29): the wheel-model page was only a confirmation, so it is
// shown only when there is no model (W19, "Back and measure again"). The comparison with the
// previous model of this wheel goes to the console and the raw log instead.
// Against the model before, if that was the same set-up: loss at the wheel at WHEEL_CMP_KMH,
// new and previous model, Nm. false when there is nothing to compare.
bool wheelCompare(float& mNew, float& mOld) {
  const float u = settings::wheelCircM(), w = isnan(u) ? NAN : (WHEEL_CMP_KMH * KMH_TO_MS) / (u / (2.0f * PI));
  mNew = settings::wheelA1() + settings::wheelB1() * w * w;
  mOld = g_r.a1Old + g_r.b1Old * w * w;
  return g_r.prevSame && !isnan(mOld) && mOld != 0.0f;
}

void wheelModelOrPage() {
  if (!wheelModelOk()) { go(S_WHEEL); return; }
  char t[160];
  if (g_r.wheelFresh) {
    float mNew, mOld;
    if (wheelCompare(mNew, mOld))
      snprintf(t, sizeof(t), "wheel_model fresh m_cmp_nm=%.4f previous_nm=%.4f change_pct=%+.1f j=%s", mNew, mOld, (mNew / mOld - 1.0f) * 100.0f, wheel::jWheelMeasured() ? "measured" : "estimated");
    else snprintf(t, sizeof(t), "wheel_model fresh j=%s", wheel::jWheelMeasured() ? "measured" : "estimated");
  } else snprintf(t, sizeof(t), "wheel_model stored j=%s", wheel::jWheelMeasured() ? "measured" : "estimated");
  evlog::add("event %s", t);
  rawNote("event %s", t);
  g_r.wheelUsed = true;
  go(S_READY);
}

// ------------------------------------------------------------- Buttons
// ok = main button, alt = secondary button, redo = Again.
// Buttons that start a drive or read the cell at rest: only when the stand is idle. Buttons
// pressed while the drum turns on purpose (lift the wheel during the spin-down ...) stay free.
// A press while the drum still turns is answered, not acted on, and the step stays.
bool needsStill() {
  switch (g_step) {
    case S_TARE:  return g_sub == 0 || g_sub == 2;                         // zero: reads at rest
    case S_CTRL:  return g_sub == 0;                                       // starts the zero reading
    case S_BASE:  return g_sub == 1;                                       // starts the wizard from rest
    case S_READY: return true;                                             // starts the warm-up from rest
    case S_POST:  return g_sub == 0;                                       // post-run zero at rest
    case S_PRESSURE: return true;                                          // starts the warm-up from rest
    default: return false;                                                 // the rest may be pressed while the drum turns
  }
}
bool stillOrSay() {
  if (!needsStill() || state::phase() == state::IDLE) return true;
  logger::fail("Drum still turning: wait until it stands");
  return false;
}

void onOk() {
  if (g_r.stopped) return;   // only Repeat, Back or Cancel
  if (!stillOrSay()) return;
  switch (g_step) {
    case S_META:
      // Temperature from the AirSpy (sits in the room at the valve); there has been no
      // separate room temperature since 2026-11-25.
      g_r.meta.tempC = tirepressure::tempC();
      if (tirepressure::fresh()) g_r.meta.bar = tirepressure::liveBar();
      // Wheel profile (2026-11-26): chosen in step 1, everything about the wheel was
      // entered beforehand in Setup. Only a complete profile goes on.
      if (profiles::missing(g_r.profile).length()) break;
      // Entries the run cannot do without (moved here from the system check, 2026-11-29).
      if (isnan(g_r.loadN) || g_r.loadN <= 0.0f) { logger::fail("Wheel load missing"); break; }
      if (isnan(g_r.meta.bar)) { logger::fail("Tire pressure missing"); break; }
      if (g_r.series && !isnan(g_r.endBar)) {
        if (!bleeder::positionsKnown()) { logger::fail("Valve servo not set up: leave the end pressure empty"); break; }
        if (const char* e = calc::bleedPlanError(g_r.meta.bar, g_r.endBar, g_r.stepBar, g_r.winBar, BLEED_LIM)) { logger::fail(e); break; }
      }
      g_r.nomBar = g_r.meta.bar;
      { profiles::Profile p;
        profiles::get(g_r.profile, p);
        if (p.hasModel()) { g_r.a1Old = p.a1; g_r.b1Old = p.b1; g_r.woOld = profileOrigin(p); g_r.prevSame = true; }
        else { g_r.a1Old = g_r.b1Old = NAN; g_r.prevSame = false; }
        // Mass and J of THIS wheel into use; without a measured J none (estimated from the mass).
        settings::setWheelMassKg(p.mWheel);
        settings::setWheelJKgm2(isnan(p.jWheel) ? 0.0f : p.jWheel); }
      // Run id from tire type, date and time (builder 2026-11-28); the raw log starts in
      // step 2, so its directory already carries this name.
      // No browser time yet: the stand's own clock (NTP at home, 2026-11-30).
      if (!g_r.meta.epoch && wallclock::now()) { g_r.meta.epoch = wallclock::now(); g_r.meta.epochMs = millis(); }
      if (g_r.meta.epoch) calc::runId(g_r.id, sizeof(g_r.id), g_r.meta.tire, g_r.meta.etrto, g_r.meta.epoch);
      snprintf(g_r.seriesId, sizeof(g_r.seriesId), "%s", g_r.id); g_ser.n = 0;
      // Uncommitted firmware (review 2026-11-30): the source of this run cannot be recovered.
      if (strstr(FW_COMMIT, "-dirty")) warn("W26", "Firmware %s not committed: source of this run not reproducible", FW_COMMIT);
      // The visual check (step 2) was dropped 2026-11-29 (builder): nothing turns yet, the
      // operator knows the stand. Straight to the system check.
      runChecks(); go(S_CHECKS, 1); break;
    case S_CHECKS:
      if (g_sub != 1) break;
      if (!checksBlock()) { go(S_TARE); break; }
      logger::fail(checksHard() ? "Red: fix it first" : "Red: tick Acknowledge to go on");
      break;
    case S_TARE:
      if (g_sub == 0) { state::startTare(); sub(1); }                 // wheel lifted -> zero by hand at rest
      else if (g_sub == 2 && (isnan(g_r.turnDeg) || g_r.turnReady)) { torque::sampleBegin(); sub(3); }   // turned, still -> measure
      else if (g_sub == 4) { go(S_BASE); }   // result -> idle-loss model (end stop dropped 2026-11-28)
      break;
    case S_CTRL:
      // Since 2026-11-28 without the check weight (calibration is a Setup procedure, calib.h):
      //   0 end stop pressed by hand -> 4 read the zero at rest -> 5 result.
      // Sub numbers kept from the check-weight sequence (1-3, 6, 7 are gone).
      if (g_sub == 0) {                                                // end stop reached and released
        if (isnan(g_r.stopPeakPct) || g_r.stopPeakPct < RUN_STOP_MIN_PCT || g_r.stopPeakPct > RUN_STOP_MAX_PCT)
          warn("W16", "End stop at %.0f %% FS, target %.0f to %.0f %%", g_r.stopPeakPct, RUN_STOP_MIN_PCT, RUN_STOP_MAX_PCT);
        g_r.stopZeroN = NAN; torque::sampleBegin(); sub(4);
      }
      else if (g_sub == 5 && !isnan(g_r.stopZeroN) && fabsf(g_r.stopZeroN) <= RUN_ZERO_LIMIT_N) go(S_BASE);
      break;
    case S_BASE:
      if (g_sub == 0) {                             // drive new -> confirm wheel placed
        // "Use stored" and Back before (review 2026-12-06): nothing of the adopted model may stay,
        // or drift() and wheelModelOk() would fall back to it should the new spin-down fail (W19).
        g_r.baseTaken = false; g_r.wheelFresh = false; g_r.a0 = g_r.b0 = NAN;
        dropWarnings([](const char* w) { return isWarn(w, "W02"); });
        sub(1);
      }
      else if (g_sub == 1) {                        // confirmed -> wizard: spin up, lift, both models
        g_r.preN = 0;
        state::startWizard(onPrePoint, seqDone, g_r.plateaus, g_r.plateauN);
        if (state::wizardStep() == state::WS_SPINUP) sub(2); else stepStop(logger::lastNote());
      } else if (g_sub == 4) wheelModelOrPage();    // wheel lowered
      break;
    case S_WHEEL:
      if (wheelModelOk()) { g_r.wheelUsed = true; go(S_READY); }
      break;
    case S_READY:
      startWarmup();
      break;
    case S_POST:
      if (g_sub == 0) { torque::sampleBegin(); sub(1); }              // wheel lifted -> check zero point
      break;
    case S_PRESSURE:
      pressureSet();
      break;
    case S_REPORT: case S_ABORT: go(S_OFF); break;
    default: break;
  }
}
void onAlt() {
  if (g_r.stopped) return;
  if (!stillOrSay()) return;
  switch (g_step) {
    case S_CHECKS:
      // Red acknowledged by the operator (tick in the UI): go on, named in the protocol. The
      // list may have turned green in between: then simply on (review 2026-11-29).
      if (g_sub != 1) break;
      if (checksHard()) { logger::fail("Red: fix it first"); break; }
      if (!checksBlock()) { go(S_TARE); break; }
      {
        char l[120]; size_t p = 0; l[0] = 0;
        for (uint8_t i = 0; i < g_r.checkN && p < sizeof(l) - 24; i++)
          if (g_r.checks[i].res < 0) p += snprintf(l + p, sizeof(l) - p, "%s%s", p ? ", " : "", g_r.checks[i].name);
        warn("W24", "System check acknowledged with red: %s", l);
        go(S_TARE);
      }
      break;
    case S_TARE:
      // Zero point already set since boot (tare at start-up or by hand): adopt it.
      if (g_sub == 0 && !isnan(torque::tareSigma())) { warn("W20", "Zeroing skipped: existing zero point %ld counts", torque::tareOffset()); go(S_BASE); }
      if (g_sub == 4) { warn("W13", "Zero point depends on angle: %.3f N on F_roll, continued anyway", g_r.tareCheckN); go(S_BASE); }
      break;
    case S_CTRL:
      if (g_sub == 0) { g_r.stopSkipped = true; g_r.stopPeakPct = NAN; warn("W17", "End-stop check skipped"); go(S_BASE); }
      else if (g_sub == 5) { warn("W21", "Zero after end stop off by %.3f N on F_roll, continued anyway", g_r.stopZeroN); go(S_BASE); }
      break;
    case S_BASE:
      if (g_sub == 0 && storedBaselineUsable() && storedWheelUsable()) {
        g_r.a0 = settings::baselineA0(); g_r.b0 = settings::baselineB0(); g_r.baseTaken = true;
        g_r.preN = 0; g_r.wheelFresh = false;   // a pre-run driven before Back is not this model's
        { profiles::Profile p; profiles::get(g_r.profile, p);   // the wheel model of this profile into use
          settings::setWheelModel(p.a1, p.b1); settings::setWheelCircM(p.uWheel);
          const settings::WheelOrigin o = profileOrigin(p); settings::setWheelOrigin(o.m, o.run, o.epoch); }
        if (settings::baselineAgeMs() == UINT32_MAX) warn("W02", "Idle-loss model of unknown age adopted");
        wheelModelOrPage();
      }
      break;
    case S_WARMUP:
      warn("W11", "Warm-up cut short after %lu min", static_cast<unsigned long>(inSubMs() / 60000));
      g_r.warmCut = true;
      sub(1);   // -> plateaus
      break;
    case S_BLEED: bleedGiveUp("stopped by the operator"); break;
    case S_POST: if (g_sub == 0) { warn("W05", "Post-run skipped: idle-loss drift and zero point unchecked"); finishRun(); } break;
    case S_PRESSURE: if (g_sub == 0) { evlog::add("event series_end n=%u", static_cast<unsigned>(g_ser.n + 1)); go(S_POST); } break;   // end the series: post-run for all
    default: break;
  }
}
// Back: one preparation step back, as long as nothing is driving. In the measurement
// drive there is no Back, only Abort.
bool canBack() {
  if (speedctl::running()) return false;
  // Stopped: Back only while nothing measured would be thrown away (not from the reference
  // after, the stop or the post-run: Repeat or Cancel there, review 2026-11-29).
  if (g_r.stopped) return state::phase() == state::IDLE && g_step >= S_CHECKS && g_step <= S_PLATEAUS;
  switch (g_step) {
    case S_CHECKS: case S_WHEEL: case S_READY: return true;
    case S_TARE: return g_sub != 1 && g_sub != 3;
    case S_CTRL: return g_sub != 4;
    case S_BASE: return g_sub == 0 || g_sub == 1 || g_sub == 4;
    default: return false;
  }
}
void onBack() {
  if (!canBack()) return;
  torque::sampleStop();
  if (g_r.stopped) {   // back to the page before the step: preparation as usual, the drive to "wheel placed"
    g_r.stopped = false; g_r.stopWhy[0] = '\0';
    rawNote("event step_back step=%u", static_cast<unsigned>(g_step));
    if (g_step >= S_WARMUP) { go(S_READY); return; }
  }
  switch (g_step) {
    case S_CHECKS: go(S_META); break;
    case S_TARE:   runChecks(); go(S_CHECKS, 1); break;
    case S_CTRL:   if (g_sub == 0) go(S_TARE); else { g_r.stopPeakPct = NAN; sub(0); } break;
    case S_BASE:   if (g_sub == 1) sub(0); else go(S_TARE); break;
    case S_WHEEL:  go(S_BASE); break;
    case S_READY:  go(S_BASE); break;   // the wheel-model page is shown only when the model is missing
    default: break;
  }
}
// Repeat after STOP or FAULT: the whole step from its start (builder 2026-11-29; in the
// measurement drive all plateaus again), only with the drum still and the fault cleared.
void repeatStep() {
  if (state::phase() != state::IDLE || speedctl::running() || revsrc::revPerSec() > STANDSTILL_RPS) {
    logger::fail(state::phase() == state::FAULT ? "Fault still active: wait until the drum stands" : "Drum still turning: wait until it stands");
    return;
  }
  // The FAULT clears by itself at standstill; the cause need not be gone (review 2026-11-29).
  // Before driving again: what the system check would refuse.
  if (speedctl::estopInput() || speedctl::motorOpen()) { logger::fail("Emergency stop or motor disconnected"); return; }
  if (!vesc::connected() || vesc::values().fault) { logger::fail("Controller not ready"); return; }
  if (!torque::isResponding() || torque::isSaturated()) { logger::fail("Load cell not ready"); return; }
  g_r.stopped = false; g_r.stopWhy[0] = '\0';
  rawNote("event step_repeat step=%u", static_cast<unsigned>(g_step));
  evlog::add("event step_repeat step=%u", static_cast<unsigned>(g_step));
  switch (g_step) {
    case S_TARE:     go(S_TARE, 0); break;
    case S_BASE:     g_r.preN = 0; go(S_BASE, 1); break;    // "wheel resting?" -> spin up again
    case S_WARMUP:   startWarmup(); break;
    case S_PLATEAUS: startPlateaus(); break;
    case S_ANCHOR:   startAnchor(); break;
    case S_STOP:     go(S_STOP); break;
    case S_POST:     go(S_POST, 0); break;
    case S_PRESSURE: go(S_PRESSURE, 0); break;
    case S_BLEED:    startBleed(); break;
    default:         go(g_step, g_sub); break;
  }
}
void onRedo() {
  if (g_r.stopped) { repeatStep(); return; }
  if (!stillOrSay()) return;
  if (g_step == S_CTRL && g_sub == 0) { g_r.stopPeakPct = NAN; sub(0); }
  if (g_step == S_CTRL && g_sub == 5) go(S_TARE);                        // zero shifted: zero again
  if (g_step == S_TARE && g_sub == 4) { g_r.tareCheckN = NAN; sub(0); }
}

}  // namespace

// ------------------------------------------------------------- public
void begin(LiveFn live) {
  g_live = live;
  g_mx = xSemaphoreCreateMutex();
  // storage::begin() mounts LittleFS (storage.h), no longer here: since 2026-11-25 an
  // unreadable flash is no longer formatted silently.
}

void service() {
  static uint32_t spinSeq = 0;   // followed outside a run too: a manual spin-up is not the run's
  const bool spinNew = live::spin().seq != spinSeq;
  spinSeq = live::spin().seq;
  if (g_step == S_OFF || g_step == S_ABORT || g_step == S_REPORT) return;
  // A fault of the state machine aborts, whatever the step.
  // While stopped nothing runs: the step waits for Repeat, Back or Cancel.
  if (g_r.stopped) return;
  if (spinNew) {   // end-stop test: into the record of this pressure
    const live::Spin& q = live::spin();
    if (!isnan(q.ratio) && !(g_r.stRatio <= q.ratio)) g_r.stRatio = q.ratio;
    if (!isnan(q.peakPct) && !(g_r.stPeakPct >= q.peakPct)) g_r.stPeakPct = q.peakPct;
  }
  // A fault of the state machine ends the current step (since 2026-11-29 not the whole run).
  // Not in step 1 and the system check: nothing of the run drives there, the error line shows
  // the fault and the check turns red (review 2026-11-29).
  if (state::phase() == state::FAULT && g_step >= S_TARE) { stepStop(state::faultReason()); return; }
  // Load arm on its stop while the wheel is driven (2026-11-29): warn on every change to bad,
  // log the windows in the raw stream. Not stopped: the builder freed the arm during a warm-up.
  if (g_step == S_WARMUP || g_step == S_PLATEAUS || g_step == S_ANCHOR) {
    static uint32_t armSeq = 0;
    const live::Arm a = live::arm();
    if (a.seq != armSeq) {
      armSeq = a.seq;
      rawNote("event arm ratio=%.3f sd_nm=%.3f bad=%d", a.ratio, a.sdNm, a.bad ? 1 : 0);
      if (a.bad && !g_r.armBad) { warn("W25", "Cell/motor %.2f (limit %.2f): load arm on its stop?", a.ratio, ARM_RATIO_MIN); }
      g_r.armBad = a.bad;
    }
  }
  static uint32_t chkMs = 0;   // system check page: live, once a second (2026-11-29)
  if (g_step == S_CHECKS && g_sub == 1 && millis() - chkMs >= RUN_CHECK_REFRESH_MS) { chkMs = millis(); runChecks(); }

  switch (g_step) {
    case S_TARE:
      if (g_sub == 1 && state::phase() == state::IDLE && !torque::tareBusy() && inSubMs() > RUN_TARE_SETTLE_MS) {
        // Ended by TARE_TIMEOUT_MS with fewer values (HX711 dropout): no zero of this run
        // (review 2026-12-06: the old offset was kept and the protocol called it step 4's).
        const uint16_t got = torque::tareCount();
        rawNote("tare values=%u of %u", static_cast<unsigned>(got), static_cast<unsigned>(TARE_SAMPLES));
        if (got < TARE_SAMPLES) {
          char why[64]; snprintf(why, sizeof(why), "Zeroing: %u of %u values from the load cell", static_cast<unsigned>(got), static_cast<unsigned>(TARE_SAMPLES));
          stepStop(why);
          return;
        }
        g_r.tareSigma = torque::tareSigma();
        g_r.tareRaw = torque::tareOffset(); g_r.tareTaken = true;
        { // peak-to-peak of the tare values: the last TARE_SAMPLES of the trace are exactly them
          static long tv[TARE_SAMPLES];
          const uint16_t n = torque::trace(tv, TARE_SAMPLES);
          long lo = n ? tv[0] : 0, hi = lo;
          for (uint16_t i = 1; i < n; i++) { if (tv[i] < lo) lo = tv[i]; if (tv[i] > hi) hi = tv[i]; }
          g_r.tarePp = hi - lo; }
        rawNote("tare raw_counts=%ld sigma_counts=%.1f pp_counts=%ld", g_r.tareRaw, g_r.tareSigma, g_r.tarePp);
        // The quarter-turn angle check (sub 2-4, W13) was dropped 2026-11-28 (builder): the
        // cogging offset it measured cancels in Crr, because the idle-loss curve and the
        // measurement share this zero; drift is caught by the zero check after the run (W14).
        go(S_BASE);
      }
      if (g_sub == 2) {
        // The controller's tachometer counts the Hall steps also when turned by hand.
        // Quarter turn reached and still for RUN_TURN_STANDSTILL_MS: the button appears.
        // The operator starts the reading -- no automatic start (2026-11-26: it started
        // while the drum was still creeping).
        if (vesc::connected()) {
          const int32_t d = vesc::values().tacho - g_r.turnTacho0;
          g_r.turnDeg = fabsf(static_cast<float>(d)) * 360.0f / VESC_TACHO_PER_REV;
          const bool still = revsrc::revPerSec() < STANDSTILL_RPS && fabsf(static_cast<float>(vesc::values().erpm)) < STANDSTILL_RPM * MOTOR_POLE_PAIRS;
          if (g_r.turnDeg >= RUN_TURN_DEG - RUN_TURN_TOL_DEG && still) {
            if (g_r.turnStandstillMs == 0) g_r.turnStandstillMs = millis();
            else if (millis() - g_r.turnStandstillMs >= RUN_TURN_STANDSTILL_MS) g_r.turnReady = true;
          } else { g_r.turnStandstillMs = 0; g_r.turnReady = false; }
        } else { g_r.turnDeg = NAN; g_r.turnReady = false; }
      }
      if (g_sub == 3 && inSubMs() >= RUN_ZERO_AVG_MS) {
        torque::sampleStop();
        g_r.tareCheckN = zeroDeviationN();
        g_r.tareCheckOk = !isnan(g_r.tareCheckN) && fabsf(g_r.tareCheckN) <= RUN_ZERO_LIMIT_N;
        sub(4);
      }
      break;
    case S_CTRL:
      if (g_sub == 0) {   // end stop: track the peak of the cell force in % FS
        const float fN = torque::newtons();
        if (!isnan(fN)) { const float pct = fabsf(fN) / LOADCELL_CAPACITY_N * 100.0f; if (isnan(g_r.stopPeakPct) || pct > g_r.stopPeakPct) g_r.stopPeakPct = pct; }
      }
      if (g_sub == 4 && inSubMs() >= RUN_ZERO_AVG_MS) {               // zero after the end-stop press
        torque::sampleStop();
        g_r.stopZeroN = zeroDeviationN();
        rawNote("zero_after_stop f_roll_n=%.4f", g_r.stopZeroN);
        sub(5);
      }
      break;
    case S_BASE:
      // STOP or a refused sequence start during the wizard spin-up or the lift wait: no
      // sequence callback exists yet, so seqDone never comes (review 2026-11-29).
      { static bool lift = false;   // the lift moment: once per entry (notify.h)
        const bool now = g_sub == 2 && state::wizardStep() == state::WS_LIFT;
        if (now && !lift) notify::send(notify::URGENT, "arrow_up", "Lift wheel NOW", "Drum at %.0f km/h.", WIZ_KMH);
        lift = now; }
      if (g_sub == 2 && state::wizardStep() == state::WS_ABORTED) { stepStop(logger::lastNoteBad() ? logger::lastNote() : "STOP pressed"); return; }
      // Drum stands still AND the wheel spin-down has ended (otherwise lowering would cut the fit short).
      if (g_sub == 3 && state::phase() == state::IDLE && !wheel::spindownActive()) {
        state::wizardAck();
        // Fresh = set during THIS run (an old stored model is not fresh, finding 2026-11-26).
        g_r.wheelFresh = settings::haveWheelModel() && settings::wheelModelAgeMs() <= millis() - g_r.startMs;
        if (g_r.wheelFresh) {
          settings::setWheelOrigin(metaAsRunMeta(), g_r.id);
          profiles::setModel(g_r.profile, settings::wheelA1(), settings::wheelB1(), settings::wheelCircM(), g_r.meta.bar, g_r.id, settings::wheelOrigin().epoch);
        }
        if (!g_r.wheelFresh) warn("W19", "Wheel model not determinable from the spin-down (too few revolutions)");
        sub(4);   // -> lower the wheel
        notify::send(notify::HIGH_PRIO, "arrow_down", "Lower wheel", "Idle-loss model done. Drum and wheel still.");
      }
      break;
    case S_WARMUP:
      if (g_sub == 0) {
        // one live point per minute; continue after WARMUP_MS
        const uint8_t minute = inSubMs() / 60000;
        // Track the live value: the minute point takes the last valid one of the minute,
        // not whatever the moment happens to give (at 30 km/h it was mostly not steady).
        // Since 2026-11-26 the minute value is the MEAN of all valid live values of that
        // minute: a single snapshot scattered by +-0.012 Nm, and five of them rarely lay
        // within WARMUP_STABLE_NM even with the tire settled.
        { LiveVals lv;
          if (g_live && g_live(lv)) {
            g_r.liveLast = lv; g_r.liveLastMs = millis();
            if (isfinite(lv.mNm) && isfinite(lv.pW)) { g_r.wSumM += lv.mNm; g_r.wSumP += lv.pW; g_r.wSumC += isfinite(lv.crr) ? lv.crr : 0.0; g_r.wCnt++; }
          } }
        if (minute >= 1 && g_r.warmN < WARM_N && (g_r.warmN == 0 || g_r.warm[g_r.warmN - 1].min < minute)) {
          Warm w;
          w.min = minute; w.bar = tirepressure::bar(); w.tTire = tirepressure::tempC();
          if (g_r.wCnt) { w.m = g_r.wSumM / g_r.wCnt; w.p = g_r.wSumP / g_r.wCnt; w.crr = g_r.wSumC / g_r.wCnt; }
          else if (g_r.liveLastMs && millis() - g_r.liveLastMs < RUN_WARM_LIVE_MAX_MS) { w.m = g_r.liveLast.mNm; w.p = g_r.liveLast.pW; w.crr = g_r.liveLast.crr; }
          else { w.m = w.p = w.crr = NAN; }
          g_r.wSumM = g_r.wSumP = g_r.wSumC = 0; g_r.wCnt = 0;
          g_r.warm[g_r.warmN] = w; publish(g_r.warmN);
          // One console line per minute: shows what the settle test sees.
          { float lo = INFINITY, hi = -INFINITY;
            for (uint8_t k = g_r.warmN > WARMUP_STABLE_MIN ? g_r.warmN - WARMUP_STABLE_MIN : 0; k < g_r.warmN; k++) { lo = fminf(lo, g_r.warm[k].m); hi = fmaxf(hi, g_r.warm[k].m); }
            Serial.printf("# Warm-up min %u: M %.4f Nm, P %.1f W, Crr %.5f, tire %.1f degC, span of last %u: %.4f Nm (limit %.3f)\n",
                          static_cast<unsigned>(minute), w.m, w.p, w.crr, w.tTire, static_cast<unsigned>(g_r.warmN < WARMUP_STABLE_MIN ? g_r.warmN : WARMUP_STABLE_MIN), hi - lo, WARMUP_STABLE_NM); }
          // Settled? Last WARMUP_STABLE_MIN minute values (calc/warmup.h).
          if (inSubMs() >= warmMinMs() && g_r.warmN >= WARMUP_STABLE_MIN) {
            float p[WARMUP_STABLE_MIN], t[WARMUP_STABLE_MIN];
            for (uint8_t k = 0; k < WARMUP_STABLE_MIN; k++) {
              const Warm& x = g_r.warm[g_r.warmN - WARMUP_STABLE_MIN + k]; p[k] = x.m; t[k] = x.tTire;
            }
            if (calc::warmupSettled(p, t, WARMUP_STABLE_MIN, WARMUP_STABLE_NM, WARMUP_TTIRE_K_PER_MIN)) {
              g_r.warmSettledMin = minute;
              logger::note("Warm-up settled");
              sub(1);
            }
          }
        }
        if (g_sub == 0 && inSubMs() >= WARMUP_MS) sub(1);
        if (state::phase() != state::HOLD) { stepStop("STOP pressed"); return; }
      }
      if (g_sub == 1) {
        g_r.barWarm = tirepressure::bar(); g_r.tTireWarm = tirepressure::tempC();
        // Warm-up as a machine-time sample only when it ran by itself (not cut short).
        if (!g_r.warmCut) calc::timeAdd(state::runTimes(), calc::TK_WARMUP, (millis() - g_r.warmStartMs) / 1000.0f);
        startPlateaus();
      }
      break;
    case S_STOP:
      if (state::phase() == state::IDLE && g_r.series && !bleedAuto()) { go(S_PRESSURE);
        notify::send(notify::HIGH_PRIO, "arrow_down", "Next pressure", "Pressure %u done. Set the next pressure or end the series.", static_cast<unsigned>(g_r.seriesK + 1)); }
      else if (state::phase() == state::IDLE) { go(S_POST);   // also an automatic series at its end pressure
        notify::send(notify::HIGH_PRIO, "arrow_up", "Lift wheel", "Plateaus done. Lift for the post-run."); }
      break;
    case S_BLEED: serviceBleed(); break;
    case S_POST:
      if (g_sub == 1 && inSubMs() >= RUN_ZERO_AVG_MS) {
        torque::sampleStop();
        g_r.zeroEndN = zeroDeviationN();
        if (!isnan(g_r.zeroEndN) && fabsf(g_r.zeroEndN) > RUN_ZERO_LIMIT_N)
          warn("W14", "Zero point shifted by %.3f N on F_roll after the run: drift of cell, cable or preload", g_r.zeroEndN);
        g_r.postN = 0;
        if (startBaselineSeq(onPostPoint)) sub(2); else stepStop(logger::lastNote());
      }
      if (g_sub == 3 && state::phase() == state::IDLE) finishRun();
      break;
    default: break;
  }
}

bool command(const char* t) {
  if (!t) return false;
  switch (t[0]) {
    case '\0':
      if (g_step != S_OFF) { logger::fail("Run already active"); return false; }
      // No standstill needed to START (builder, 2026-11-27: the drum was still coasting, the
      // run refused, and there was no way out but a page refresh). The first steps are only
      // input; the steps that need the drum still check it themselves (needsStill()).
      startRun(); return true;
    case 'k': onOk(); return true;
    case 's': onAlt(); return true;
    case 'n': onRedo(); return true;
    case 'b': onBack(); return true;
    case 'x':
      if (g_step == S_OFF) return true;
      if (g_step == S_REPORT || g_step == S_ABORT) { go(S_OFF); return true; }
      abortRun("aborted by operator"); return true;
    case 'm':
      if (t[1] && t[2] == '=') { setMeta(t[1], t + 3); return true; }
      return false;
    default: return false;
  }
}

bool active() { return g_step != S_OFF; }
bool busy()   { return g_step != S_OFF && g_step != S_REPORT && g_step != S_ABORT; }
const char* id() { return g_step != S_OFF ? g_r.id : ""; }
void refsJson(char* buf, size_t n) {
  const storage::Media m = storage::protocolMedia();
  if (g_step == S_OFF) { snprintf(buf, n, "{\"r\":[]}"); return; }
  if (m == storage::SD_CARD) storage::lockSd();
  fs::FS* f = storage::fs(m);
  if (f) refruns::json(*f, buf, n, g_r.meta.tire, g_r.meta.etrto, g_r.meta.bar, g_r.id); else snprintf(buf, n, "{\"r\":[]}");
  if (m == storage::SD_CARD) storage::unlockSd();
}
uint8_t step() { return static_cast<uint8_t>(g_step); }

// ------------------------------------------------------------- JSON
namespace {
size_t jnum(char* b, size_t n, float v, uint8_t d) { return !isfinite(v) ? snprintf(b, n, "null") : snprintf(b, n, "%.*f", d, v); }
size_t jstr(char* b, size_t n, const char* s) { return calc::jsonStr(b, n, s); }   // " and \ escaped
#define J(...) do { if (p < len) p += snprintf(buf + p, len - p, __VA_ARGS__); } while (0)
#define JN(v, d) do { if (p < len) p += jnum(buf + p, len - p, (v), (d)); } while (0)
#define JS(s) do { if (p < len) p += jstr(buf + p, len - p, (s)); } while (0)
// Remaining machine time of the run, seconds (calc/runtime.h); NAN outside a run. Waiting for
// buttons is not counted. Stages: zero, idle-loss + wheel model, warm-up, plateaus, reference
// after, stop, post-run; the current stage counts with what is left of it, the later ones whole.
float etaS() {
  if (g_step == S_OFF || g_step == S_REPORT || g_step == S_ABORT) return NAN;
  const calc::TimeModel m = calc::timeModel(settings::timing(), settings::timingStart(), RT_SAME_KMH);
  auto since = [](uint32_t ms) { return (millis() - ms) / 1000.0f; };
  auto left = [](float est, float el) { return est > el ? est - el : 0.0f; };
  const uint8_t ppB = RUN_BASELINE_POINTS, ppM = refOnly(g_r) ? RUN_REF_ONLY_POINTS : RUN_POINTS_PER_PLATEAU;
  const float last = g_r.plateauN ? g_r.plateaus[g_r.plateauN - 1] : 0.0f;
  const float lastSeq = g_r.seqN ? g_r.seq[g_r.seqN - 1] : g_r.anchorKmh;
  const float vNow = speedctl::kmh();
  const bool inSeq = state::seqLength() > 0 && (state::phase() == state::SPINUP || state::phase() == state::SETTLE || state::phase() == state::POINT);
  const float elPl = since(state::plateauChangeMs());
  enum { ST_TARE, ST_BASE, ST_WARM, ST_MEAS, ST_ANCHOR, ST_BLEED, ST_STOP, ST_POST, ST_N };
  float full[ST_N];
  full[ST_TARE]   = RUN_TARE_SETTLE_MS / 1000.0f + static_cast<float>(TARE_SAMPLES) / HX711_RATE_SPS;
  full[ST_BASE]   = g_r.baseTaken ? 0.0f : m.s[calc::TK_WIZUP] + calc::seqRemainS(m, WIZ_KMH, g_r.plateaus, g_r.plateauN, ppB, false, 0, NAN) + calc::stopS(m, last);
  full[ST_WARM]   = m.s[calc::TK_WARMUP];
  full[ST_MEAS]   = calc::seqRemainS(m, g_r.anchorKmh, g_r.seq, g_r.seqN, ppM, true, 0, NAN);
  full[ST_ANCHOR] = refOnly(g_r) ? 0.0f : calc::transS(m, lastSeq, g_r.anchorKmh, true) + ppM * calc::pointS(m, g_r.anchorKmh);
  // Pressures still to come in an automatic series: change, settle, measure.
  full[ST_BLEED]  = !bleedPending() ? 0.0f : (calc::bleedStages(g_r.nomBar, g_r.endBar, g_r.stepBar, g_r.winBar) - 1)
                    * (BLEED_EST_S + WARMUP_SERIES_MIN_MS / 1000.0f + full[ST_MEAS] + full[ST_ANCHOR]);
  full[ST_STOP]   = calc::stopS(m, g_r.anchorKmh);
  full[ST_POST]   = RUN_ZERO_AVG_MS / 1000.0f + calc::seqRemainS(m, 0.0f, g_r.plateaus, g_r.plateauN, ppB, false, 0, NAN) + calc::stopS(m, last);
  int st; float cur;
  switch (g_step) {
    case S_META: case S_VISUAL: case S_CHECKS: st = ST_TARE; cur = full[ST_TARE]; break;
    case S_TARE: st = ST_TARE; cur = g_sub == 0 ? full[ST_TARE] : (g_sub == 1 ? left(full[ST_TARE], since(g_subMs)) : 0.0f); break;
    case S_CTRL: st = ST_TARE; cur = 0.0f; break;
    case S_BASE: st = ST_BASE;
      if (g_r.stopped || g_sub <= 1) cur = full[ST_BASE];
      else if (g_sub == 2 && state::phase() == state::WIZ_SPINUP)
        cur = left(m.s[calc::TK_WIZUP], since(g_subMs)) + calc::seqRemainS(m, WIZ_KMH, g_r.plateaus, g_r.plateauN, ppB, false, 0, NAN) + calc::stopS(m, last);
      else if (g_sub == 2 && inSeq)
        cur = calc::seqRemainS(m, WIZ_KMH, g_r.plateaus, g_r.plateauN, ppB, false, state::plateauIndex(), elPl) + calc::stopS(m, last);
      else if (g_sub == 2) cur = calc::seqRemainS(m, WIZ_KMH, g_r.plateaus, g_r.plateauN, ppB, false, 0, NAN) + calc::stopS(m, last);
      else if (g_sub == 3) cur = calc::stopS(m, vNow);
      else cur = 0.0f;
      break;
    case S_WHEEL: case S_READY: st = ST_WARM; cur = full[ST_WARM]; break;
    case S_WARMUP: st = ST_WARM; cur = g_r.stopped ? full[ST_WARM] : left(full[ST_WARM], since(g_r.warmStartMs)); break;
    case S_PLATEAUS: st = ST_MEAS;
      cur = (g_r.stopped || !inSeq) ? full[ST_MEAS] : calc::seqRemainS(m, g_r.anchorKmh, g_r.seq, g_r.seqN, ppM, true, state::plateauIndex(), elPl); break;
    case S_ANCHOR: st = ST_ANCHOR; cur = (g_r.stopped || !inSeq) ? full[ST_ANCHOR] : left(full[ST_ANCHOR], elPl); break;
    case S_BLEED: st = ST_BLEED; cur = full[ST_BLEED]; break;
    case S_STOP: st = ST_STOP; cur = calc::stopS(m, vNow); break;
    case S_POST: st = ST_POST;
      if (g_r.stopped || g_sub == 0) cur = full[ST_POST];
      else if (g_sub == 1) cur = left(RUN_ZERO_AVG_MS / 1000.0f, since(g_subMs)) + calc::seqRemainS(m, 0.0f, g_r.plateaus, g_r.plateauN, ppB, false, 0, NAN) + calc::stopS(m, last);
      else if (g_sub == 2) cur = calc::seqRemainS(m, 0.0f, g_r.plateaus, g_r.plateauN, ppB, false, inSeq ? state::plateauIndex() : 0, inSeq ? elPl : NAN) + calc::stopS(m, last);
      else cur = calc::stopS(m, vNow);
      break;
    default: return NAN;
  }
  float sum = cur;
  for (int i = st + 1; i < ST_N; i++) sum += full[i];
  return sum;
}

// [v, k, M, sd, (Crr raw, Crr corr,) ok, M_inert, net dv/dt]
void jpoint(char* buf, size_t len, size_t& p, const Point& x, bool withCrr) {
  J("["); JN(x.v, 1); J(",%u,", x.k + 1); JN(x.m, 4); J(","); JN(x.sd, 4); J(",");
  if (withCrr) { JN(crrRaw(g_r, x.m), 5); J(","); JN(crrKor(g_r, x.v, x.m), 5); J(","); }
  J("%s,", x.ok ? "true" : "false"); JN(x.mInert, 4); J(","); JN(x.dvdtNet, 3);
  // Since 2026-11-30 (builder): power at the tire, pressure, valve, controller and motor
  // temperature per point, shown compactly in the run window. Indices 9..13.
  if (withCrr) { J(","); JN(crrKor(g_r, x.v, x.m) * g_r.loadN * x.v / 3.6f, 1); J(","); JN(x.bar, 2); J(","); JN(x.tTire, 1); J(","); JN(x.tfet, 0); J(","); JN(x.tmot, 0); }
  J("]");
}
// Progress where something is measured: fraction 0..1 (NAN = none) and one line of text with it.
constexpr size_t PROG_TXT = 120;
float progress(char* ptxt, size_t n) {
  float prog = NAN;
  ptxt[0] = '\0';
  const bool seqStep = (g_step == S_BASE && g_sub == 2) || g_step == S_PLATEAUS || g_step == S_ANCHOR || (g_step == S_POST && g_sub == 2);
  if (g_step == S_TARE && g_sub == 1) {
    // The tare ends after TARE_SAMPLES values OR after TARE_TIMEOUT_MS; the bar follows
    // whichever comes first, otherwise it jumps from 25 % to done with a slow cell.
    const float byCount = static_cast<float>(torque::tareCount()) / TARE_SAMPLES, byTime = static_cast<float>(inSubMs()) / TARE_TIMEOUT_MS;
    prog = byCount > byTime ? byCount : byTime;
    snprintf(ptxt, n, "Zeroing: %u of %u values", torque::tareCount(), static_cast<unsigned>(TARE_SAMPLES)); }
  else if (g_step == S_TARE && g_sub == 2 && !isnan(g_r.turnDeg)) { prog = g_r.turnDeg / RUN_TURN_DEG;
    snprintf(ptxt, n, g_r.turnReady ? "%.0f degrees, still" : g_r.turnDeg >= RUN_TURN_DEG - RUN_TURN_TOL_DEG ? "%.0f degrees, still moving" : "%.0f of %.0f degrees turned", g_r.turnDeg, RUN_TURN_DEG); }
  else if ((g_step == S_TARE && g_sub == 3) || (g_step == S_POST && g_sub == 1) || (g_step == S_CTRL && g_sub == 4)) { prog = static_cast<float>(inSubMs()) / RUN_ZERO_AVG_MS; snprintf(ptxt, n, "Reading zero point, %lu s", static_cast<unsigned long>(RUN_ZERO_AVG_MS / 1000)); }
  else if (g_step == S_BASE && g_sub == 2 && state::wizardStep() < state::WS_COAST) { snprintf(ptxt, n, state::wizardStep() == state::WS_SPINUP ? "Drum running up to %.0f km/h with wheel" : "Lift wheel now (%.0f km/h)", WIZ_KMH); }
  else if (g_step == S_BLEED) {
    if (g_sub == 0) snprintf(ptxt, n, "Slowing down to %.0f km/h", BLEED_KMH);
    else if (g_sub == 1) { prog = static_cast<float>(inSubMs()) / BLEED_WAIT_MIN_MS;
      snprintf(ptxt, n, "Waiting for the AirSpy, %lu s of at least %lu s", static_cast<unsigned long>(inSubMs() / 1000), static_cast<unsigned long>(BLEED_WAIT_MIN_MS / 1000)); }
    else { prog = g_sub == 3 ? static_cast<float>(wheel::revCount() - g_blRev) / g_bl.turns : 0.0f;
      snprintf(ptxt, n, "Letting air out: %u wheel turn%s", g_bl.turns, g_bl.turns == 1 ? "" : "s"); }
  }
  else if (seqStep) {
    const uint8_t sn = state::seqLength(), pi = state::plateauIndex(), pp = state::pointsPerPlateau(), k = state::pointIndex();
    const state::Phase ph = state::phase();
    float within = 0.0f; const char* what = "";
    if (ph == state::SPINUP) { what = "spin-up"; within = 0.0f; }
    else if (ph == state::SETTLE) { what = "settling"; within = 0.5f * (static_cast<float>(state::settleElapsedMs()) / SETTLE_MS); if (within > 0.5f) within = 0.5f; }
    else if (ph == state::POINT) { what = "measuring"; within = 0.5f + 0.5f * ((k + static_cast<float>(state::revsInPoint()) / AVG_REVS_PER_POINT) / (pp ? pp : 1)); }
    if (sn) prog = (pi + within) / sn;
    const bool isRef = (g_step == S_PLATEAUS && pi < g_r.seqN && g_r.seqPl[pi] < 0) || g_step == S_ANCHOR;
    if (ph == state::POINT) snprintf(ptxt, n, "%s %s %.1f km/h: point %u of %u, revolution %u of %u", isRef ? "Reference" : (g_step == S_PLATEAUS ? "Plateau" : "Idle"), what, speedctl::targetKmh(), k + 1, pp, state::revsInPoint() + 1, static_cast<unsigned>(AVG_REVS_PER_POINT));
    else if (ph == state::SETTLE) snprintf(ptxt, n, "%s %.1f km/h: settling, %lu s of at least %lu s", isRef ? "Reference" : (g_step == S_PLATEAUS ? "Plateau" : "Idle"), speedctl::targetKmh(), static_cast<unsigned long>(state::settleElapsedMs() / 1000), static_cast<unsigned long>(SETTLE_MS / 1000));
    else { const bool down = speedctl::slowingDown() || speedctl::kmh() > speedctl::targetKmh() + SPEED_TOLERANCE_KMH;   // coming from above: braking
      snprintf(ptxt, n, "%s: %s to %.1f km/h (%u of %u)", g_step == S_PLATEAUS ? "Plateaus" : (g_step == S_ANCHOR ? "Reference" : "Idle"), down ? "slowing down" : "spin-up", speedctl::targetKmh(), pi + 1, sn); }
  }
  return isnan(prog) ? NAN : (prog < 0 ? 0 : (prog > 1 ? 1 : prog));
}
}  // namespace

// For the viewers (/api/status): where the run is, no buttons, no points.
void statusJson(char* buf, size_t len) {
  Lock l;
  size_t p = 0;
  char ptxt[PROG_TXT];
  const float prog = progress(ptxt, sizeof(ptxt)), e = etaS();
  J("{\"step\":%u,\"id\":", static_cast<unsigned>(g_step)); JS(id());
  J(",\"tire\":"); JS(g_step != S_OFF ? g_r.meta.tire : "");
  J(",\"stopped\":"); JS(g_r.stopped ? g_r.stopWhy : "");
  J(",\"eta\":"); JN(e, 0); J(",\"prog\":"); JN(prog, 3); J(",\"progTxt\":"); JS(ptxt);
  J(",\"subMs\":%lu,\"warmMs\":%lu}", static_cast<unsigned long>(inSubMs()), static_cast<unsigned long>(WARMUP_MS));
  if (p >= len) snprintf(buf, len, "null");
}

void json(char* buf, size_t len) {
  Lock l;
  size_t p = 0;
  // Buttons per step: ok = main button, alt = secondary button, redo = Again; "" = hidden.
  const char *ok = "", *alt = "", *redo = "", *title = "", *txt = "";
  const char* act = "";   // what to do now, shown large right above the buttons
  // Wheel position the operator has to set or confirm now: "up" lift, "down" lower or resting,
  // "" nothing to do with the wheel. The UI shows it as a large arrow (builder 2026-11-28: the
  // hint to lift or lower was not clear enough).
  const char* wheelCue = "";
  switch (g_step) {
    case S_META:   title = "Create run"; ok = "Next";   // refused in onOk without a complete profile
      if (g_r.profile >= 0 && profiles::missing(g_r.profile).length()) { static char tm[120]; snprintf(tm, sizeof(tm), "Profile incomplete: %s. Setup \xe2\x86\x92 Wheels.", profiles::missing(g_r.profile).c_str()); txt = tm; }
      break;
    case S_VISUAL: title = "Visual inspection"; txt = "Drum and weighing part free; Wheel secured; E-stop within reach"; ok = "Checked"; break;   // "; " = one bullet each in the UI
    case S_CHECKS: title = "System check";
      // Next always shown (builder 2026-11-29); with red it needs the Acknowledge tick in the UI,
      // which sends alt (W24 in the protocol).
      ok = "Next";
      txt = checksHard() ? "Fix what is marked red." : checksBlock() ? "Fix what is marked red, or acknowledge." : "";
      break;
    case S_TARE:   title = "Zeroing";
      if (g_sub == 0) { txt = "LIFT the wheel with the eccentric. Nudge the drum by hand and let it swing out: the rotor must fall freely into its detent position, otherwise the cogging torque ends up in the zero point."; wheelCue = "up"; ok = "Wheel free, drum still";
                        if (!isnan(torque::tareSigma())) alt = "Use stored"; }
      else if (g_sub == 1) { static char ttxt[40]; snprintf(ttxt, sizeof(ttxt), "Hands off. %u values.", static_cast<unsigned>(TARE_SAMPLES)); txt = ttxt; }
      else if (g_sub == 2) { txt = isnan(g_r.turnDeg) ? "Turn the drum a quarter turn further by hand, let it swing out."
                                 : g_r.turnReady ? "Quarter turn reached, drum still. Hands off, then measure."
                                 : g_r.turnDeg >= RUN_TURN_DEG - RUN_TURN_TOL_DEG ? "Quarter turn reached. Wait until the drum is still."
                                 : "Turn the drum further by hand until the bar is full, then let go.";
                             ok = isnan(g_r.turnDeg) ? "Turned" : (g_r.turnReady ? "Measure" : ""); }
      else if (g_sub == 3) txt = "Hands off, measuring.";
      else { ok = g_r.tareCheckOk ? "Next" : ""; alt = g_r.tareCheckOk ? "" : "Next anyway"; redo = "Again";
             txt = g_r.tareCheckOk ? "" : "Zero point depends on the angle: is something holding the rotor (wheel on the drum, cable)?"; }
      break;
    case S_CTRL: {
      static char ctxt[640];
      title = "Load cell end stop";
      if (g_sub == 4) { title = "Zero after end stop"; txt = "Hands off, measuring."; }
      else if (g_sub == 5) { title = "Zero after end stop";
        const bool zok = !isnan(g_r.stopZeroN) && fabsf(g_r.stopZeroN) <= RUN_ZERO_LIMIT_N;
        txt = zok ? "Zero unchanged: the overload left no bias." : "Zero shifted after the press: the cell may be bent or the arm is caught. Zero again, or continue with W21.";
        ok = zok ? "Next" : ""; alt = zok ? "" : "Next anyway"; redo = zok ? "" : "Zero again"; }
      else {
        snprintf(ctxt, sizeof(ctxt), "Wheel lifted. Push the arm by hand SLOWLY in the pull direction against the end stop until the bar stops rising, then let go and wait until the arm is still. The end stop must engage between %.0f and %.0f %% of the cell's full scale: below that it limits the measurement, above that it does not protect the cell (%.0f %% is the limit). If the value rises above %.0f %% without holding: let go.",
                 RUN_STOP_MIN_PCT, RUN_STOP_MAX_PCT, LOADCELL_OVERLOAD_PCT, RUN_STOP_MAX_PCT);
        txt = ctxt; ok = "Released, still"; alt = "Skip"; redo = "Again"; }
      break; }
    case S_BASE:   title = "Idle-loss model";
      if (g_sub == 0) { ok = "Measure new";
        // Stored only within a series on the same wheel (same tire, tube, rim).
        const bool st = storedBaselineUsable() && storedWheelUsable();
        alt = st ? "Use stored" : "";
        static char t6[320];
        if (st) { char o[140]; profiles::Profile pp; profiles::get(g_r.profile, pp); originText(profileOrigin(pp), o, sizeof(o));
          snprintf(t6, sizeof(t6), "Spin up with the wheel resting, lift at %.0f km/h: idle loss and wheel model in one. Same wheel as the stored model (%s): stored allowed in a pressure series.", WIZ_KMH, o); }
        else snprintf(t6, sizeof(t6), "Spin up with the wheel resting, lift at %.0f km/h: idle loss and wheel model in one. Part of every run.", WIZ_KMH);
        txt = t6; }
      else if (g_sub == 1) { title = "Wheel resting?"; static char t6b[120];
        snprintf(t6b, sizeof(t6b), "Wheel rests on the drum, sliding weight in position. The drum runs up to %.0f km/h, then the wheel is lifted.", WIZ_KMH);
        txt = t6b; ok = "Spin up"; wheelCue = "down"; }
      else if (g_sub == 2) {
        const uint8_t w = state::wizardStep();
        if (w == state::WS_SPINUP) { title = "Spin-up with wheel"; static char t6c[100];
          snprintf(t6c, sizeof(t6c), "The wheel stays down until the drum has run steadily at %.0f km/h for %g s.", WIZ_KMH, WIZ_STEADY_MS / 1000.0);
          txt = t6c; }
        else if (w == state::WS_LIFT) { title = "Lift wheel now"; txt = "Lift with the eccentric. Detected from the wheel/drum speed ratio."; wheelCue = "up"; }
        else             { title = "Idle-loss pre-run"; txt = "Wheel coasts freely (wheel model), drum runs the plateaus (idle-loss model). Do not touch the wheel."; } }
      else if (g_sub == 3) { title = "Stopping"; static char t6d[100];
        snprintf(t6d, sizeof(t6d), "Wheel still coasting, do not touch -- the fit only ends below %.0f km/h at the wheel.", SPINDOWN_MIN_KMH);
        txt = wheel::spindownActive() ? t6d : ""; }
      else { title = "Lower wheel"; txt = "Drum still, wheel still. Wheel onto the drum."; ok = "Wheel lowered"; wheelCue = "down"; }
      break;
    case S_WHEEL:  title = "Wheel model";
      { static char t7[360], jEst[100];
        snprintf(jEst, sizeof(jEst), "J_wheel only estimated (%.2f m r\xc2\xb2): \xc2\xb1" "%.1f %%. Bifilar pendulum: step 1.", WHEEL_J_FACTOR, UNC_WHEEL_EST_REL * 100.0f);
        const char* jt = wheel::jWheelMeasured() ? "J_wheel measured." : jEst;
        char o[140]; originText(settings::wheelOrigin(), o, sizeof(o));
        if (g_r.wheelFresh) {
          float mNew, mOld;
          if (wheelCompare(mNew, mOld))
            snprintf(t7, sizeof(t7), "From this run. %s At %.0f km/h %.4f Nm, previous model of this wheel %.4f Nm (%+.0f %%).", jt, WHEEL_CMP_KMH, mNew, mOld, (mNew / mOld - 1.0f) * 100.0f);
          else snprintf(t7, sizeof(t7), "From this run. %s", jt);
          ok = "Next"; }
        else if (g_r.baseTaken && storedWheelUsable()) { snprintf(t7, sizeof(t7), "Stored, same wheel: %s. %s", o, jt); ok = "Next"; }
        else snprintf(t7, sizeof(t7), "No wheel model from the spin-down (W19). \xe2\x86\x90 Back and measure again.");
        txt = t7; }
      break;
    case S_READY:  title = "Wheel placed"; txt = "Sliding weight in position, beam level, wheel centred, cold pressure noted."; ok = "Start measurement"; wheelCue = "down"; break;
    case S_WARMUP: title = "Warm-up"; alt = "Skip rest"; break;
    case S_PLATEAUS: title = (state::plateauIndex() < g_r.seqN && g_r.seqPl[state::plateauIndex()] < 0) ? "Reference point" : "Plateaus"; break;
    case S_ANCHOR: title = "Reference point after"; break;
    case S_STOP:   title = "Stopping"; break;
    case S_BLEED:  title = "Letting air out"; alt = "By hand"; break;
    case S_POST:   title = "Idle-loss post-run";
      if (g_sub == 0) { txt = "Then the zero point is checked first, then the idle loss is repeated warm."; ok = "Wheel lifted"; alt = "Skip"; wheelCue = "up"; }
      else if (g_sub == 1) { title = "Zero point"; txt = "Hands off, measuring."; }
      else if (g_sub == 3) title = "Stopping";
      break;
    case S_PRESSURE: {
      static char tp[200]; const float t = seriesNext();
      title = "Next pressure";
      size_t k = 0; tp[0] = '\0';
      if (g_r.bleedWhy[0]) k = snprintf(tp, sizeof(tp), "Automatic given up: %s. ", g_r.bleedWhy);
      if (!isnan(t) && k < sizeof(tp)) snprintf(tp + k, sizeof(tp) - k, "Reduce pressure to %.2f bar. Wheel stays down.", t);
      else if (k < sizeof(tp)) snprintf(tp + k, sizeof(tp) - k, "Set the next pressure or end the series. Wheel stays down.");
      txt = tp; ok = "Pressure set, start"; alt = "End series";
      break; }
    case S_REPORT: title = "Report"; ok = "Close"; break;
    case S_ABORT:  title = "Aborted"; txt = g_r.abortWhy; ok = "Close"; break;
    default: break;
  }
  // Stopped (STOP or FAULT, 2026-11-29): the step waits. Repeat once the drum stands and the
  // fault has cleared; the wheel cue says where the wheel must be for the repeat.
  if (g_r.stopped) {
    static char stx[160];
    const bool idle = state::phase() == state::IDLE;
    snprintf(stx, sizeof(stx), "Stopped: %s. %s", g_r.stopWhy,
             idle ? "Repeat runs the whole step again." : (state::phase() == state::FAULT ? "Wait until the drum stands and the fault clears." : "Wait until the drum stands."));
    txt = stx; ok = ""; alt = ""; redo = idle ? "Repeat" : ""; act = idle ? "" : "Keep clear";
    wheelCue = (idle && (g_step == S_WARMUP || g_step == S_PLATEAUS || g_step == S_ANCHOR || g_step == S_BLEED)) ? "down" : "";
    if (g_step == S_BASE && g_sub >= 2) title = "Idle-loss model";
    if (g_step == S_POST && g_sub >= 1) title = "Idle-loss post-run";
  }
  // The step name already stands in the outline item above; the title only goes out
  // when a sub-step has its own (2026-11-24).
  static const char* const BASE[] = {"", "Create run", "Visual inspection", "System check", "Zeroing", "Load cell end stop",
                                     "Idle-loss model", "Wheel model", "Wheel placed", "Warm-up", "Plateaus",
                                     "Reference point after", "Stopping", "Idle-loss post-run", "Report"};
  if (g_step >= 1 && g_step < sizeof(BASE) / sizeof(BASE[0]) && strcmp(title, BASE[g_step]) == 0) title = "";
  J("{\"step\":%u,\"sub\":%u,\"id\":", static_cast<unsigned>(g_step), static_cast<unsigned>(g_sub)); JS(g_r.id);
  J(",\"title\":"); JS(title); J(",\"txt\":"); JS(txt); J(",\"act\":"); JS(act); J(",\"wheel\":"); JS(wheelCue);
  J(",\"ok\":"); JS(ok); J(",\"alt\":"); JS(alt); J(",\"redo\":"); JS(redo); J(",\"back\":%s", canBack() ? "true" : "false");
  J(",\"stopped\":%s,\"eta\":", g_r.stopped ? "true" : "false"); { const float e = etaS(); JN(e, 0); }
  J(",\"subMs\":%lu,\"warmMs\":%lu", static_cast<unsigned long>(inSubMs()), static_cast<unsigned long>(WARMUP_MS));
  // settle test of the warm-up for the graph (2026-11-29)
  J(",\"wMinMs\":%lu,\"wStMin\":%u,\"wStNm\":", static_cast<unsigned long>(warmMinMs()), static_cast<unsigned>(WARMUP_STABLE_MIN)); JN(WARMUP_STABLE_NM, 3); J(",\"wTtK\":"); JN(WARMUP_TTIRE_K_PER_MIN, 2);
  J(",\"spEndKmh\":"); JN(SPINDOWN_MIN_KMH, 1);   // wheel spin-down ends below this (graph, ETA)
  { const live::Arm a = live::arm(); J(",\"arm\":["); JN(a.ratio, 3); J(","); JN(a.sdNm, 3); J(",%s]", g_r.armBad ? "true" : "false"); }
  { LiveVals lv; const bool ok = g_live && g_live(lv);   // live values for the display, NAN while not steady
    J(",\"lvP\":"); JN(ok ? lv.pW : NAN, 1); J(",\"lvCrr\":"); JN(ok ? lv.crr : NAN, 5); J(",\"lvM\":"); JN(ok ? lv.mNm : NAN, 4); }
  // PROGRESS where something is measured: fraction 0..1 and one line of text with it.
  { char ptxt[PROG_TXT]; const float prog = progress(ptxt, sizeof(ptxt)); J(",\"prog\":"); JN(prog, 3); J(",\"progTxt\":"); JS(ptxt); }
  // Live raw-value trace while zeroing (step 4) and at the zero point after the run
  // (step 13, sub 1): deviations from the trace mean in counts, plus the scale to N
  // on F_roll. The UI draws it with a scale, so that fine flutter is visible.
  // Zero after the end stop (step 5, sub 4/5) too.
  if (g_step == S_TARE || (g_step == S_POST && g_sub == 1) || (g_step == S_CTRL && g_sub >= 4)) {
    static long tr[TRACE_N];
    const uint16_t n = torque::trace(tr, TRACE_N);
    double sum = 0;
    for (uint16_t i = 0; i < n; i++) sum += tr[i];
    const long mean = n ? lround(sum / n) : 0;
    J(",\"trMean\":%ld,\"trNow\":%ld,\"trNpc\":", mean, n ? tr[n - 1] : 0L); JN(countsToFrollN(1.0f), 7);
    J(",\"trTare\":%ld,\"trace\":[", torque::tareOffset());
    for (uint16_t i = 0; i < n; i++) J("%s%ld", i ? "," : "", tr[i] - mean);
    J("]");
  }
  J(",\"tareSigma\":"); JN(g_r.tareSigma, 1); J(",\"tareSigmaN\":"); JN(countsToFrollN(g_r.tareSigma), 4);
  J(",\"tareChk\":"); JN(g_r.tareCheckN, 3); J(",\"zeroEnd\":"); JN(g_r.zeroEndN, 3); J(",\"zeroLim\":%.3f", RUN_ZERO_LIMIT_N);
  J(",\"turnDeg\":"); JN(g_r.turnDeg, 1); J(",\"turnTarget\":%.0f,\"turnMin\":%.0f", static_cast<double>(RUN_TURN_DEG), static_cast<double>(RUN_TURN_DEG - RUN_TURN_TOL_DEG));
  // How old zero point and calibration are: zero point since it was set (ESP clock, so
  // at most since boot), calibration as local time from storage.
  { const uint32_t ta = settings::tareAgeMs();
    J(",\"tareAgeS\":"); if (ta == UINT32_MAX) J("null"); else J("%lu", static_cast<unsigned long>(ta / 1000));
    J(",\"calEpoch\":%lu,\"nowEpoch\":%lu", static_cast<unsigned long>(settings::calibEpoch()), static_cast<unsigned long>(epochNow(g_r))); }
  { const float fN = torque::newtons();
    J(",\"stopLive\":"); JN(isnan(fN) ? NAN : fabsf(fN) / LOADCELL_CAPACITY_N * 100.0f, 1);
    J(",\"stopPeak\":"); JN(g_r.stopPeakPct, 1); J(",\"stopZero\":"); JN(g_r.stopZeroN, 3);
    J(",\"stopMin\":%.0f,\"stopMax\":%.0f,\"stopBar\":%.0f", RUN_STOP_MIN_PCT, RUN_STOP_MAX_PCT, RUN_STOP_BAR_PCT); }
  J(",\"bar\":"); JN(tirepressure::bar(), 2); J(",\"barWarm\":"); JN(g_r.barWarm, 2); J(",\"tTire\":"); JN(tirepressure::tempC(), 1);
  J(",\"ser\":%s,\"serK\":%u,\"serN\":%u", g_r.series ? "true" : "false", static_cast<unsigned>(g_r.seriesK), static_cast<unsigned>(g_ser.n));
  // Automatic series: entries, and the pressure change under way (nominal next pressure, doses given, last dose).
  J(",\"serEnd\":"); JN(g_r.endBar, 2); J(",\"serStep\":"); JN(g_r.stepBar, 2); J(",\"serWin\":"); JN(g_r.winBar, 2);
  J(",\"serOk\":%s", bleeder::positionsKnown() ? "true" : "false");
  { const bool on = g_step == S_BLEED;   // dose only once given
    J(",\"blTgt\":"); JN(on || g_step == S_PRESSURE ? seriesNext() : NAN, 2);
    J(",\"blTry\":%u,\"blTurns\":%u", on && g_sub ? g_bl.tries : 0, on && g_sub ? g_bl.turns : 0); }
  J(",\"meta\":{\"t\":"); JS(g_r.meta.tire); J(",\"w\":"); JS(g_r.meta.rim); J(",\"h\":"); JS(g_r.meta.hub);
  J(",\"u\":%d,\"k\":", g_r.meta.tireNew); JN(g_r.meta.treadMm, 2);
  J(",\"q\":%d,\"qmiss\":", g_r.profile); JS(profiles::missing(g_r.profile).c_str()); J(",\"n\":"); JS(g_r.meta.note);
  J(",\"r\":"); JS(g_r.meta.etrto); J(",\"s\":"); JS(g_r.meta.tube);
  J(",\"b\":"); JN(g_r.meta.bar, 2); J(",\"c\":"); JN(g_r.meta.tempC, 1); J(",\"l\":"); JN(g_r.meta.loadMeasKg, 1); J(",\"lc\":"); JN(g_r.meta.loadCalcKg, 1); J(",\"p\":%d}", g_r.meta.posMm);
  J(",\"checks\":[");
  for (uint8_t i = 0; i < g_r.checkN; i++) { J("%s[", i ? "," : ""); JS(g_r.checks[i].name); J(",%d,", g_r.checks[i].res); JS(g_r.checks[i].val); J(",%d]", g_r.checks[i].ack ? 1 : 0); }
  J("],\"pre\":[");
  for (uint8_t i = 0; i < g_r.preN; i++) { J("%s", i ? "," : ""); jpoint(buf, len, p, g_r.pre[i], false); }
  J("],\"a0\":"); JN(g_r.a0, 5); J(",\"b0\":"); JN(g_r.b0, 7); J(",\"a0Old\":"); JN(g_r.a0Old, 5);
  J(",\"post\":[");
  for (uint8_t k = 0; g_r.postN && k < g_r.plateauN; k++) { const Drift d = drift(g_r, k); J("%s[", k ? "," : ""); JN(g_r.plateaus[k], 1); J(","); JN(d.post, 4); J(",");
    JN(isnan(d.n) ? NAN : fabsf(d.n), 3); J("]"); }
  J("],\"warm\":[");
  for (uint8_t i = 0; i < g_r.warmN; i++) { J("%s[%u,", i ? "," : "", g_r.warm[i].min); JN(g_r.warm[i].p, 1); J(","); JN(g_r.warm[i].crr, 5); J(","); JN(g_r.warm[i].bar, 2);
    J(","); JN(g_r.warm[i].m, 4); J(","); JN(g_r.warm[i].tTire, 1); J("]"); }   // + M, tire temperature for the settle line (2026-11-30)
  J("],\"anchorPre\":[");
  for (uint8_t i = 0; i < g_r.anchorPreN; i++) { J("%s", i ? "," : ""); jpoint(buf, len, p, g_r.anchorPre[i], true); }
  J("],\"mid\":[");
  for (uint8_t i = 0; i < g_r.midN; i++) { J("%s", i ? "," : ""); jpoint(buf, len, p, g_r.mid[i], true); }
  J("],\"pts\":[");
  for (uint8_t i = 0; i < g_r.measN; i++) { J("%s", i ? "," : ""); jpoint(buf, len, p, g_r.meas[i], true); }
  J("],\"stat\":[");
  if (g_r.measN) for (uint8_t i = 0; i < g_r.plateauN; i++) { const PlStat s = plateauStat(g_r, i);
    J("%s[%.1f,%u,%u,", i ? "," : "", g_r.plateaus[i], s.n, s.all); JN(s.m, 4); J(","); JN(s.sd, 4); J(","); JN(s.cRaw, 5); J(","); JN(s.cCorr, 5); J(","); JN(s.u, 5); J(",%u,", s.dof); JN(s.cNorm, 5); J("]"); }
  J("],\"anchor\":[");
  for (uint8_t i = 0; i < g_r.anchorN; i++) { J("%s", i ? "," : ""); jpoint(buf, len, p, g_r.anchor[i], true); }
  J("],\"anchorKmh\":"); JN(g_r.anchorKmh, 1);
  { float d; bool have; anchorDrift(g_r, d, have); J(",\"anchorDN\":"); JN(have ? d / rDrum() : NAN, 3); }
  J(",\"warn\":[");
  for (uint8_t i = 0; i < g_r.warnN; i++) { J("%s", i ? "," : ""); JS(g_r.warn[i]); }
  // URLs of the file browser (webui.cpp /fs/<medium><path>), null while not written.
  { const char* mn = storage::name(static_cast<storage::Media>(g_r.fileMedia));
    char u[136];
    J("],\"md\":"); if (g_r.fileMd[0]) { snprintf(u, sizeof(u), "/fs/%s%s", mn, g_r.fileMd); JS(u); } else J("null");
    J(",\"csv\":"); if (g_r.fileCsv[0]) { snprintf(u, sizeof(u), "/fs/%s%s", mn, g_r.fileCsv); JS(u); } else J("null");
    J(",\"dir\":"); if (g_r.fileMd[0]) { snprintf(u, sizeof(u), "/fs/%s%s/%s", mn, storage::ROOT_DIR, g_r.id); JS(u); } else J("null"); }
  J(",\"plateaus\":[");
  for (uint8_t i = 0; i < g_r.plateauN; i++) J("%s%.1f", i ? "," : "", g_r.plateaus[i]);
  J("],\"plAll\":[");   // all Setup speeds, for the choice in step 1
  for (uint8_t i = 0; i < settings::plateauCount(); i++) J("%s%.1f", i ? "," : "", settings::plateauKmh(i));
  J("]}");
  // Never cut JSON (review 2026-12-06): a minimal valid object, and the console says so.
  if (p >= len) {
    snprintf(buf, len, "{\"step\":%u,\"sub\":%u,\"id\":\"\",\"err\":\"too long\"}", static_cast<unsigned>(g_step), static_cast<unsigned>(g_sub));
    Serial.printf("# run::json: %u B do not fit %u B\n", static_cast<unsigned>(p), static_cast<unsigned>(len));
  }
}
#undef J
#undef JN
#undef JS

}  // namespace run
