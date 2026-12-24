#include "run.h"
#include "run_internal.h"
#include "psram.h"
#include "evlog.h"
#include "build_id.h"
#include "speed.h"
#include "calib.h"
#include "wallclock.h"
#include "calc/settle.h"
#include "calc/reststill.h"
#include "calc/warmup.h"
#include "calc/json.h"
#include "calc/linfit.h"
#include "calc/loss.h"
#include "calc/timefmt.h"
#include "calc/runid.h"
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
#include "lift.h"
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
namespace detail {

Step     g_step = S_OFF;
uint8_t  g_sub = 0;
uint32_t g_subMs = 0;          // since when in the sub-step
LiveFn   g_live = nullptr;
SeriesStore& g_ser = psram<SeriesStore>();
Record& g_r = psram<Record>();   // PSRAM (psram.h)

SemaphoreHandle_t g_mx = nullptr;   // run_internal.h Lock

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
// Start of a record (new run, next pressure): the rate watch and the raw-data watch (W30, W31) afresh.
void rawWatchBase(Record& r) {
  r.rate = calc::RateWatch();
  r.rawDropBase = rawlog::droppedTotal(); r.rawDropEnd = 0; r.rawFailBase = rawlog::runFails();
  r.rawDropWarned = r.rawFailWarned = false;
}
void go(Step s, uint8_t sub = 0) {
  g_step = s; g_sub = sub; g_subMs = millis(); rawMark();
  state::tireWatch(s == S_WARMUP || s == S_PLATEAUS || s == S_ANCHOR);   // wheel on the driven drum
  // Wheel lift (lift.h): up for the zero, after the plateaus and at every end of a run (builder
  // 2026-12-08). Lowering is state.cpp's, at LIFT_LOWER_KMH when a drive wants the wheel.
  // An abort lifts only when the wheel ran on the drum (builder 2026-12-15: a cancel in step 1 left it alone).
  if (settings::liftOn() && ((s == S_TARE && sub == 0) || s == S_STOP || s == S_POST || s == S_REPORT || (s == S_ABORT && g_r.rolled))) lift::raise();
}
// With the lift the stand lifts and waits by itself where the operator would lift and press OK:
// up, settled, drum still.
bool g_airSpun = false;   // the wheel was turned for the AirSpy in this run (step 1)
bool g_airWake = false;   // turning started by the Wake button: back to the form afterwards, no Next
bool g_airGot = false;    // the AirSpy reported while the wheel turned or was lifted
uint32_t g_airRollMs = 0; // the wheel rolls on the drum since (0 = not yet: run-up and lowering do not count)
bool g_wentBack = false;  // Back pressed: the next auto-start waits for one OK (review 2026-12-09: no drum start after STOP + Back)
bool liftReady() {
  return settings::liftOn() && lift::isUp() && lift::sinceDoneMs() >= RUN_TARE_SETTLE_MS && state::phase() == state::IDLE && revsrc::standing();
}
// The zeros at rest (step 4 tare, post-run zero) wait for the drum really at rest (calc/reststill.h):
// liftReady comes at STANDSTILL_KMH, while the shorted motor still brakes the creeping drum.
calc::RestStill g_rest;
const calc::RestStillCfg REST_CFG{REST_QUIET_MS, REST_WIN_MS, REST_STEP_NM, REST_STEADY_N};
uint32_t g_restSinceMs = 0;   // liftReady since (0 = not)
void restSample() {
  static uint32_t reads = 0;
  const uint32_t r = torque::readsTotal();
  if (r == reads) return;
  reads = r;
  g_rest.sample(REST_CFG, millis(), torque::countsToNm(static_cast<float>(torque::lastRaw() - torque::tareOffset())),
                speed::channel(speed::CH_MARK).sinceMs);
}
bool zeroReady() {
  if (!liftReady()) { g_restSinceMs = 0; return false; }
  const uint32_t now = millis();
  if (!g_restSinceMs) g_restSinceMs = now ? now : 1;
  const bool rest = g_rest.atRest(REST_CFG), late = now - g_restSinceMs >= REST_WAIT_MAX_MS;
  if (!rest && !late) return false;
  rawNote("event zero_rest wait_ms=%lu settled=%d", static_cast<unsigned long>(now - g_restSinceMs), rest ? 1 : 0);
  if (!rest) logger::note("Zero: drum not settled");
  g_restSinceMs = 0;
  return true;
}
// The drum runs down after a step and the next one drives anyway (builder 2026-12-12): with the wheel up
// it need not stand first, the next drive picks it up where it is (state.cpp: start from COAST; the lift
// lowers the wheel at LIFT_LOWER_KMH on the way). Not after a STOP, and not where something is measured at rest.
bool flyingOk() {
  return settings::liftOn() && lift::isUp() && !g_r.stopped && state::phase() == state::COAST;
}
void sub(uint8_t s) { g_sub = s; g_subMs = millis(); rawMark(); }
// Pressure and speed history of the open run (histJson), also while a step is stopped.
struct Hist { uint16_t s; int16_t cbar; int16_t dkmh; uint8_t step; };
Hist (&g_hist)[RUN_HIST_N] = psram<Hist[RUN_HIST_N]>();   // 14 KB: PSRAM, internal RAM is the upload's (TLS)
uint16_t g_histN = 0, g_histHead = 0;   // count, next slot
uint32_t g_histMs = 0, g_histT0 = 0;    // last sample; start of the run (g_r.startMs moves with every series stage)
void histSample() {
  const uint32_t now = millis();
  if (g_histMs && now - g_histMs < RUN_HIST_MS) return;
  g_histMs = now | 1;
  const float bar = tirepressure::liveBar();
  Hist h;
  h.s = static_cast<uint16_t>(std::min<uint32_t>((now - g_histT0) / 1000, UINT16_MAX));
  h.cbar = isnan(bar) ? INT16_MIN : static_cast<int16_t>(lroundf(bar * 100.0f));
  h.dkmh = static_cast<int16_t>(lroundf(revsrc::kmh() * 10.0f));
  h.step = static_cast<uint8_t>(g_step);
  Lock l;
  g_hist[g_histHead] = h;
  g_histHead = (g_histHead + 1) % RUN_HIST_N;
  if (g_histN < RUN_HIST_N) g_histN++;
}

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

float rDrum() { return settings::drumRadiusM(); }
calc::RunData view(const Record& r) {
  calc::RunData d;
  d.pre = {r.pre, r.preN}; d.post = {r.post, r.postN}; d.meas = {r.meas, r.measN};
  d.anchorPre = {r.anchorPre, r.anchorPreN}; d.anchor = {r.anchor, r.anchorN}; d.mid = {r.mid, r.midN};
  d.plateaus = r.plateaus; d.plateauN = r.plateauN; d.seqPl = r.seqPl; d.seqN = r.seqN;
  d.anchorKmh = r.anchorKmh; d.startMs = r.startMs; d.rDrum = rDrum(); d.loadN = r.loadN;
  d.a0 = r.a0; d.b0 = r.b0; d.baseTaken = r.baseTaken;
  // Wheel model as stored now, with the stored circumference (the one the run used).
  d.a1 = settings::wheelA1(); d.b1 = settings::wheelB1(); d.wheelCircM = settings::wheelCircM(); d.wheelUsed = r.wheelUsed;
  d.jWheelMeasured = wheel::jWheelMeasured();
  return d;
}
// Raw-value difference of the cell as force on F_roll, N. NAN without calibration.
float countsToFrollN(float counts) { return torque::countsToNm(counts) / rDrum(); }
// Raw-value mean of the sample as torque above the tare, Nm. NAN without calibration.
float sampleOffsetNm() {
  return torque::sampleN() ? torque::countsToNm(torque::sampleMean() - torque::tareOffset()) : NAN;
}

// Loss models for the correction: idle loss from this run (or adopted),
// wheel from the settings with the stored circumference.
// ------------------------------------------------------------- Sequence callbacks
void fromStats(Point& p, const state::PointStats& st) {
  p.v = st.v; p.vSd = st.vSd; p.m = st.mNm; p.mRaw = st.mRawNm; p.mInert = st.mInertNm; p.dvdtNet = st.dvdtNet;
  p.sd = st.sdNm; p.ripple = st.rippleNm; p.uSync = st.uSyncNm; p.imot = st.imot; p.vin = st.vin;
  p.tfet = st.tfet; p.tmot = st.tmot; p.dvdt = st.dvdtMax; p.plateau = st.plateau; p.k = st.k;
  p.revs = st.revs; p.ok = st.ok; p.realRevs = st.realRevs; p.tMs = st.tMs;
  p.bar = tirepressure::bar(); p.tTire = tirepressure::tempC();
  // Load arm on its stop (calc/armcheck.h): the cell must see what the motor drives.
  const float r = calc::armRatio(p.mRaw, p.imot, MOTOR_KT_NM_PER_A, ARM_MIN_A);
  if (!calc::armRatioOk(r, ARM_RATIO_MIN, ARM_RATIO_MAX)) {
    p.ok = false;
    if (!g_r.armPtWarned) { g_r.armPtWarned = true; warn("W25", "Point at %.1f km/h invalid: cell/motor %.2f, load arm on its stop?", p.v, r); }
  }
}
// A point into a list: filled first, then counted (the web task reads the count).
void addPoint(Point* list, uint8_t& n, uint8_t max, const Point& p) {
  if (n >= max) return;
  list[n] = p;
  publish(n);
}
// Load-cell rate and main loop of every point (calc/ratewatch.h, config.h HX711_RATE_MIN_REL), also of one a
// full list no longer keeps: warned at the first point below the limit; the protocol counts them.
void watchRate(const state::PointStats& st) {
  if (g_r.rate.add(st.sps, calc::rateRef(settings::calRecord().spsMeas, HX711_RATE_SPS), HX711_RATE_MIN_REL, st.loopMs, st.loopSect, st.loopSectMs))
    warn("W30", "Load cell %.1f values/s at %.1f km/h (expected %.1f): values lost; longest loop round %lu ms, section %s %lu ms",
         st.sps, st.v, g_r.rate.ref, static_cast<unsigned long>(st.loopMs), st.loopSect, static_cast<unsigned long>(st.loopSectMs));
}
void addStats(Point* list, uint8_t& n, uint8_t max, const state::PointStats& st) {
  watchRate(st);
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
  watchRate(st);
  if (g_r.measN >= MEAS_N) return;
  Point p;
  fromStats(p, st);
  p.plateau = static_cast<uint8_t>(role);
  addPoint(g_r.meas, g_r.measN, MEAS_N, p);
  if (!p.ok) warn("W03", "Point %.1f km/h #%u invalid: net dv/dt %.3f km/h/s, inertia residual %.2f %% of M", p.v, p.k + 1, p.dvdtNet,
                  calc::inertResidual(p.mInert, p.m, UNC_J_REL) * 100.0f);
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
// Every run goes to vmrr.de (upload.h), an aborted one too (builder 2026-12-12: the site lists it outside
// the chart, and its raw log is then taken from the server, never pulled off the stand).
void writeAndQueue(Record& r, bool completed = true) {
  writeFiles(r, completed);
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
constexpr const char* PRESSURE_OWN_WARN[] = {"W03", "W04", "W11", "W14", "W23", "W25", "W28", "W30", "W31"};
bool pressureOwnWarn(const char* w) {
  for (const char* c : PRESSURE_OWN_WARN) if (isWarn(w, c)) return true;
  return false;
}
// Next pressure of a series: this one is done (the zero is checked once, after the series); the next one
// shares tare, idle loss and wheel model and gets its own id, warm-up and measurement.
void nextPressure() {
  if (g_ser.n >= RUN_SERIES_MAX) { logger::fail("Series full: end it"); return; }
  g_r.meta.tempEndC = tirepressure::tempC();
  g_r.endMs = millis(); g_r.readsEnd = torque::readsTotal(); g_r.rawDropEnd = rawlog::droppedTotal();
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
    g_r.bleedTo = NAN;
    g_r.byServo = g_step == S_BLEED;
    g_r.blVolM3 = g_r.byServo ? g_dose.b.vol : NAN; g_r.blCM3 = g_r.byServo ? g_dose.b.c : NAN;
    g_r.startMs = millis(); g_r.readsStart = torque::readsTotal();
    g_r.endMs = 0; g_r.readsEnd = 0;   // set when this pressure ends (writeFiles keeps a set one)
    rawWatchBase(g_r);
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
bleeder::Doser g_dose;   // the dosing loop (bleeder.h), shared with the Setup test
using calc::BLEED_CFG;
using calc::BLEED_LIM;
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
// The tire watch is off in this step (go()); the floor of calc/bleed.h stands in for it, and
// nextPressure() gives it the new pressure as its reference. Also the Repeat: the target stays.
void startBleed() {
  go(S_BLEED);
  if (!state::startHold(BLEED_KMH)) stepStop(logger::lastNote());
}
// Target of the change under way: the start pressure before the first stage, else the next one.
float bleedTarget() { return g_r.preBleed ? g_r.startBar : !isnan(g_r.bleedTo) ? g_r.bleedTo : calc::bleedNext(g_r.nomBar, g_r.endBar, g_r.stepBar, g_r.winBar); }
// The first stage: down to the start pressure first if the tire is above its window (builder 2026-12-11).
void startFirst() {
  float bar = tirepressure::liveBar();
  if (isnan(bar)) bar = g_r.meta.bar;
  if (g_r.seriesK == 0 && bleedAuto() && !isnan(g_r.startBar) && bar > g_r.startBar + g_r.winBar) { g_r.preBleed = true; startBleed(); return; }
  startWarmup();
}
// The start pressure reached (ok) or not: the warm-up of the first stage follows either way, at the
// pressure there is; failing, the nominal pressure is the reading unless within the window.
void preBleedEnd(bool ok, const char* why) {
  bleeder::zero();
  const float bar = tirepressure::liveBar();
  g_r.preBleed = false;
  if (!ok) {
    warn("W28", "Start pressure not reached: %s (%.2f bar, start %.2f)", why, bar, g_r.startBar);
    evlog::add("event bleed_start_giveup bar=%.2f why=%s", bar, why);
    if (!isnan(bar) && fabsf(bar - g_r.startBar) > g_r.winBar) g_r.nomBar = bar;
  }
  if (!isnan(bar)) g_r.meta.bar = bar;
  rawNote("event bleed_start ok=%d bar=%.2f nom=%.2f", ok ? 1 : 0, bar, g_r.nomBar);
  state::tireWatchNewRun();   // the pressure was lowered on purpose
  startWarmup();
}
// Give up: drum stops, the finished pressures stay, the page "Next pressure" takes over by hand.
void bleedGiveUp(const char* why) {
  if (g_r.preBleed) { preBleedEnd(false, why); return; }
  bleeder::zero();
  snprintf(g_r.bleedWhy, sizeof(g_r.bleedWhy), "%s", why);
  const float bar = tirepressure::liveBar();
  warn("W28", "Automatic pressure change given up: %s (%.2f bar, target %.2f)", why, bar, calc::bleedNext(g_r.nomBar, g_r.endBar, g_r.stepBar, g_r.winBar));
  rawNote("event bleed_giveup why=%s", why);
  evlog::add("event bleed_giveup bar=%.2f why=%s", bar, why);
  notify::send(notify::URGENT, "warning", "Pressure change given up", "%s. Retry, set the next pressure by hand or end the series.", why);
  go(S_STOP); g_r.stopMs = millis();
  state::stopRun();
  logger::fail(g_r.bleedWhy);
}
// Automatic again on the page "Next pressure" (builder 2026-12-13): a retry after a give-up, or the series
// automatic from here on after a step made by hand. Below the window the pressure counts as set (air
// cannot be put back), else the servo takes the step from where the tire is.
bool stillOrSay();
void pressureAuto() {
  if (g_step != S_PRESSURE || isnan(g_r.endBar)) { logger::fail("Automatic: only in a series with an end pressure"); return; }
  if (!stillOrSay()) return;
  g_r.bleedWhy[0] = '\0';
  const float t = seriesNext(), bar = tirepressure::liveBar();
  evlog::add("event bleed_auto bar=%.2f target=%.2f", bar, t);
  if (!isnan(bar) && !isnan(t) && bar < t - g_r.winBar) { pressureSet(); return; }
  startBleed();
}
void serviceBleed() {
  if (state::phase() != state::HOLD) { stepStop("STOP pressed"); return; }
  const uint32_t now = millis();
  const float bar = tirepressure::liveBar();
  if (g_sub == 0) {
    if (fabsf(revsrc::kmh() - BLEED_KMH) < SPEED_TOLERANCE_KMH) {
      // Dose model (calc/bleed.h): air volume from the ETRTO size, the valve constant of this series
      // (none at the first stage: probe dose of BLEED_PROBE_TURNS).
      g_dose.arm(bleedTarget(), g_r.winBar, now,
                 calc::bleedVolumeM3(g_r.meta.etrto), g_r.seriesCM3, g_r.stepBar * BLEED_UNDER_STEP);
      sub(1);
    } else if (inSubMs() >= SETTLE_GIVEUP_MS) bleedGiveUp("speed not reached");
    return;
  }
  const int8_t r = g_dose.step(now, bar);
  const calc::Bleed& b = g_dose.b;
  if (g_dose.judged != calc::BLEED_WAIT) {
    g_dose.log(bar, "bleed");
    g_r.seriesCM3 = b.c;   // the series' c (blended in bleedStep) goes on to the next stage
  }
  if (r > 0 && g_r.preBleed) preBleedEnd(true, "");
  else if (r > 0) { const float t = b.target; nextPressure(); g_r.nomBar = t; }
  else if (r < 0) bleedGiveUp(g_dose.why);
  else if (g_dose.ph != g_sub) sub(g_dose.ph);   // sub 1..3 = the doser's phase (run_json shows it)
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
// W08: idle loss before against after, worst plateau (also for each pressure of a series).
void postDriftCheck(Record& r) {
  const float worst = calc::worstDriftN(view(r));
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
      if (calc::fitAB({g_r.pre, g_r.preN}, rDrum(), g_r.a0, g_r.b0)) { float lo, hi; calc::speedRange({g_r.pre, g_r.preN}, lo, hi); settings::setBaseline(g_r.a0, g_r.b0, lo, hi); }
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
  addCheck("Motor at controller", speedctl::motorOpen() ? -1 : 1,
           speedctl::motorOpen() ? "Disconnect detected" : "Connected");
  if (!torque::isResponding()) addCheck("Load cell", -1, "HX711 not responding");
  else if (torque::isSaturated()) addCheck("Load cell", -1, "saturated");
  else {
    const float fN = torque::newtons();
    if (isnan(fN)) addCheck("Load cell", 1, "responding");
    else addCheck("Load cell", 1, "responding · %.1f %% of full scale", torque::cellPctFS(fN));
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
    if (sd.state != storage::READY) addCheck("Storage", 0, "SD %s: report to flash, no raw data", storage::stateName(sd.state));
    else {
      // Write test (builder 2026-12-21): a card that mounts but takes no new files would lose raw log and
      // report of the whole run. Red and after the acknowledgeable checks: blocks the run. Not every refresh.
      static uint32_t at = 0; static bool ok = true, logged = false;
      if (!at || millis() - at >= RUN_CHECK_STORAGE_MS) {
        at = millis() | 1; ok = storage::writeProbe(storage::SD_CARD);
        if (!ok && !logged) { logger::fail("SD takes no new files: check the card"); logged = true; }
        if (ok) logged = false;
      }
      if (!ok) addCheck("Storage", -1, "SD takes no new files in %s: check or format the card", storage::ROOT_DIR);
    } }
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

void writeFiles(Record& r, bool completed) {
  // The end of an earlier pressure of a series was taken when the next one began (nextPressure).
  if (!r.endMs) { r.endMs = millis(); r.readsEnd = torque::readsTotal(); r.rawDropEnd = rawlog::droppedTotal(); }
  if (isnan(r.meta.tempEndC)) r.meta.tempEndC = tirepressure::tempC();
  if (!r.rawFile[0] && rawlog::fileName()[0]) {
    snprintf(r.rawFile, sizeof(r.rawFile), "%s (%s)", rawlog::fileName().c_str(), storage::name(rawlog::media()));
    rawNote("run end, protocol %s/%s/protocol.md", storage::ROOT_DIR, r.id);
  }
  // Into the run's session directory /vmrr/<id>/ (storage.h, since 2026-11-26), on the SD
  // card when it is ready, otherwise in the flash (storage::protocolMedia).
  char dir[96];
  snprintf(dir, sizeof(dir), "%s/%s", storage::ROOT_DIR, r.id);
  snprintf(r.fileMd, sizeof(r.fileMd), "%s/protocol.md", dir);
  snprintf(r.fileCsv, sizeof(r.fileCsv), "%s/points.csv", dir);
  storage::Media m = storage::protocolMedia();
  // The main loop never waits for the SD lock (storage.h): held elsewhere (a web ZIP), the
  // report goes to the flash as without a card.
  if (m == storage::SD_CARD && !storage::tryLockSd()) m = storage::FLASH;
  r.fileMedia = static_cast<uint8_t>(m);
  fs::FS* fsp = storage::fs(m);
  if (fsp) storage::makeDir(*fsp, dir);
  File f = fsp ? fsp->open(r.fileMd, "w") : File();
  if (f) { writeMd(f, r); f.close(); } else { r.fileMd[0] = '\0'; logger::fail("Report not written: file system"); }
  f = fsp ? fsp->open(r.fileCsv, "w") : File();
  if (f) { writeCsv(f, r); f.close(); } else r.fileCsv[0] = '\0';
  // report.pdf is not written on the stand (builder 2026-11-28): calc::report::write()
  // needs about 5.4 KB of stack and overflowed the 8 KB loopTask at the end of run
  // schwalbe-sx-r-42-406-2026-11-28-1806 (protocol and points were already written). The PDF is
  // made on the PC when the run is pulled off the card (tools/report_pdf, same layout code).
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
    rr.bar = r.meta.bar; rr.w = r.warm[r.warmN - 1].p; rr.kmh = r.anchorKmh;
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
  writeAndQueue(g_r, false);
  // No "Aborted" page (builder 2026-11-29): the only caller is Cancel run, the operator knows.
  // The protocol keeps the reason (W06, ABORTED line); the window closes to Manual.
  go(S_OFF);
}

// STOP or FAULT ends only the current step (builder 2026-11-29): the drum brakes, the run
// stays on the step and offers Repeat (the whole step from its start, once the drum stands
// and the fault has cleared), Back and Cancel. Before, both aborted the whole run.
void stepStop(const char* why) {
  if (g_r.stopped || g_r.lost || g_step == S_OFF || g_step == S_ABORT || g_step == S_REPORT) return;
  // A pressure loss in the measurement is no stop (builder 2026-12-12: "ohne Fehler, ohne Rueckfrage"):
  // the drum brakes as for any fault, then pressureLost() goes on with the series or ends the run.
  if ((g_step == S_WARMUP || g_step == S_PLATEAUS || g_step == S_ANCHOR) && state::phase() == state::FAULT
      && !strcmp(state::faultReason(), state::FAULT_TIRE_PRESSURE)) {
    g_r.lost = true;
    rawNote("event pressure_lost step=%u bar=%.2f", static_cast<unsigned>(g_step), tirepressure::liveBar());
    evlog::add("event pressure_lost step=%u bar=%.2f", static_cast<unsigned>(g_step), tirepressure::liveBar());
    bleeder::zero();
    state::tireWatch(false);
    torque::sampleStop();
    if (settings::liftOn()) lift::raise();
    return;
  }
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
  if (settings::liftOn()) lift::raise();
}
void startWarmup() {
  if (!state::startHold(g_r.anchorKmh)) { stepStop(logger::lastNote()); return; }
  go(S_WARMUP); g_r.warmStartMs = millis(); g_r.warmCut = false; g_r.warmN = 0; g_r.warmSettledMin = 0; g_r.wAvg.reset();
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
// Reference point = warm-up speed = one of the selected plateaus (calc::anchorFor); the plateaus follow in ascending order, with the reference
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

// Speeds of this run (2026-11-26): bit i = Setup plateau i is measured. Default all; only
// in step 1, and never none. Baseline pre/post, points and report all use this list.
void selectPlateaus(uint32_t mask) {
  const uint8_t n = settings::plateauCount();
  uint8_t k = 0;
  for (uint8_t i = 0; i < n; i++) if (mask & (1UL << i)) k++;
  if (!k) return;
  g_r.plateauN = 0;
  for (uint8_t i = 0; i < n; i++) if (mask & (1UL << i)) g_r.plateaus[g_r.plateauN++] = settings::plateauKmh(i);
  g_r.anchorKmh = calc::anchorFor(g_r.plateaus, g_r.plateauN, WARMUP_KMH);
  buildSeq();
}

// Step 1 with the lift: wheel onto the drum at LIFT_LOWER_KMH until the AirSpy reports (sub 1),
// then up again (sub 2). By Next once per run, or by the Wake button (builder 2026-12-10).
bool startAirTurn(bool wakeOnly) {
  if (!state::startHold(LIFT_LOWER_KMH)) return false;
  g_airWake = wakeOnly; g_airGot = false; g_airRollMs = 0;
  sub(1);
  evlog::add("airspy wake start%s", wakeOnly ? " (button)" : "");
  return true;
}
uint32_t airRollMs() { return g_airRollMs ? millis() - g_airRollMs : 0; }

void startRun() {
  g_airSpun = false; g_wentBack = false; g_airWake = false;
  bleeder::zero();   // left pressed from Setup or Manual: rest before anything turns
  {
    Lock l;
    g_r.~Record();
    new (&g_r) Record();   // no temporary on the main loop's stack
    g_histN = g_histHead = 0; g_histMs = 0; g_histT0 = millis();
  }
  g_r.startMs = millis();
  live::armClear();
  state::runTimesReset();
  state::tireWatchNewRun();
  g_r.readsStart = torque::readsTotal();
  rawWatchBase(g_r);
  // Preselected (builder 2026-12-12): every Setup speed and the pressure series down to RUN_SERIES_END_BAR,
  // start empty = the tire as is (only the reference speed and no series until then).
  g_r.plateauN = settings::plateauCount();
  for (uint8_t i = 0; i < g_r.plateauN; i++) g_r.plateaus[i] = settings::plateauKmh(i);
  g_r.series = RUN_SERIES_DEFAULT;
  if (bleeder::positionsKnown()) g_r.endBar = RUN_SERIES_END_BAR;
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
  g_r.anchorKmh = calc::anchorFor(g_r.plateaus, g_r.plateauN, WARMUP_KMH);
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
      if (atoi(val) == profiles::UNKNOWN) {   // a wheel not in the list (builder 2026-12-13): the ETRTO came with 'r'
        g_r.profile = profiles::UNKNOWN;
        snprintf(m.tire, sizeof(m.tire), "%s", UNKNOWN_TIRE); m.tube[0] = m.rim[0] = m.hub[0] = '\0';
        m.load0Kg = settings::loadNoWheelKg(); m.wheelKg = UNKNOWN_WHEEL_KG;   // placeholder, vmrr.de puts the weighed mass in
        m.massEntered = false; m.jWheel = NAN;
        if (!isnan(m.load0Kg)) { m.loadMeasKg = NAN; m.loadKg = m.load0Kg + m.wheelKg; g_r.loadN = m.loadKg * GRAVITY_MS2; state::setLoadN(g_r.loadN); }
        key = 't';
        break;
      }
      profiles::Profile p;
      if (!profiles::get(atoi(val), p)) { g_r.profile = -1; break; }
      g_r.profile = atoi(val);
      snprintf(m.tire, sizeof(m.tire), "%s", p.tire.c_str()); snprintf(m.tube, sizeof(m.tube), "%s", p.tube.c_str());
      snprintf(m.rim, sizeof(m.rim), "%s", p.rim.c_str()); snprintf(m.hub, sizeof(m.hub), "%s", p.hub.c_str());
      snprintf(m.etrto, sizeof(m.etrto), "%s", profiles::etrto(p.tire.c_str()).c_str());
      // Wheel load = load without wheel (measured once) + this wheel, weighed (builder 2026-11-30).
      m.load0Kg = settings::loadNoWheelKg(); m.wheelKg = p.mWheel; m.massEntered = false; m.jWheel = NAN; m.tireNote[0] = '\0';
      if (!isnan(m.load0Kg) && !isnan(m.wheelKg)) {
        m.loadMeasKg = NAN; m.loadKg = m.load0Kg + m.wheelKg; g_r.loadN = m.loadKg * GRAVITY_MS2; state::setLoadN(g_r.loadN);
      }
      key = 't';   // saved as the last run's header below
      break; }
    case 'n': strncpy(m.note, val, sizeof(m.note) - 1); break;
    // Step 1, after 'q' (2026-12-15): tire comment (unknown wheel), wheel mass kg, J_wheel kg m^2 (pendulum). Empty or
    // out of range = the profile's (the placeholder for an unknown wheel).
    case 'o': if (g_step == S_META && g_r.profile == profiles::UNKNOWN) snprintf(m.tireNote, sizeof(m.tireNote), "%s", val); break;
    case 'm':
      if (g_step != S_META || !(f >= WHEEL_MASS_MIN_KG && f <= WHEEL_MASS_MAX_KG)) break;
      m.wheelKg = f; m.massEntered = true;
      if (!isnan(m.load0Kg)) { m.loadMeasKg = NAN; m.loadKg = m.load0Kg + m.wheelKg; g_r.loadN = m.loadKg * GRAVITY_MS2; state::setLoadN(g_r.loadN); }
      break;
    case 'i': if (g_step == S_META) m.jWheel = (f > WHEEL_J_MIN_KGM2 && f < WHEEL_J_MAX_KGM2) ? f : NAN; break;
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
    case 'a': if (g_step == S_META) g_r.startBar = f > 0 ? f : NAN; break;   // start pressure, empty = the tire's (builder 2026-12-11)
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
// What the wheel of step 1 still lacks, "" if nothing: a profile's missing parts, or for an unknown
// wheel a readable ETRTO ("<width>-<bead seat>").
// By value: called from the main loop and the web task alike.
String wheelMissing() {
  if (g_r.profile == profiles::UNKNOWN) {
    int w = 0, d = 0; char extra = 0;
    return sscanf(g_r.meta.etrto, "%d-%d%c", &w, &d, &extra) == 2 && w > 0 && d > 0 ? "" : "ETRTO (width-diameter)";
  }
  return profiles::missing(g_r.profile);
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
    case S_TARE:  return g_sub == 0;                                       // zero: reads at rest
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

// With the lift steps 4 and 5 start by themselves (builder 2026-12-09), not after Back or a STOP and not
// where there is a choice (step 4 with a usable stored model). run_json.cpp shows the page alike.
bool autoStarts() {
  if (!settings::liftOn() || g_r.stopped || g_wentBack) return false;
  if (g_step == S_BASE) return g_sub == 0 && !(storedBaselineUsable() && storedWheelUsable());
  return g_step == S_READY;
}
void onOk() {
  if (g_r.stopped) return;   // only Repeat, Back or Cancel
  if (!stillOrSay()) return;
  g_wentBack = false;
  switch (g_step) {
    case S_META:
      // Temperature from the AirSpy (sits in the room at the valve); there has been no
      // separate room temperature since 2026-11-25.
      g_r.meta.tempC = tirepressure::tempC();
      if (tirepressure::fresh()) g_r.meta.bar = tirepressure::liveBar();
      // Wheel profile (2026-11-26): chosen in step 1, everything about the wheel was
      // entered beforehand in Setup. Only a complete profile goes on.
      if (wheelMissing().length()) break;
      // Entries the run cannot do without (moved here from the system check, 2026-11-29).
      if (isnan(g_r.loadN) || g_r.loadN <= 0.0f) { logger::fail("Wheel load missing"); break; }
      // The AirSpy reports only while the wheel turns: with the lift the stand turns it (wheel
      // lowered onto the drum at LIFT_LOWER_KMH) until a value comes (builder 2026-12-08).
      if (g_sub == 0 && settings::liftOn() && !g_airSpun && isnan(tirepressure::liveBar()) && state::phase() == state::IDLE) {
        g_airSpun = true;   // once per run: a silent AirSpy then takes the pressure by hand
        startAirTurn(false);
        break;
      }
      if (g_sub != 0) break;
      if (isnan(g_r.meta.bar)) { logger::fail("Tire pressure missing"); break; }
      // Automatic series from a start pressure (builder 2026-12-11): the tire is let down to it first, and the
      // series counts from it, not from the reading (which may be anything).
      if (g_r.series && !isnan(g_r.endBar)) {
        if (!bleeder::positionsKnown()) { logger::fail("Valve servo not set up: leave the end pressure empty"); break; }
        if (!isnan(g_r.startBar) && g_r.startBar > g_r.meta.bar + g_r.winBar) { logger::fail("Start pressure above the tire's"); break; }
        if (const char* e = calc::bleedPlanError(isnan(g_r.startBar) ? g_r.meta.bar : g_r.startBar, g_r.endBar, g_r.stepBar, g_r.winBar, BLEED_LIM)) { logger::fail(e); break; }
      }
      g_r.nomBar = g_r.series && !isnan(g_r.endBar) && !isnan(g_r.startBar) ? g_r.startBar : g_r.meta.bar;
      { profiles::Profile p;
        profiles::get(g_r.profile, p);
        if (p.hasModel()) { g_r.a1Old = p.a1; g_r.b1Old = p.b1; g_r.woOld = profileOrigin(p); g_r.prevSame = true; }
        else { g_r.a1Old = g_r.b1Old = NAN; g_r.prevSame = false; }
        // Mass and J of THIS wheel into use; without a measured J none (estimated from the mass).
        // Entered in step 1 (2026-12-15): the mass and the pendulum's J go before the profile's.
        settings::setWheelMassKg(g_r.meta.massEntered ? g_r.meta.wheelKg : g_r.profile == profiles::UNKNOWN ? UNKNOWN_WHEEL_KG : p.mWheel);
        const float j = !isnan(g_r.meta.jWheel) ? g_r.meta.jWheel : p.jWheel;
        settings::setWheelJKgm2(isnan(j) ? 0.0f : j);
        if (!isnan(g_r.meta.jWheel)) snprintf(g_r.meta.jSrc, sizeof(g_r.meta.jSrc), "entered in step 1");
        else if (p.jEp) { char d[24]; fmtTime(p.jEp, d, sizeof(d), true);
                          snprintf(g_r.meta.jSrc, sizeof(g_r.meta.jSrc), "%s %s", p.jMethod == 'a' ? "arm pendulum" : "stand", d); }
        else snprintf(g_r.meta.jSrc, sizeof(g_r.meta.jSrc), "%s", isnan(p.jWheel) ? "" : "vmrr.de list"); }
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
      break;
    case S_BASE:
      if (g_sub == 0) {                             // drive new -> confirm wheel placed
        // "Use stored" and Back before (review 2026-12-06): nothing of the adopted model may stay,
        // or drift() and wheelModelOk() would fall back to it should the new spin-down fail (W19).
        g_r.baseTaken = false; g_r.wheelFresh = false; g_r.a0 = g_r.b0 = NAN;
        dropWarnings([](const char* w) { return isWarn(w, "W02"); });
        sub(1);
        if (settings::liftOn()) onOk();   // no "wheel resting?": the lift lowers it at LIFT_LOWER_KMH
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
      startFirst();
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
// The tire lost pressure in the measurement (builder 2026-12-12), decided once the drum stands. What this
// pressure measured stays (W29). Still at or above the series' end (less its window): the series goes on at
// the highest stage at or below the reading (let down further if needed). Below, or no automatic series: the
// run ends as usual with the post-run idle loss. Nothing to confirm.
void pressureLost() {
  g_r.lost = false;
  float bar = tirepressure::liveBar();
  if (isnan(bar)) bar = tirepressure::bleBar();
  bool own = false;
  for (uint8_t i = 0; i < g_r.measN; i++) own = own || g_r.meas[i].ok;
  const bool any = own || g_ser.n;
  if (!own && g_ser.n) { Lock l; g_r = g_ser.r[--g_ser.n]; }   // nothing at this pressure: the last finished one goes on
  const float nom = g_r.nomBar;
  const bool on = bleedAuto() && !isnan(bar) && bar >= g_r.endBar - g_r.winBar && g_ser.n + 1 < RUN_SERIES_MAX;
  if (own) warn("W29", "Pressure lost in the measurement (%.2f bar nominal, %.2f bar after): %s", nom, bar,
                on ? "this pressure ends here, the series goes on" : "the run ends here with the post-run");
  rawNote("event pressure_lost_next bar=%.2f go_on=%d", bar, on ? 1 : 0);
  if (!on) { g_r.endEarly = true; go(S_STOP); g_r.stopMs = millis(); return; }
  float t = calc::bleedNext(nom, g_r.endBar, g_r.stepBar, g_r.winBar);   // the highest stage below the lost one ...
  while (calc::bleedMore(t, g_r.endBar, g_r.winBar) && t - g_r.winBar > bar) t = calc::bleedNext(t, g_r.endBar, g_r.stepBar, g_r.winBar);   // ... that the tire still has
  if (any) { g_r.bleedTo = t; startBleed(); return; }   // stored by nextPressure once reached
  g_r.startBar = g_r.nomBar = t; g_r.preBleed = true; startBleed();   // first pressure, nothing measured: it becomes t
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
      warn("W11", "Warm-up cut short after %lu min", static_cast<unsigned long>(inSubMs() / MS_PER_MIN));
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
  if (speedctl::driving()) return false;
  // Stopped: Back only while nothing measured would be thrown away (not from the reference
  // after, the stop or the post-run: Repeat or Cancel there, review 2026-11-29).
  if (g_r.stopped) return state::phase() == state::IDLE && g_step >= S_CHECKS && g_step <= S_PLATEAUS;
  switch (g_step) {
    case S_CHECKS: case S_WHEEL: case S_READY: return true;
    case S_TARE: return g_sub != 1;
    case S_BASE: return g_sub == 0 || g_sub == 1 || g_sub == 4;
    default: return false;
  }
}
void onBack() {
  if (!canBack()) return;
  g_wentBack = true;
  torque::sampleStop();
  if (g_r.stopped) {   // back to the page before the step: preparation as usual, the drive to "wheel placed"
    g_r.stopped = false; g_r.stopWhy[0] = '\0';
    rawNote("event step_back step=%u", static_cast<unsigned>(g_step));
    if (g_step >= S_WARMUP) { go(S_READY); return; }
  }
  switch (g_step) {
    case S_CHECKS: go(S_META); break;
    case S_TARE:   runChecks(); go(S_CHECKS, 1); break;
    case S_BASE:   if (g_sub == 1) sub(0); else go(S_TARE); break;
    case S_WHEEL:  go(S_BASE); break;
    case S_READY:  go(S_BASE); break;   // the wheel-model page is shown only when the model is missing
    default: break;
  }
}
// Repeat after STOP or FAULT: the whole step from its start (builder 2026-11-29; in the
// measurement drive all plateaus again), only with the drum still and the fault cleared.
void repeatStep() {
  if (state::phase() != state::IDLE || speedctl::driving() || !revsrc::standing()) {
    logger::fail(state::phase() == state::FAULT ? "Fault still active: wait until the drum stands" : "Drum still turning: wait until it stands");
    return;
  }
  // The FAULT clears by itself at standstill; the cause need not be gone (review 2026-11-29).
  // Before driving again: what the system check would refuse.
  if (speedctl::motorOpen()) { logger::fail("Emergency stop or motor disconnected"); return; }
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
}

}  // namespace detail
using namespace detail;

// ------------------------------------------------------------- public
void begin(LiveFn live) {
  g_live = live;
  g_mx = xSemaphoreCreateMutex();
  // storage::begin() mounts LittleFS (storage.h), no longer here: since 2026-11-25 an
  // unreadable flash is no longer formatted silently.
}

// Raw data of the run (W31, builder 2026-12-23): bytes dropped from the full ring, or the run's log ended by an
// error (storage lost, full, write error) while the run goes on. Counted by rawlog since boot, so neither a
// restarted file nor a manual log or one still draining confuses it. Once each per record.
static void rawWatch() {
  if (!g_r.rawDropWarned && rawlog::droppedTotal() != g_r.rawDropBase) {
    g_r.rawDropWarned = true;
    warn("W31", "Raw data: %lu bytes dropped, the ring ran full", static_cast<unsigned long>(rawlog::droppedTotal() - g_r.rawDropBase));
  }
  if (!g_r.rawFailWarned && rawlog::runFails() != g_r.rawFailBase) {
    g_r.rawFailWarned = true;
    warn("W31", "Raw data stopped during the run: %s", rawlog::runFailWhy());
  }
}
void service() {
  static uint32_t spinSeq = 0;   // followed outside a run too: a manual spin-up is not the run's
  const bool spinNew = live::spin().seq != spinSeq;
  spinSeq = live::spin().seq;
  restSample();
  if (g_step == S_OFF || g_step == S_ABORT || g_step == S_REPORT) return;
  if (!revsrc::standing()) g_r.rolled = true;
  histSample();
  rawWatch();
  if (g_r.lost) { if (state::phase() == state::IDLE) pressureLost(); return; }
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
    case S_META:
      if (g_sub >= 1) {   // a value while the wheel turns or is lifted counts (stale again by the time it is up)
        const float b = tirepressure::liveBar();
        if (!isnan(b)) { g_r.meta.bar = b; g_airGot = true; }
      }
      if (g_sub == 1) {   // turning the wheel for the AirSpy
        const bool hold = state::phase() == state::HOLD;
        // The timeout counts from the wheel rolling on the drum: run-up, lift travel and the
        // contact check ate into it before (2026-12-10: gave up, the AirSpy was there right after).
        if (!g_airRollMs && hold && !state::liftStaging()) g_airRollMs = millis() | 1;
        const bool late = airRollMs() > LIFT_AIRSPY_TIMEOUT_MS;
        if (g_airGot || late || !hold) {
          evlog::add("airspy wake %s after %lu s rolling, %lu s in all", g_airGot ? "ok" : late ? "timeout" : "drive ended",
                     static_cast<unsigned long>(airRollMs() / 1000), static_cast<unsigned long>(inSubMs() / 1000));
          if (hold) state::stopRun();
          lift::raise();
          sub(2);   // OK again once the drum stands and the wheel is up
        }
      } else if (g_sub == 2 && liftReady()) {
        sub(0);
        if (!g_airGot) logger::fail("AirSpy silent: enter the pressure");
        else if (!g_airWake) onOk();
        g_airWake = false;
      }
      break;
    case S_TARE:
      if (g_sub == 0 && zeroReady()) { state::startTare(); sub(1); break; }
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
      break;
    case S_BASE:
      // With the lift and nothing to choose (no stored model usable) no confirmation (builder
      // 2026-12-09): the spin-up starts once the wheel is up and settled and the drum stands.
      if (g_sub == 0 && autoStarts() && liftReady()) { onOk(); break; }
      // STOP or a refused sequence start during the wizard spin-up or the lift wait: no
      // sequence callback exists yet, so seqDone never comes (review 2026-11-29).
      { static bool lift = false;   // the lift moment: once per entry (notify.h)
        const bool now = g_sub == 2 && state::wizardStep() == state::WS_LIFT;
        if (now && !lift && !settings::liftOn()) notify::send(notify::URGENT, "arrow_up", "Lift wheel NOW", "Drum at %.0f km/h.", WIZ_KMH);
        lift = now; }
      if (g_sub == 2 && state::wizardStep() == state::WS_ABORTED) { stepStop(logger::lastNoteBad() ? logger::lastNote() : "STOP pressed"); return; }
      // Drum stands still AND the wheel spin-down has ended (otherwise lowering would cut the fit short).
      if (g_sub == 3 && (state::phase() == state::IDLE || flyingOk()) && !wheel::spindownActive()) {
        state::wizardAck();
        // Fresh = set during THIS run (an old stored model is not fresh, finding 2026-11-26).
        g_r.wheelFresh = settings::haveWheelModel() && settings::wheelModelAgeMs() <= millis() - g_r.startMs;
        if (g_r.wheelFresh) {
          settings::setWheelOrigin(metaAsRunMeta(), g_r.id);
          profiles::setModel(g_r.profile, settings::wheelA1(), settings::wheelB1(), settings::wheelCircM(), g_r.meta.bar, g_r.id, settings::wheelOrigin().epoch,
                             settings::wheelJKgm2());
        }
        if (!g_r.wheelFresh) warn("W19", "Wheel model not determinable from the spin-down (too few revolutions)");
        sub(4);   // -> lower the wheel
        if (settings::liftOn()) { wheelModelOrPage(); break; }   // stays up: the warm-up lowers it at speed
        notify::send(notify::HIGH_PRIO, "arrow_down", "Lower wheel", "Idle-loss model done. Drum and wheel still.");
      }
      break;
    case S_READY:   // with the lift no confirmation (builder 2026-12-09): starts once up, settled, drum still
      if (autoStarts() && (liftReady() || flyingOk())) startFirst();
      break;
    case S_WARMUP:
      // The warm-up begins when the wheel rolls: not while the lift still brings it down.
      if (g_sub == 0 && state::liftStaging()) { g_subMs = g_r.warmStartMs = millis(); if (state::phase() == state::HOLD) break; }
      if (g_sub == 0) {
        // one live point per minute (every 30 s in a series' later stages); continue after WARMUP_MS
        const uint32_t step = inSubMs() / warmStepMs(g_r);
        const float minute = step * (warmStepMs(g_r) / static_cast<float>(MS_PER_MIN));
        const uint8_t sn = warmStableN(g_r);
        // Track the live value: the minute point takes the last valid one of the minute,
        // not whatever the moment happens to give (at 30 km/h it was mostly not steady).
        // Since 2026-11-26 the minute value is the MEAN of all valid live values of that
        // minute: a single snapshot scattered by +-0.012 Nm, and five of them rarely lay
        // within WARMUP_STABLE_NM even with the tire settled.
        { LiveVals lv;
          if (g_live && g_live(lv)) {
            g_r.liveLast = lv; g_r.liveLastMs = millis();
            g_r.wAvg.add(lv.mNm, lv.pW, lv.crr);
          } }
        if (step >= 1 && g_r.warmN < WARM_N && (g_r.warmN == 0 || g_r.warm[g_r.warmN - 1].min < minute)) {
          Warm w;
          w.min = minute; w.bar = tirepressure::bar(); w.tTire = tirepressure::tempC();
          if (g_r.wAvg.mean(w.m, w.p, w.crr)) {}
          else if (g_r.liveLastMs && millis() - g_r.liveLastMs < RUN_WARM_LIVE_MAX_MS) { w.m = g_r.liveLast.mNm; w.p = g_r.liveLast.pW; w.crr = g_r.liveLast.crr; }
          else { w.m = w.p = w.crr = NAN; }
          g_r.wAvg.reset();
          g_r.warm[g_r.warmN] = w; publish(g_r.warmN);
          // One console line per minute: shows what the settle test sees.
          { float lo = INFINITY, hi = -INFINITY;
            for (uint8_t k = g_r.warmN > sn ? g_r.warmN - sn : 0; k < g_r.warmN; k++) { lo = fminf(lo, g_r.warm[k].m); hi = fmaxf(hi, g_r.warm[k].m); }
            Serial.printf("# Warm-up min %.1f: M %.4f Nm, P %.1f W, Crr %.5f, tire %.1f degC, span of last %u: %.4f Nm (limit %.3f)\n",
                          minute, w.m, w.p, w.crr, w.tTire, static_cast<unsigned>(g_r.warmN < sn ? g_r.warmN : sn), hi - lo, WARMUP_STABLE_NM); }
          // Settled? The last warmStableN(g_r) values (calc/warmup.h); the temperature limit per value interval.
          constexpr uint8_t SN_MAX = WARMUP_STABLE_MIN > WARMUP_SERIES_STABLE_N ? WARMUP_STABLE_MIN : WARMUP_SERIES_STABLE_N;
          if (inSubMs() >= warmMinMs() && g_r.warmN >= sn) {
            float p[SN_MAX], t[SN_MAX];
            for (uint8_t k = 0; k < sn; k++) {
              const Warm& x = g_r.warm[g_r.warmN - sn + k]; p[k] = x.m; t[k] = x.tTire;
            }
            if (calc::warmupSettled(p, t, sn, WARMUP_STABLE_NM, WARMUP_TTIRE_K_PER_MIN * warmStepMs(g_r) / MS_PER_MIN)) {
              g_r.warmSettledMin = minute;
              logger::note("Warm-up settled");
              sub(1);
            }
          }
        }
        if (g_sub == 0 && inSubMs() >= WARMUP_MS) sub(1);
        if (state::phase() != state::HOLD) { const char* w = state::stopWhy(); stepStop(w ? w : "STOP pressed"); return; }
      }
      if (g_sub == 1) {
        g_r.barWarm = tirepressure::bar(); g_r.tTireWarm = tirepressure::tempC();
        // Warm-up as a machine-time sample only when it ran by itself (not cut short).
        // Only the first warm-up: a series' later stages are shorter by design (WARMUP_SERIES_MIN_MS).
        if (!g_r.warmCut && g_r.seriesK == 0) calc::timeAdd(state::runTimes(), calc::TK_WARMUP, (millis() - g_r.warmStartMs) / 1000.0f);
        startPlateaus();
      }
      break;
    case S_STOP:
      if (state::phase() == state::IDLE && g_r.series && !bleedAuto() && !g_r.endEarly) { go(S_PRESSURE);
        notify::send(notify::HIGH_PRIO, "arrow_down", "Next pressure", "Pressure %u done. Set the next pressure or end the series.", static_cast<unsigned>(g_r.seriesK + 1)); }
      else if (state::phase() == state::IDLE) { go(S_POST);   // also an automatic series at its end pressure
        if (!settings::liftOn()) notify::send(notify::HIGH_PRIO, "arrow_up", "Lift wheel", "Plateaus done. Lift for the post-run."); }
      break;
    case S_BLEED: serviceBleed(); break;
    case S_POST:
      if (g_sub == 0 && zeroReady()) { torque::sampleBegin(); sub(1); break; }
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
    case 'a': pressureAuto(); return true;
    case 'w':   // Wake the AirSpy (step 1, lift on): the wheel turns on the drum until it reports
      if (g_step != S_META || g_sub != 0 || !settings::liftOn()) { logger::fail("Wake: only in step 1 with the lift"); return false; }
      if (state::phase() != state::IDLE) { logger::fail("Drum still turning: wait until it stands"); return false; }
      return startAirTurn(true);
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
bool bleeding() { return g_step == S_BLEED && !g_r.stopped; }
bool busy()   { return g_step != S_OFF && g_step != S_REPORT && g_step != S_ABORT; }
bool pendulumOk() { return !busy() || g_step == S_META; }
const char* id() { return g_step != S_OFF ? g_r.id : ""; }
void refsJson(char* buf, size_t n) {
  const storage::Media m = storage::protocolMedia();
  if (g_step == S_OFF) { snprintf(buf, n, "{\"r\":[]}"); return; }
  if (m == storage::SD_CARD) storage::lockSd();
  fs::FS* f = storage::fs(m);
  if (f) refruns::json(*f, buf, n, g_r.meta.tire, g_r.meta.etrto, g_r.meta.bar, g_r.anchorKmh, g_r.id); else snprintf(buf, n, "{\"r\":[]}");
  if (m == storage::SD_CARD) storage::unlockSd();
}
uint8_t step() { return static_cast<uint8_t>(g_step); }
const bleeder::Doser* doser() { return g_step == S_BLEED && g_sub >= 1 ? &g_dose : nullptr; }

void histJson(char* buf, size_t len) {
  Lock l;
  const uint16_t n = g_histN, k = n > RUN_HIST_SEND_N ? (n + RUN_HIST_SEND_N - 1) / RUN_HIST_SEND_N : 1;
  size_t p = snprintf(buf, len, "{\"ms\":%lu,\"d\":[", static_cast<unsigned long>(RUN_HIST_MS * k));
  const uint16_t first = (g_histHead + RUN_HIST_N - n) % RUN_HIST_N;
  bool any = false;
  for (uint16_t i = 0; i < n && p + 32 < len; i++) {
    if (i % k && i != n - 1) continue;   // every k-th, the last always
    const Hist& h = g_hist[(first + i) % RUN_HIST_N];
    char b[12];
    if (h.cbar == INT16_MIN) snprintf(b, sizeof(b), "null"); else snprintf(b, sizeof(b), "%.2f", h.cbar / 100.0f);
    p += snprintf(buf + p, len - p, "%s[%u,%s,%.1f,%u]", any ? "," : "", h.s, b, h.dkmh / 10.0f, h.step);
    any = true;
  }
  snprintf(buf + p, len - p, "]}");
}

}  // namespace run
