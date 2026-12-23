#include "state.h"
#include "bleedtest.h"
#include "run.h"
#include "calc/linfit.h"
#include "calc/settle.h"
#include "calc/tirewatch.h"
#include "calc/markcheck.h"
#include "calc/markslearn.h"
#include "calc/runtime.h"
#include "calc/ratewatch.h"
#include "console.h"
#include "rawlog.h"
#include <stdarg.h>
#include "config.h"
#include "settings.h"
#include "speed.h"
#include "drivespeed.h"
#include "revsrc.h"
#include "torque.h"
#include "speedctl.h"
#include "vesc/vesc.h"
#include "logger.h"
#include "tirepressure.h"
#include "webui.h"
#include "wheel.h"
#include "live.h"
#include "lift.h"

namespace state {
namespace {

Phase g_phase = IDLE;
RunMode g_run = RUN_NONE;
uint8_t g_plateau = 0;
uint8_t g_revs = 0;

// Sequence (state.h): speeds, points per plateau, callbacks.
float     g_seq[SEQ_MAX];
uint8_t   g_seqN = 0, g_pointsPer = 1, g_k = 0;
bool      g_coastAtEnd = true;
PointFn   g_onPoint = nullptr;
SeqDoneFn g_onDone = nullptr;

// Machine times of the run in progress (calc/runtime.h, 2026-11-29) and the events of the
// measurement (builder 2026-11-29: begin and end of every point in the log).
calc::RunTimes g_times;
uint32_t g_transMs = 0;          // plateau change: since when, and from which speed
float    g_transFrom = NAN;
uint32_t g_pointMs = 0;          // begin of the current point
const char* g_stopWhy = nullptr; // why the state machine stopped a sequence by itself (stopWhy())
Phase    g_obsPhase = IDLE; uint32_t g_obsMs = 0; float g_obsKmh = 0;   // phase observer
bool     g_coastBraked = false;   // COAST entered by stopRun (brake), not by coastRun (free coasting)
// Wheel lift around a drive (liftGate below).
enum Want : uint8_t { W_ANY, W_UP, W_DOWN };
enum Stage : uint8_t { ST_NONE, ST_UP, ST_SPIN, ST_LOWER };
enum Resume : uint8_t { R_PLATEAU, R_HOLD, R_WIZARD };
Stage  g_stage = ST_NONE;
Want   g_want = W_ANY;
Resume g_resume = R_HOLD;
float  g_resKmh = NAN;
bool   g_stageIdle = false;   // ST_UP with nothing driving meanwhile (no "loop switched off")
// "event <name> key=value ..." to the console and as a note into the raw log. Not through
// logger::note: that line is the UI's message line, an event must not overwrite a failure.
void event(const char* fmt, ...) {
  char t[112] = "event ";
  va_list a; va_start(a, fmt); vsnprintf(t + 6, sizeof(t) - 6, fmt, a); va_end(a);
  Serial.print("# "); Serial.println(t);
  rawlog::text(t);
}
const char* runName();

// Spread within a point: mean per revolution from the partial sums of the
// accumulator (torque::sumRaw) and the speed per revolution.
struct RevStats {
  double   prevSum = 0; uint32_t prevN = 0;
  double   s = 0, ss = 0, sv = 0, svv = 0; uint8_t n = 0;
  float    dvdtMax = 0; bool fault = false;
  double   sImot = 0, sVin = 0; uint16_t nTele = 0;
  // Regression line v(t) over the whole point: its slope is the NET acceleration
  // that the inertia torque J*dw/dt leaves in the mean (docs/11-review.md K1).
  // Time relative to the start of the point, seconds.
  uint32_t t0 = 0; calc::LinFit vt;   // v over t
  void reset() { *this = RevStats(); t0 = millis(); }
  void rev() {
    const uint32_t cnt = torque::sampleCount();
    const double sum = torque::sumRaw();
    if (cnt > prevN) {
      const double m = (sum - prevSum) / (cnt - prevN);
      const double v = revsrc::kmh();
      s += m; ss += m * m; sv += v; svv += v * v; n++;
    }
    prevSum = sum; prevN = cnt;
  }
  void tick() {
    const float a = revsrc::dvdtKmhS();
    if (!isnan(a) && fabsf(a) > dvdtMax) dvdtMax = fabsf(a);
    if (vesc::values().fault != 0) fault = true;
    sImot += vesc::values().currentMotor; sVin += vesc::values().vIn; nTele++;
    const double t = (millis() - t0) / 1000.0, v = revsrc::kmh();
    vt.add(t, v);
  }
  // Slope of the regression line, km/h/s. NAN below 0.5 s of data.
  float dvdtNet() const {
    // Time span below ~0.5 s (variance T^2/12) -> NAN, that is what the degeneracy limit is for.
    return static_cast<float>(vt.slope(POINT_DVDT_MIN_N, POINT_DVDT_VAR_MIN_S2 * vt.n * vt.n));
  }
};
RevStats g_rs;
calc::Settle g_settle;           // settling after a plateau change (calc/settle.h)
uint32_t g_faultSinceMs = 0;
uint32_t g_faultStandstillMs = 0;   // since when the drum has been still in FAULT
float g_loadN = NAN;
const char* g_faultReason = "";

const calc::SettleCfg SETTLE_CFG = {SETTLE_MS, SETTLE_STEADY_MS, SETTLE_MAX_MS, SETTLE_GIVEUP_MS,
                                    SETTLE_TOL_KMH, SPEED_TOLERANCE_KMH * SETTLE_RESPIN_FACTOR, SETTLE_DVDT_KMH_S};
// The baseline run (wheel lifted) settles and accepts points against BASELINE_DVDT_REL of the
// limits (2026-11-29, external review): it carries the loss model A0/B0.
const calc::SettleCfg SETTLE_CFG_BASE = {SETTLE_MS, SETTLE_STEADY_MS, SETTLE_MAX_MS, SETTLE_GIVEUP_MS,
                                         SETTLE_TOL_KMH, SPEED_TOLERANCE_KMH * SETTLE_RESPIN_FACTOR, SETTLE_DVDT_KMH_S * BASELINE_DVDT_REL};
// Idle-loss model M_idle(w) = A0 + B0 w^2: during an idle-loss run the measurement
// points (w^2, M) are collected as regression sums, at the end they are fitted and
// stored (settings::setBaseline). No point list needed.
using Fit = calc::LinFit;   // solve() requires three points, calc/linfit.h
Fit g_fit;


bool     g_wizard = false;      // wizard active (across all phases)
bool     g_wizardDone = false;  // the wizard's idle-loss run has finished
bool     g_wizardAborted = false;
uint32_t g_wizSteadyMs = 0, g_wizSlipMs = 0;
float    g_wizRatioRef = 0.0f;  // wheel/drum ratio with the wheel resting
PointFn   g_wizOnPoint = nullptr;  // callbacks of the guided run, otherwise null
SeqDoneFn g_wizOnDone  = nullptr;
float     g_wizKmh[PLATEAU_MAX];   // plateaus of the guided run
uint8_t   g_wizKmhN = 0;

void storeBaselineFit(const char* why) {
  float a0, b0;
  if (g_fit.solve(a0, b0) && settings::setBaseline(a0, b0)) {
    Serial.print("# Idle-loss model stored ("); Serial.print(why);
    Serial.print(", "); Serial.print(static_cast<int>(g_fit.n));
    Serial.print(" points): A0="); Serial.print(a0, 4);
    Serial.print(" Nm  B0="); Serial.print(b0, 7); Serial.println(" Nm/(rad/s)^2");
    Serial.println("# Enter in config.h and docs/03-parameters.md.");
  } else {
    logger::fail("Idle-loss model not stored: too few points or implausible");
  }
}

// The end of a sequence is reported only in the NEXT service() pass: the callback
// (run.cpp) starts sequences there and stops the drive, and that must not happen
// while finishPoint() is still on the stack (since 2026-11-25).
SeqDoneFn g_pendingDone = nullptr; bool g_pendingCompleted = false, g_pendingSet = false;
void endSequence(bool completed) {
  const SeqDoneFn fn = g_onDone;
  g_onPoint = nullptr; g_onDone = nullptr; g_seqN = 0;
  if (fn) { g_pendingDone = fn; g_pendingCompleted = completed; g_pendingSet = true; }
}
void deliverPending() {
  if (!g_pendingSet) return;
  g_pendingSet = false;
  const SeqDoneFn fn = g_pendingDone; g_pendingDone = nullptr;
  if (fn) fn(g_pendingCompleted);
}

// Tire watch (calc/tirewatch.h): armed by the guided run while the wheel rests on the drum.
bool            g_tireOn = false;
calc::TireWatch g_tire;

// coast: only release the drive instead of braking. This applies to "operator gone"
// (docs/07-safety.md §4, docs/10-firmware.md W3: the run aborts, the drum coasts
// down) -- until 2026-11-25 this case braked with 20 A and also reported
// "control loop switched off", because loop() had already released.
void enterFault(const char* reason, bool coast = false) {
  g_tireOn = false;
  // An idle-loss run with enough points for the fit is a result even when aborted.
  if (g_run == RUN_BASELINE && g_fit.n >= calc::LINFIT_SOLVE_MIN_N) storeBaselineFit("abort");
  g_faultReason = reason;
  g_phase = FAULT;
  g_run = RUN_NONE;
  endSequence(false);
  if (g_wizard) g_wizardAborted = true;
  if (coast) speedctl::coast(); else speedctl::stop();
  g_coastBraked = !coast;
  logger::fail(reason);
}

// Shutdown criteria. See docs/07-safety.md §4.
const char* tireCheck() {
  if (!g_tireOn) return nullptr;
  static const calc::TireCfg cfg = {TIRE_DROP_BAR, TIRE_CIRC_REL, TIRE_MIN_KMH, TIRE_HOLD_MS, TIRE_STILL_MS};
  const bool steady = fabsf(speedctl::rampKmh() - speedctl::targetKmh()) < RAMP_AT_TARGET_KMH
                      && fabsf(revsrc::dvdtKmhS()) < STEADY_DVDT_KMH_S;
  const float bar = tirepressure::liveBar();
  switch (calc::tireStep(g_tire, cfg, millis(), bar, wheel::revCount(), wheel::revCircM(),
                         wheel::circumferenceM(), revsrc::kmh(), steady)) {
    case calc::TIRE_PRESSURE: return FAULT_TIRE_PRESSURE;
    case calc::TIRE_CIRC:     return "FAULT: wheel circumference jump";
    case calc::TIRE_STILL:    return "FAULT: wheel not turning";
    default:                  return nullptr;
  }
}

// Drum magnets (calc/markcheck.h): missing or extra marks at steady speed.
calc::MarkCheck g_marks;
// Drum marks per revolution from the motor (calc/markslearn.h): at steady speed, marks counted over
// MARKS_LEARN_REVS motor revolutions (direct drive: ERPM / pole pairs is the drum's rpm). A count
// other than the one in use is taken when two windows in a row agree; stored per drum. Only from
// evenly spaced marks: a window with a missed or an extra pulse (a magnet missing or the wrong way
// round: one long or short spacing) counts for nothing -- the magnet check stops the run for it.
void learnMarks() {
  static uint32_t lastMs = 0, marks0 = 0, bad0 = 0;
  static double motorRevs = 0.0;
  static uint8_t candidate = 0;
  const uint32_t now = millis();
  const float dt = lastMs ? (now - lastMs) / 1000.0f : 0.0f;
  lastMs = now;
  // Not in a run: a new count mid-point would mix the angle bins of the old and the new one.
  const bool steady = g_run == RUN_NONE && speedctl::running() && fabsf(speedctl::rampKmh() - speedctl::targetKmh()) < RAMP_AT_TARGET_KMH
                      && drivespeed::kmh() >= MARK_PATTERN_MIN_KMH;
  const uint32_t bad = speed::missedPulses() + speed::extraPulses();
  if (!steady || dt > 0.5f) { motorRevs = 0.0; marks0 = speed::markCount(); bad0 = bad; return; }
  motorRevs += fabsf(static_cast<float>(vesc::values().erpm)) / MOTOR_POLE_PAIRS / 60.0f * dt;
  if (motorRevs < MARKS_LEARN_REVS) return;
  const uint8_t n = calc::marksPerRevFromMotor(speed::markCount() - marks0, motorRevs, MARKS_LEARN_TOL_REL,
                                               MARKS_PER_REV_MIN, MARKS_PER_REV_MAX);
  const bool even = bad == bad0;
  motorRevs = 0.0; marks0 = speed::markCount(); bad0 = bad;
  if (!n || !even) return;
  if (n == speed::marksPerRev()) { candidate = 0; settings::setDrumMarks(n); return; }
  if (n != candidate) { candidate = n; return; }
  candidate = 0;
  event("marks_learned n=%u was=%u", static_cast<unsigned>(n), static_cast<unsigned>(speed::marksPerRev()));
  speed::setMarksPerRev(n);
  settings::setDrumMarks(n);
}

const char* markCheck() {
  const bool steady = revsrc::angleReference() && speedctl::running()
                      && fabsf(speedctl::rampKmh() - speedctl::targetKmh()) < RAMP_AT_TARGET_KMH
                      && drivespeed::kmh() >= MARK_PATTERN_MIN_KMH;   // not from the marks: a bad mark must not end the check
  switch (calc::markStep(g_marks, steady, speed::revCount(), speed::missedPulses(), speed::extraPulses(),
                         MARK_FAULT_REVS, MARK_FAULT_MAX)) {
    case calc::MARK_MISSING: return "FAULT: drum mark missing (magnet?)";
    case calc::MARK_EXTRA:   return "FAULT: drum mark extra pulses";
    default:                 return nullptr;
  }
}

void checkFaults() {
  const char* reason = nullptr;
  learnMarks();

  // Standstill despite a setpoint. Without drum marks speed::stalled() cannot see
  // this, and a revolution calculated from the controller speed never "stalls" —
  // hence here via duty and speed. The finding of 2026-11-18: 0.045 duty,
  // 2.5 A motor current, drum still. That is commutation.
  const bool standstill = speedctl::stalledUnderDuty();

  // Short; the user interface shows the text as it is.
  if (torque::isSaturated())        reason = "FAULT: load cell saturated";
  else if (!torque::isResponding()) reason = "FAULT: HX711 not responding";
  else if (isCalibrated() && fabsf(torque::newtons() + CELL_PRELOAD_N) > MAX_FORCE_N)   // absolute cell load (2026-11-28)
                                    reason = "FAULT: force limit";
  // Either direction (2026-12-06), from the marks AND the controller (2026-12-08): a mark count not
  // learned yet on this drum reads the marks too slow when the drum has fewer of them.
  // Since 2026-12-08 at the drum surface with the circumference SET (another drum: only that is
  // entered), not the drum 2.0 rpm MAX_DRUM_RPM (now only the limit of tools/vesc_console.py).
  else if (fmaxf(fabsf(revsrc::revPerSec()), isnan(drivespeed::revPerSec()) ? 0.0f : fabsf(drivespeed::revPerSec()))
           * settings::drumCircumferenceM() * MS_TO_KMH > V_MAX_KMH + OVERSPEED_MARGIN_KMH)
                                    reason = "FAULT: speed limit";
  // Operator gone FIRST: loop() has then already released the drive, and the
  // dropout criterion below would otherwise name the wrong cause.
  else if (operatorGone())          reason = "FAULT: operator gone";
  else if (!vesc::connected())      reason = "FAULT: no controller";
  else if (vesc::values().fault != 0) {
    static char rbuf[64];
    snprintf(rbuf, sizeof(rbuf), "FAULT: controller: %s", vesc::faultText(vesc::values().fault));
    reason = rbuf;
  }
  // The control loop switched itself off (dropout: no controller values, emergency-stop
  // path) while this side is still driving: without this case the machine stayed in
  // POINT on 2026-11-24, and the guided run waited forever for its point.
  else if (!speedctl::running() && !(g_stage == ST_UP && g_stageIdle) && (g_phase == SPINUP || g_phase == SETTLE || g_phase == POINT ||
                                    g_phase == HOLD || g_phase == WIZ_SPINUP))
                                    reason = "FAULT: control loop switched off";
  else if (speedctl::motorOpen())   reason = "FAULT: disconnect detected";
  else if (standstill)              reason = "FAULT: drum not turning";
  // Check marks against the motor and missing speed pulses only when the drum marks really count.
  // Against their own calculated source both would be tautological.
  // And only from STALL_DUTY_MIN: when starting, the ramp is already running while
  // the drum still stands -- without this threshold the FAULT tripped after 2 s,
  // before it broke away (2026-11-25, first run with counting marks).
  else if (revsrc::angleReference() && speedctl::rampKmh() > STANDSTILL_KMH &&
           speedctl::duty() > STALL_DUTY_MIN && speed::stalled())
                                    reason = "FAULT: no speed pulses";
  // Marks against the motor (controller tachometer): only with this drum's mark count learned.
  else if (revsrc::angleReference() && settings::drumMarks() && speed::slipDetected(speedctl::running() && vesc::driving()))
                                    reason = "FAULT: drum marks disagree with motor";
  else if (const char* m = markCheck()) reason = m;
  else if (const char* t = g_stage == ST_NONE ? tireCheck() : nullptr) reason = t;   // the wheel is not on the drum yet   // debounced in calc/tirewatch.h, then FAULT_SETTLE_MS

  if (reason == nullptr) {
    g_faultSinceMs = 0;
    return;
  }
  // Debounce: short outliers should not shut down.
  const uint32_t now = millis();
  if (g_faultSinceMs == 0) { g_faultSinceMs = now; return; }
  if (now - g_faultSinceMs >= FAULT_SETTLE_MS) enterFault(reason, operatorGone());
}

// Supply lost (config.h SUPPLY_LOST_V, docs/07-safety.md §4): the bus is gone and the turning motor
// feeds it, so ESP32 and relays stay alive and nothing else would brake. Checked in every phase,
// independent of checkFaults; the drum marks tell "turning" without the controller.
bool supplyLost() {
  static uint32_t since = 0;
  const bool turning = speed::revPerSec() > STANDSTILL_RPS;
  const bool low = turning && (!vesc::connected() || vesc::values().vIn < SUPPLY_LOST_V);
  if (!low) { since = 0; return false; }
  const uint32_t now = millis();
  if (since == 0) { since = now; return false; }
  return now - since >= FAULT_SETTLE_MS;
}

// ---- Wheel lift around a drive (lift.h, builder 2026-12-08). With the lift on, a drive that wants
// the wheel on the drum never starts the loaded drum from rest (breakaway, logbook 2026-11-28): the
// wheel goes up, the drum runs to LIFT_LOWER_KMH, the wheel comes down, and only when it rolls at
// drum speed the drive goes on to its target. A drive that wants it lifted (idle loss) waits until
// it is up. Meanwhile the phase stays what the start set (SPINUP, HOLD, WIZ_SPINUP); SPINUP and
// WIZ_SPINUP hold still, the tire watch rests, and liftService() calls the start again at the end.

bool drumTurning() { return fabsf(revsrc::kmh()) >= LIFT_SEE_KMH; }
void stageSpin() {
  if (!speedctl::setTargetKmh(LIFT_LOWER_KMH)) { g_stage = ST_NONE; enterFault(speedctl::lastRefusal()); return; }
  g_stage = ST_SPIN; g_stageIdle = false;
}
// true: the lift takes this start over; false: drive now.
bool liftGate(Want w, Resume r, float kmh) {
  if (!settings::liftOn() || w == W_ANY) return false;
  const bool turning = drumTurning();
  if (w == W_UP && lift::isUp()) return false;
  if (w == W_DOWN && lift::isDown() && turning) return false;
  g_want = w; g_resume = r; g_resKmh = kmh;
  if (w == W_DOWN && lift::isUp()) { stageSpin(); return true; }
  lift::raise();
  g_stage = ST_UP; g_stageIdle = !speedctl::running();
  event("lift stage=up want=%s", w == W_UP ? "up" : "down");
  return true;
}
void gotoPlateau(uint8_t idx);
void liftFail(const char* why) {
  g_stage = ST_NONE;
  logger::fail(why);
  g_stopWhy = why;
  if (g_wizard) g_wizardAborted = true;
  stopRun();
}
void liftService() {
  if (g_stage == ST_NONE) return;
  if (g_phase == FAULT || g_phase == IDLE || g_phase == COAST) { g_stage = ST_NONE; return; }
  if (lift::pos() == lift::HALTED) { liftFail("Lift stopped"); return; }
  bool done = false;
  if (!settings::liftOn()) done = true;                      // switched off in Setup: drive as before
  else if (g_stage == ST_UP && lift::isUp()) {
    if (g_want == W_UP) done = true; else stageSpin();
  } else if (g_stage == ST_SPIN && fabsf(revsrc::kmh() - LIFT_LOWER_KMH) < LIFT_LOWER_TOL_KMH) {
    lift::lower(); g_stage = ST_LOWER;
    event("lift stage=lower kmh=%.1f", revsrc::kmh());
  } else if (g_stage == ST_LOWER && lift::isDown()) {
    if (lift::contact() == 1) done = true;
    else if (lift::sinceDoneMs() > LIFT_CONTACT_MS) { liftFail("Wheel not on drum"); return; }
  }
  if (!done) return;
  g_stage = ST_NONE;
  event("lift stage=done");
  switch (g_resume) {
    case R_PLATEAU: gotoPlateau(g_plateau); break;
    case R_HOLD:    if (!speedctl::setTargetKmh(g_resKmh)) enterFault(speedctl::lastRefusal()); break;
    case R_WIZARD:  g_wizSteadyMs = 0; if (!speedctl::setTargetKmh(g_resKmh)) enterFault(speedctl::lastRefusal()); break;
  }
}

void gotoPlateau(uint8_t idx) {
  g_plateau = idx;
  if (liftGate(g_run == RUN_BASELINE ? W_UP : W_DOWN, R_PLATEAU, g_seq[idx])) { g_phase = SPINUP; return; }
  g_k = 0;
  if (!speedctl::setTargetKmh(g_seq[idx])) {
    enterFault(speedctl::lastRefusal());
    return;
  }
  calc::settlePlateau(g_settle, millis());
  g_transMs = millis();
  g_transFrom = idx == 0 ? revsrc::kmh() : g_seq[idx - 1];
  event("plateau seq=%u target=%.1f from=%.1f run=%s", static_cast<unsigned>(idx), g_seq[idx], g_transFrom, runName());
  g_phase = SPINUP;
}
// SETTLE or SPINUP -> POINT: first point of the plateau begins; the plateau change is a sample.
void beginFirstPoint(bool steady) {
  const uint32_t now = millis();
  const float s = (now - g_transMs) / 1000.0f;
  event("%s seq=%u dt_s=%.1f", steady ? "settled" : "settle_giveup", static_cast<unsigned>(g_plateau), s);
  calc::timeTrans(g_times, s, g_seq[g_plateau] - g_transFrom, g_run == RUN_MEASURE);
  g_pointMs = now;
  console::loopPeakReset();
  event("point_begin seq=%u k=%u v=%.2f", static_cast<unsigned>(g_plateau), static_cast<unsigned>(g_k), revsrc::kmh());
}
// Into POINT: accumulator and revolution statistics afresh, then the first point begins.
void enterPoint(bool steady) {
  torque::resetAccumulator();
  g_rs.reset();
  g_revs = 0;
  g_phase = POINT;
  beginFirstPoint(steady);
}

// Standard runs (m0/m1): all plateaus from the settings, one point per plateau,
// then coast down.
void startRun(RunMode mode) {
  float kmh[PLATEAU_MAX];
  const uint8_t n = settings::plateauCount();
  for (uint8_t i = 0; i < n; i++) kmh[i] = settings::plateauKmh(i);
  startSequence(mode, kmh, n, 1, true, nullptr, nullptr);
}

// Settle and point limits of the current run (config.h SETTLE_DVDT_KMH_S, POINT_DVDT_*, BASELINE_DVDT_REL).
const calc::SettleCfg& settleCfg() { return g_run == RUN_BASELINE ? SETTLE_CFG_BASE : SETTLE_CFG; }
// Measurement run: by the residual of the inertia correction against the signal (calc/settle.h);
// baseline run (wheel lifted, small idle-loss signal, carries A0/B0): the fixed dv/dt limit.
bool pointOk(float dvdtNet, float mInert, float mNm) {
  if (isnan(dvdtNet)) return false;
  if (g_run == RUN_MEASURE) return calc::pointValid(mInert, mNm, UNC_J_REL, POINT_INERT_RESID_MAX);
  return fabsf(dvdtNet) < POINT_DVDT_NET_MAX_KMH_S * (g_run == RUN_BASELINE ? BASELINE_DVDT_REL : 1.0f);
}

// Effective moment of inertia at the drum shaft: drum, and in the measurement run
// the resting wheel, converted with the square of the radius ratio.
float effectiveInertia() {
  float j = settings::drumJKgm2();   // learned in the run-ups (speedctl.cpp), else CELL_INERTIA_KGM2
  if (g_run == RUN_MEASURE) {
    const float jr = wheel::jWheelKgm2(), uWheel = settings::wheelCircM();
    if (!isnan(jr) && !isnan(uWheel) && uWheel > WHEEL_CIRC_MIN_M) {
      const float q = settings::drumRadiusM() / (uWheel / (2.0f * PI));
      j += jr * q * q;
    }
  }
  return j;
}

void finishPoint() {
  const float v = revsrc::kmh();
  const float raw = torque::averageRaw();
  const float fN = torque::averageN();
  const float mRawNm = isnan(fN) ? NAN : fN * settings::torqueArmM();
  // Inertia correction (docs/09-measurement-theory.md eq. 14, docs/12 K1): the net
  // acceleration over the point produces J*dw/dt in the mean. Subtract it, and discard
  // the point only if the residual (UNC_J_REL of it) would be above 1 %.
  const float dvdtNet = g_rs.dvdtNet();
  const float mInert = isnan(dvdtNet) ? 0.0f
      : effectiveInertia() * (dvdtNet * KMH_TO_MS / settings::drumRadiusM());
  const float mNm = isnan(mRawNm) ? NAN : mRawNm - mInert;
  const float pW = isnan(mNm) ? NAN : mNm * revsrc::omega();
  const float fRoll = isnan(mNm) ? NAN : mNm / settings::drumRadiusM();

  // Crr only in the measurement run and only with a known wheel load. In the BASELINE
  // run it is meaningless; the subtraction is done by the evaluation, not the firmware.
  float crr = NAN;
  if (g_run == RUN_MEASURE && !isnan(fRoll) && !isnan(g_loadN) && g_loadN > 0.0f) {
    crr = fRoll / g_loadN;
  }

  // Rate and loop of this point (calc/ratewatch.h): the accumulator holds every value of the point.
  float sps; uint32_t loopMs, loopSectMs; const char* loopSect;
  { const uint32_t now = millis();
    sps = calc::rateOf(torque::sampleCount(), now - g_pointMs);
    loopMs = console::loopPeakMs(); loopSect = console::loopPeakSect(); loopSectMs = console::loopPeakSectMs();
    calc::timeAdd(g_times, calc::TK_POINT, (now - g_pointMs) / 1000.0f * v);
    event("point_end seq=%u k=%u v=%.2f m_nm=%.4f dt_s=%.1f sps=%.1f loop_ms=%lu", static_cast<unsigned>(g_plateau), static_cast<unsigned>(g_k), v, mNm,
          (now - g_pointMs) / 1000.0f, sps, static_cast<unsigned long>(loopMs));
    g_pointMs = now;
    console::loopPeakReset(); }
  logger::point(name(), revsrc::revCount(), v, raw, fN, mNm, pW, crr,
                g_loadN, tirepressure::bar(),
                g_run == RUN_BASELINE ? "baseline" : "measure");
  if (revsrc::angleReference()) logger::angleBins();
  if (g_run == RUN_BASELINE && !isnan(mNm) && pointOk(dvdtNet, mInert, mNm)) {   // only accepted points carry A0/B0
    const double w = revsrc::omega();
    g_fit.add(w * w, mNm);
  }

  // Spread and validity to the caller of the sequence (run.cpp).
  if (g_onPoint) {
    PointStats ps;
    const float sdRaw = calc::sdFromSums(g_rs.s, g_rs.ss, g_rs.n);
    ps.v   = g_rs.n ? static_cast<float>(g_rs.sv / g_rs.n) : v;
    ps.vSd = calc::sdFromSums(g_rs.sv, g_rs.svv, g_rs.n);
    ps.raw = raw;
    ps.mNm = mNm; ps.mRawNm = mRawNm; ps.mInertNm = mInert; ps.dvdtNet = dvdtNet;
    const float nmPerCount = settings::calibrated() ? settings::loadcellNPerCount() * settings::torqueArmM() : NAN;
    ps.sdNm = isnan(sdRaw) ? NAN : sdRaw * nmPerCount;
    ps.rippleNm = torque::rippleRaw() * nmPerCount;
    ps.realRevs = revsrc::realRevolutions();
    // Without the marks the window is off by up to one revolution; of a first-order
    // disturbance with amplitude a, up to a/N then remains.
    ps.uSyncNm = (ps.realRevs || isnan(ps.rippleNm) || g_revs == 0) ? 0.0f : ps.rippleNm / 2.0f / g_revs;
    ps.dvdtMax = g_rs.dvdtMax;
    ps.imot = g_rs.nTele ? static_cast<float>(g_rs.sImot / g_rs.nTele) : NAN;
    ps.vin  = g_rs.nTele ? static_cast<float>(g_rs.sVin / g_rs.nTele) : NAN;
    ps.tfet = vesc::values().tempFet;
    ps.tmot = vesc::values().tempMotor;
    ps.revs = g_revs; ps.plateau = g_plateau; ps.k = g_k;
    ps.ok = !g_rs.fault && pointOk(dvdtNet, mInert, mNm)
            && fabsf(ps.v - g_seq[g_plateau]) < STEADY_TOL_KMH;
    ps.tMs = millis();
    ps.sps = sps; ps.loopMs = loopMs; ps.loopSect = loopSect; ps.loopSectMs = loopSectMs;
    g_onPoint(ps);
  }

  if (g_k + 1 < g_pointsPer) {
    // Next point on the same plateau, without settling again.
    g_k++;
    torque::resetAccumulator();
    g_rs.reset();
    g_revs = 0;
    event("point_begin seq=%u k=%u v=%.2f", static_cast<unsigned>(g_plateau), static_cast<unsigned>(g_k), revsrc::kmh());
    return;
  }
  if (g_plateau + 1 < g_seqN) {
    gotoPlateau(g_plateau + 1);
  } else {
    // A0 + B0*w^2 needs two speeds: a one-speed sequence (run at the reference speed only) is no
    // failure, run.cpp takes its mean as idle loss there (W12). 2026-11-30: was a red fail line.
    if (g_run == RUN_BASELINE && g_seqN >= 2) storeBaselineFit("complete");
    if (g_wizard) g_wizardDone = true;
    g_run = RUN_NONE;
    if (g_coastAtEnd) {
      logger::note("Run finished — drum coasting down");
      speedctl::coast();   // coast down freely, do not brake (docs/05-test-procedure.md §B8)
      g_phase = COAST;
    } else {
      g_phase = HOLD;      // stays at the last speed, run.cpp decides
    }
    endSequence(true);
  }
}

}  // namespace

void begin() {
  if (const uint8_t n = settings::drumMarks()) speed::setMarksPerRev(n);   // learned on this drum before
  g_phase = IDLE;
  g_run = RUN_NONE;
  g_loadN = settings::loadN();   // default LOAD_DEFAULT_N or the stored value
}

void service() {
  // The main loop reads and accumulates the force values — it calls
  // torque::update() and is thus the only one that knows when a new raw value is there.
  //
  // One flag per drum revolution counts the revolutions of the current measurement point.
  const bool revDone = revsrc::consumeRevFlag();
  deliverPending();   // sequence end from the last pass

  // Shutdown criteria in every driving phase (also WIZ_*) AND whenever the motor is driven, in any
  // phase: manual 'v', breakaway, direction detection and crawl run in IDLE (until 2026-12-06 they
  // were not covered). Not checked: the pending debounce is dropped, no stale start.
  if (supplyLost()) {
    if (g_phase != FAULT) enterFault("FAULT: supply lost");
    else if (!g_coastBraked) { speedctl::stop(); g_coastBraked = true; logger::fail("FAULT: supply lost"); }
  }
  if (g_phase != FAULT) {
    if ((g_phase != IDLE && g_phase != TARE) || speedctl::driving()) checkFaults();
    else g_faultSinceMs = 0;
  }
  // Every drive, the manual one (IDLE) too; already debounced by its blocks (2026-12-03).
  if (g_phase != FAULT && live::armOnStop()) {
    static char why[80];
    snprintf(why, sizeof(why), "FAULT: load arm on its stop (cell/motor %.2f, cell %.0f %%)", live::spin().ratio, live::spin().peakPct);
    enterFault(why);
  }

  liftService();

  switch (g_phase) {
    case IDLE:
      break;

    case FAULT:
      // Holds until the drum stands still; then back to IDLE by itself. A latching
      // fault that someone must acknowledge was only a nuisance at the stand (2026-11-23).
      // While the drum is still turning, it stays and remains visible.
      if (revsrc::standing()) {
        if (g_faultStandstillMs == 0) g_faultStandstillMs = millis();
        else if (millis() - g_faultStandstillMs >= FAULT_CLEAR_STILL_MS) {
          g_faultReason = "";
          g_faultSinceMs = 0;
          g_faultStandstillMs = 0;
          g_phase = IDLE;
          logger::note("");
        }
      } else {
        g_faultStandstillMs = 0;
      }
      break;

    case TARE:
      if (!torque::tareBusy()) {
        logger::note("Static tare set");
        g_phase = IDLE;
      }
      break;

    case SPINUP:
      if (g_stage != ST_NONE) break;   // the lift first
      if (fabsf(revsrc::kmh() - speedctl::rampKmh()) < SPEED_TOLERANCE_KMH) {
        calc::settleBegin(g_settle, millis());
        g_phase = SETTLE;
      } else if (calc::spinupGiveUp(g_settle, settleCfg(), millis())) {
        // The drum does not follow the ramp (target out of reach): measure anyway, the
        // points are judged by net dv/dt (calc/settle.h).
        logger::note("Settling: target not reached, point judged by dv/dt");
        enterPoint(false);
      }
      break;

    case SETTLE: {
      // Let it settle after the plateau change: residual acceleration of the flywheel
      // mass and oscillations of the weighing part decay here. Done not by the clock but
      // when the drum has been at the TARGET (ramp at the target too) for SETTLE_STEADY_MS,
      // with |net dv/dt| < SETTLE_DVDT_KMH_S over that window, at least SETTLE_MS after the change; SETTLE_MAX_MS from the ramp reaching the target,
      // SETTLE_GIVEUP_MS absolute. Decision and the lessons behind it: calc/settle.h
      // (host tests test_settle_*).
      const calc::SettleOut o = calc::settleStep(g_settle, settleCfg(), millis(), revsrc::kmh(),
                                                 speedctl::rampKmh(), speedctl::targetKmh());
      if (o == calc::SETTLE_POINT || o == calc::SETTLE_POINT_UNSTEADY) {
        if (o == calc::SETTLE_POINT_UNSTEADY) logger::note("Settling: target not reached, point judged by dv/dt");
        enterPoint(o == calc::SETTLE_POINT);
      } else if (o == calc::SETTLE_RESPIN) {
        g_phase = SPINUP;   // drifted off the ramp again
      }
      break;
    }

    case POINT: {
      g_rs.tick();
      if (revDone) {
        g_rs.rev();
        g_revs++;
        if (g_revs >= AVG_REVS_PER_POINT) { finishPoint(); break; }
      }
      // A point that never ends (2026-11-30: no revolutions counted, the run hung): stop with
      // the reason instead of waiting for ever. Expected time from the plateau speed.
      const float vMs = g_seq[g_plateau] * KMH_TO_MS;
      const float expS = vMs > 0.0f ? AVG_REVS_PER_POINT * settings::drumCircumferenceM() / vMs : 0.0f;
      if (expS > 0.0f && millis() - g_pointMs > static_cast<uint32_t>(expS * POINT_TIMEOUT_FACTOR * 1000.0f) + POINT_TIMEOUT_MARGIN_MS) {
        static char why[80];
        snprintf(why, sizeof(why), "Point timed out: %u of %u revolutions in %lu s", static_cast<unsigned>(g_revs),
                 static_cast<unsigned>(AVG_REVS_PER_POINT), static_cast<unsigned long>((millis() - g_pointMs) / 1000));
        logger::fail(why);
        g_stopWhy = why;
        stopRun();
      }
      break;
    }

    case HOLD:
      break;   // driving, shutdown criteria run above

    case COAST:
      if (revsrc::standing()) {
        logger::note("Drum still");
        g_phase = IDLE;
      }
      break;

    case WIZ_SPINUP:
      if (g_stage != ST_NONE) break;   // the lift first: up, drum to LIFT_LOWER_KMH, wheel down
      // With the wheel resting to WIZ_KMH, then 3 s steady -> lifting allowed.
      if (fabsf(revsrc::kmh() - WIZ_KMH) < WIZ_TOL_KMH) {
        if (g_wizSteadyMs == 0) g_wizSteadyMs = millis();
        // ... and only once the circumference from this drive is known: the spin-down needs J_wheel.
        else if (millis() - g_wizSteadyMs > WIZ_STEADY_MS && speed::wheelRevPerSec() > WIZ_WHEEL_MIN_RPS &&
                 !isnan(wheel::circumferenceM())) {
          // Remember the circumference from THIS drive: the window (WHEEL_CIRC_WINDOW_REVS, at
          // 40 km/h 1.4 s) lies entirely within the WIZ_STEADY_MS of steady driving. J_wheel in the spin-down uses it.
          settings::setWheelCircM(wheel::circumferenceM());
          g_wizRatioRef = speed::wheelRevPerSec() / revsrc::revPerSec();
          g_wizSlipMs = 0;
          g_phase = WIZ_LIFT;
          if (settings::liftOn()) lift::raise();
          logger::note(settings::liftOn() ? "Lifting wheel" : "Lift wheel now");
        }
      } else {
        g_wizSteadyMs = 0;
      }
      break;

    case WIZ_LIFT: {
      // With the lift: only once it is up (travel time and buffer). It is slower than a hand, the
      // tire may still brush the drum on the way (builder 2026-12-08): the spin-down and the idle
      // loss begin only after the whole move, from a wheel that has run free since.
      if (settings::liftOn()) {
        if (lift::pos() == lift::HALTED) { liftFail("Lift stopped"); break; }
        if (!lift::isUp()) { g_wizSlipMs = 0; break; }
        if (lift::sinceDoneMs() > LIFT_FREE_TIMEOUT_MS) { liftFail("Wheel not lifted: still at drum speed"); break; }
      }
      // Wheel turns slower than it would via the drum -> lifted.
      const float ratio = (revsrc::revPerSec() > WIZ_DRUM_MIN_RPS)
          ? speed::wheelRevPerSec() / revsrc::revPerSec() / g_wizRatioRef : 1.0f;
      if (ratio < WIZ_SLIP_RATIO) {
        if (g_wizSlipMs == 0) g_wizSlipMs = millis();
        else if (millis() - g_wizSlipMs > WIZ_LIFT_CONFIRM_MS) {
          logger::note("Wheel lifted: spin-down and idle loss running");
          wheel::spindownBegin();
          if (g_wizOnPoint || g_wizOnDone) {
            // Guided run: points and end to run.cpp, HOLD at the end instead of coasting.
            float kmh[PLATEAU_MAX];
            uint8_t n = g_wizKmhN;
            for (uint8_t i = 0; i < n; i++) kmh[i] = g_wizKmh[i];
            if (!n) { n = settings::plateauCount(); for (uint8_t i = 0; i < n; i++) kmh[i] = settings::plateauKmh(i); }
            if (!startSequence(RUN_BASELINE, kmh, n, RUN_BASELINE_POINTS, false, g_wizOnPoint, g_wizOnDone)) {
              g_wizardAborted = true;
              stopRun();
            }
          } else {
            startRun(RUN_BASELINE);     // idle-loss run, ramp to the first plateau
          }
        }
      } else {
        g_wizSlipMs = 0;
      }
      break;
    }
  }
  // Phase observer: braking to rest and the wizard spin-up as machine-time samples.
  if (g_phase != g_obsPhase) {
    const uint32_t now = millis();
    const float s = (now - g_obsMs) / 1000.0f;
    if (g_obsPhase == COAST && g_phase == IDLE && g_obsKmh > RT_STOP_MIN_KMH && g_coastBraked) calc::timeAdd(g_times, calc::TK_STOP, s / g_obsKmh);
    if (g_obsPhase == WIZ_SPINUP && g_phase == WIZ_LIFT) calc::timeAdd(g_times, calc::TK_WIZUP, s);
    g_obsPhase = g_phase; g_obsMs = now; g_obsKmh = revsrc::kmh();
  }
}

calc::RunTimes& runTimes() { return g_times; }
void runTimesReset() { g_times = calc::RunTimes(); }
uint32_t plateauChangeMs() { return g_transMs; }

Phase phase() { return g_phase; }
RunMode runMode() { return g_run; }

namespace { const char* runName() { return g_run == RUN_MEASURE ? "measure" : g_run == RUN_BASELINE ? "baseline" : "none"; } }

const char* name() {
  switch (g_phase) {
    case IDLE:   return "IDLE";
    case TARE:   return "TARE";
    case SPINUP: return "SPINUP";
    case SETTLE: return "SETTLE";
    case POINT:  return "POINT";
    case COAST:  return "COAST";
    case WIZ_SPINUP: return "WIZ_SPINUP";
    case WIZ_LIFT:   return "WIZ_LIFT";
    case HOLD:   return "HOLD";
    case FAULT:  return "FAULT";
  }
  return "?";
}

void startBaseline() { startRun(RUN_BASELINE); }

bool startSequence(RunMode mode, const float* kmh, uint8_t n, uint8_t pointsPer,
                   bool coastAtEnd, PointFn onPoint, SeqDoneFn onDone) {
  // COAST too (builder 2026-12-12): a drive that follows a run-down picks the drum up where it is,
  // no braking to rest first (speedctl: flying start, or a descent to the target).
  if (g_phase != IDLE && g_phase != WIZ_LIFT && g_phase != HOLD && g_phase != COAST) {
    logger::fail("Start refused: not IDLE");
    return false;
  }
  if (mode == RUN_MEASURE && isnan(g_loadN)) {
    logger::fail("Start refused: wheel load not set (command 'l<N>')");
    return false;
  }
  if (n == 0 || n > SEQ_MAX) {
    logger::fail("Start refused: no measurement speeds (command 'h<kmh>')");
    return false;
  }
  for (uint8_t i = 0; i < n; i++) g_seq[i] = kmh[i];
  g_seqN = n;
  g_pointsPer = pointsPer ? pointsPer : 1;
  g_coastAtEnd = coastAtEnd;
  g_onPoint = onPoint;
  g_onDone = onDone;
  g_run = mode;
  g_fit = Fit();
  logger::note(mode == RUN_BASELINE ? "Idle loss — wheel lifted"
                                    : "Measurement run");
  // Where the speed comes from is logged ONCE per run — not per point.
  if (!revsrc::angleReference())
    logger::note("Speed source: controller (ERPM/pole pairs). Revolutions CALCULATED, no angle reference.");
  gotoPlateau(0);
  return g_phase == SPINUP;
}

bool liftStaging() { return g_stage != ST_NONE; }

bool startHold(float kmh) {
  if (g_phase != IDLE && g_phase != HOLD && g_phase != COAST) {   // COAST: flying start, as startSequence
    logger::fail("Start refused: not IDLE");
    return false;
  }
  if (liftGate(W_DOWN, R_HOLD, kmh)) { g_phase = HOLD; return true; }   // the wheel rolls in a hold (warm-up, AirSpy, valve)
  if (!speedctl::setTargetKmh(kmh)) { logger::fail(speedctl::lastRefusal()); return false; }
  g_phase = HOLD;
  return true;
}

// Arming keeps the pressure and circumference reference of the run (2026-11-29): a step
// repeated after a FAULT must not take the already dropped pressure as its new reference and
// so grant another TIRE_DROP_BAR. Only a new run (tireWatchNewRun) starts from scratch.
bool g_tireNewRun = true;
void tireWatch(bool on) {
  if (on && !g_tireOn) {
    const float rb = g_tire.refBar, rc = g_tire.refCirc;
    calc::tireArm(g_tire, millis(), wheel::revCount());
    if (!g_tireNewRun) { g_tire.refBar = rb; g_tire.refCirc = rc; }
    g_tireNewRun = false;
  }
  g_tireOn = on;
}
void tireWatchNewRun() { g_tireNewRun = true; }

void startWizard(PointFn onPoint, SeqDoneFn onDone, const float* kmh, uint8_t n) {
  g_wizOnPoint = onPoint; g_wizOnDone = onDone;
  g_wizKmhN = 0;
  for (uint8_t i = 0; kmh && i < n && i < PLATEAU_MAX; i++) g_wizKmh[g_wizKmhN++] = kmh[i];
  if (g_phase != IDLE) { logger::fail("Start refused: not IDLE"); return; }
  // The circumference is only measured during spin-up (WIZ_SPINUP); here only require
  // the mass or a measured J. Until 2026-11-25 the start refused without a stored circumference.
  if (!wheel::jWheelMeasured() && isnan(settings::wheelMassKg())) {
    logger::fail("Start refused: wheel mass missing"); return;
  }
  if (settings::plateauCount() == 0) { logger::fail("Start refused: no measurement speeds"); return; }
  g_stage = ST_NONE;
  const bool gated = liftGate(W_DOWN, R_WIZARD, WIZ_KMH);
  if (!gated && !speedctl::setTargetKmh(WIZ_KMH)) { logger::fail(speedctl::lastRefusal()); return; }
  g_wizard = true;
  g_wizardDone = false;
  g_wizardAborted = false;
  g_wizSteadyMs = 0;
  g_phase = WIZ_SPINUP;
  logger::note("Wizard: drum spinning up, wheel stays down");
}

uint8_t wizardStep() {
  if (!g_wizard) return WS_OFF;
  if (g_wizardAborted) return WS_ABORTED;
  if (g_phase == WIZ_SPINUP) return WS_SPINUP;
  if (g_phase == WIZ_LIFT) return WS_LIFT;
  if (g_wizardDone && !wheel::spindownActive()) return WS_DONE;
  return WS_COAST;
}

void wizardAck() { g_wizard = false; g_wizardDone = false; g_wizardAborted = false; g_wizOnPoint = nullptr; g_wizOnDone = nullptr; }
void startMeasure()  { startRun(RUN_MEASURE); }

void startTare() {
  if (g_phase != IDLE) { logger::fail("Tare only at standstill"); return; }
  if (!revsrc::standing()) { logger::fail("Tare only at standstill"); return; }   // NAN: nobody measured it
  torque::tareBegin();
  g_phase = TARE;
}

bool unattended() {
  return run::busy() || bleedtest::phase() != bleedtest::IDLE || g_phase == SPINUP || g_phase == SETTLE || g_phase == POINT;
}
bool operatorGone() { return !webui::linkAlive() && !unattended(); }
const char* stopWhy() { const char* w = g_stopWhy; g_stopWhy = nullptr; return w; }

void stopRun() {
  speedctl::stop();
  g_coastBraked = true;
  g_run = RUN_NONE;
  if (g_wizard && !g_wizardDone) g_wizardAborted = true;
  if (g_phase != FAULT) g_phase = COAST;
  endSequence(false);
}

void coastRun() {
  speedctl::coast();
  g_coastBraked = false;
  g_run = RUN_NONE;
  if (g_wizard && !g_wizardDone) g_wizardAborted = true;
  if (g_phase != FAULT) g_phase = COAST;
  endSequence(false);
}

void clearFault() {
  if (g_phase != FAULT) return;
  if (!revsrc::standing()) {   // NAN: a standstill nobody measured is not declared (docs/07-safety.md §4)
    logger::fail("Acknowledge only at standstill");
    return;
  }
  g_faultReason = "";
  g_faultSinceMs = 0;
  g_phase = IDLE;
  logger::note("Fault acknowledged");
}

void setLoadN(float n) { g_loadN = n; settings::setLoadN(n); }
float loadN() { return g_loadN; }

uint8_t plateauIndex() { return g_plateau; }
uint8_t pointIndex() { return g_k; }
uint8_t seqLength() { return g_seqN; }
uint8_t pointsPerPlateau() { return g_pointsPer; }
uint32_t settleElapsedMs() { return g_phase == SETTLE ? millis() - g_settle.startMs : 0; }
uint8_t revsInPoint() { return g_revs; }
const char* faultReason() { return g_faultReason; }

}  // namespace state
