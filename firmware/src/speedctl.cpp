#include "speedctl.h"
#include "rawlog.h"
#include "calc/coastfit.h"
#include "speed.h"
#include "calc/start.h"
#include "calc/speedloop.h"
#include "config.h"
#include "settings.h"
#include "vesc/vesc.h"
#include "revsrc.h"
#include "drivespeed.h"
#include "brake.h"
#include "logger.h"
#include "calc/loss.h"
#include "torque.h"
#include "tune.h"
#include "wheel.h"
#include "state.h"

namespace speedctl {
namespace {

float    g_target = 0.0f;   // requested km/h
float    g_duty   = 0.0f;   // breakaway measurement: its rising duty (the drive's is in g_loop)
// The loop proper (calc/speedloop.h): reference, clamp, feed-forward, PI-D.
calc::SpeedLoop g_loop;
bool     g_run    = false;
bool     g_fresh  = true;   // preset from the actual speed on the next pass
float         g_markOfs = 0.0f;     // drum marks minus controller speed at steady speed, km/h
uint32_t g_lastMs = 0;
const char* g_refusal = "";
bool     g_learn  = false;  // direction is being learned right now
uint32_t g_learnStart = 0;
bool     g_brk    = false;  // breakaway measurement running
// Crawl (2026-11-27): slow turning in either direction for zero and load readings
bool     g_crawl = false, g_crawlFrozen = false;
int8_t   g_crawlDir = 1;
float    g_crawlKmh = 0.0f, g_crawlDuty = 0.0f, g_crawlTrim = 0.0f;
const char* g_crawlWhy = "";
bool     g_dirDet = false;  // direction detection running (on top of g_brk)
float    g_dirBase = NAN, g_dirDelta = NAN;
int      g_dirRes = -2;
float    g_brkDuty = 0.0f;  // result: duty cycle at breakaway
float    g_brkAmps = 0.0f;
bool     g_motorOpen = false;   // finding "no motor on the controller", latching
float    g_out = 0.0f;          // last output sent (I + P + D)
calc::StillTimer g_still;       // driven, but the drum stands
uint32_t g_stillMs = 0;
bool     g_coasting = false;    // descent: released, the drum coasts down to the setpoint
bool     g_descBrake = false;   // descent: the relays are braking right now (config.h DESCENT IN THE RUN)
bool     g_descDone  = false;   // already braked for this setpoint: never twice
float    g_descFrom  = NAN;     // actual speed when braking started, for the console
bool     g_stopping = false;    // STOP running: brake to standstill, then release
uint32_t g_offSince = 0;        // ramp arrived, drum off the target since (config.h SPEEDCTL_OFF_TARGET_*)
bool     g_offTold = false;     // ... and said so for this target

// Braking (config.h BRAKE_*): above BRAKE_MAX_KMH only release and let it coast --
// entering braking from high speed feeds into the bus for milliseconds, and the
// power supply absorbs nothing (fault 1 at 56...59 km/h, 2026-11-23).
// Below that 20 A braking current; that is above the short-circuit current, so the
// controller ends up in a short and nothing goes into the bus. Duty cycle 0 does
// NOT short directly in FOC (PI ramp with regeneration), docs/07-safety.md §3.2d.
// After a controller fault do not re-apply for BRAKE_FAULT_HOLD_MS: that was the
// tack-tack-tack -- every restart at almost the same speed failed again.
// Only for the STOP (command s, FAULT, run finished): with RELAY_BRAKE_WIRED the
// relay brake, at any speed (decision 2026-11-25, config.h). The controller path
// below only applies without relays. A descent during a run never brakes, it coasts.
void applyBrake(float actualKmh) {
  if (brake::active()) { vesc::release(); return; }          // relays brake, controller stays released
  if (brake::available()) {
    brake::engage();                                          // disables the driver, the relays drop RELAY_DRIVER_OFF_MS later (N2)
    return;
  }
  if (actualKmh > BRAKE_MAX_KMH ||
      vesc::values().fault != 0 || vesc::lastFaultAgeMs() < BRAKE_FAULT_HOLD_MS) {
    vesc::release();
    return;
  }
  vesc::setBrakeCurrent(VESC_BRAKE_CURRENT_STOP);
}
uint32_t g_openSince = 0;

// Mechanical drum speed from the controller speed. Signed:
// in the measuring direction ERPM is negative (VESC_DIRECTION_SIGN).
// NAN without a connection: otherwise the last value stays, and after a
// controller crash (docs/07-safety.md §4) the stand showed a spinning drum that
// had long stopped -- or the other way round. The control loop checks connected()
// itself before reading here.
float rpmSigned() { return drivespeed::rpm(); }

// km/h in the measuring direction, i.e. positive when the drum turns the right way.
float kmhSigned() { return drivespeed::kmh(); }

float rpmFromKmh(float kmh) { return revPerSecFromKmh(kmh) * 60.0f; }

// Every release the control makes ON ITS OWN is reported: on the console and via
// logger::lastNote() in the UI. Before, this happened silently, and two aborted
// starts on 2026-11-23 could not be explained.
void dropout(const char* why) {
  g_run = false;
  g_coasting = false;
  g_target = g_duty = g_out = 0.0f; g_loop.ramp = g_loop.out = 0.0f;
  g_fresh = true;
  vesc::release();
  g_refusal = why;
  logger::fail(why);
}
// At standstill without a setpoint the finding expires by itself, together with the message.
void clearMotorOpenIfStopped() {
  if (g_motorOpen && !g_run && fabsf(rpmSigned()) < STANDSTILL_RPM) {
    g_motorOpen = false;
    logger::note("");
  }
}

// No-load speed at full duty and the CURRENT bus voltage.
//
// Including the voltage is not polish: on 2026-11-17 the power supply sagged under
// load from 40.0 to 33.8 V, and a clamp computed for 40 V then left the run-up
// stuck at 94 km/h.
// The wheel turns (its sensor pulses): for the inertia the loop accelerates, taken as down.
}  // namespace
bool wheelTurning() { return speed::channel(speed::CH_WHEEL).sinceMs < SPEED_STOP_US / 1000UL; }
// The wheel rolls on the drum: it turns, and its surface goes at the drum's speed. A lifted wheel
// still spinning down does not (2026-12-08 review: its J would come off the learned drum J).
bool wheelOnDrum() {
  const float uw = settings::wheelCircM(), wr = speed::wheelRevPerSec(), dr = revsrc::revPerSec();
  if (!wheelTurning() || !(uw > 0.0f) || !(wr > 0.0f) || !(fabsf(dr) > 0.0f)) return false;
  return fabsf(wr * uw / (fabsf(dr) * settings::drumCircumferenceM()) - 1.0f) < WHEEL_ON_DRUM_TOL_REL;
}
namespace {
// The wheel's inertia seen from the drum (circumference ratio squared) -- measured, else estimated
// (wheel.h); NAN without.
float wheelJAtDrumKgm2() {
  float jw = settings::wheelJKgm2();
  if (isnan(jw)) jw = wheel::jWheelKgm2();
  const float uw = settings::wheelCircM(), r = settings::drumCircumferenceM() / uw;
  return isnan(jw) || !(uw > 0.0f) ? NAN : jw * r * r;
}
// Inertia the drive accelerates: drum and rotor (learned, settings::drumJKgm2), plus the wheel while
// it turns with the drum.
float jEffKgm2() {
  const float jw = wheelTurning() ? wheelJAtDrumKgm2() : 0.0f;
  return settings::drumJKgm2() + (isnan(jw) ? 0.0f : jw);
}

float noLoadRpm() {
  const float v = vesc::values().vIn;
  return MOTOR_NO_LOAD_RPM_PER_V * (v > NOLOAD_VIN_FLOOR_V ? v : NOLOAD_VIN_FLOOR_V);
}

// Constants and tuned values of the loop, read each round (tune.h can change between rounds).
calc::SpeedCfg loopCfg() {
  calc::SpeedCfg c;
  c.ki = tune::v(tune::KI); c.kpp = tune::v(tune::KPP); c.jerk = tune::v(tune::JERK);
  c.amax = tune::v(tune::AMAX); c.ftgt = tune::v(tune::FTGT); c.loadFf = tune::v(tune::LFF); c.aup = tune::v(tune::AUP);
  c.adown = tune::v(tune::ADOWN); c.lead = tune::v(tune::LEAD);
  c.noLoadRpmPerV = MOTOR_NO_LOAD_RPM_PER_V; c.vinFloorV = NOLOAD_VIN_FLOOR_V;
  c.rpmPerKmh = rpmFromKmh(1.0f);
  c.drumRadiusM = settings::drumCircumferenceM() / (2.0f * PI_F); c.jEffKgm2 = jEffKgm2();
  c.rEffOhm = SPEEDCTL_R_EFF_OHM; c.loadTauS = SPEEDCTL_LOAD_TAU_S; c.dvdtMinKmh = SPEEDCTL_DVDT_MIN_KMH; c.jFitHoldS = SPEEDCTL_J_FIT_HOLD_S; c.jFitAvgS = SPEEDCTL_J_FIT_AVG_S; c.jFitMinKmh = SPEEDCTL_J_FIT_MIN_KMH; c.ktNmPerA = MOTOR_KT_NM_PER_A; c.armM = settings::torqueArmM();
  c.clampFactor = SPEEDCTL_CLAMP_FACTOR; c.clampOffset = SPEEDCTL_CLAMP_OFFSET; c.startDuty = SPEEDCTL_START_DUTY;
  c.maxDuty = VESC_MAX_DUTY;
  c.upPerS = SPEEDCTL_DUTY_UP_PER_S; c.downPerS = SPEEDCTL_DUTY_DOWN_PER_S;
  c.standstillKmh = STANDSTILL_KMH;
  c.forceN = SPEEDCTL_ACCEL_FORCE_N; c.preloadN = CELL_PRELOAD_N;
  c.vinSoftV = SPEEDCTL_ACCEL_VIN_SOFT_V; c.vinHoldV = SPEEDCTL_ACCEL_VIN_HOLD_V;
  return c;
}

}  // namespace

void finishDirection();   // below, at the breakaway functions

void begin() {
  g_target = g_duty = 0.0f; g_loop.ramp = g_loop.out = 0.0f;
  g_run = false;
  g_fresh = true;
  g_lastMs = millis();
  g_refusal = "";
  g_motorOpen = false;
  g_openSince = 0;
}

// Coast-down time from vFrom to vTo [km/h] from the loss model: no-load (stored, otherwise
// DRUM_LOSS_*) and wheel, midpoint rule. Only for the decision "is braking worth it".
float coastTimeS(float vFrom, float vTo) {
  const bool base = settings::haveBaseline();
  float a0, b0;   // measured baseline, else learned from coast-downs, else DRUM_LOSS_* of drum 1.x
  if (base) { a0 = settings::baselineA0(); b0 = settings::baselineB0(); }
  else settings::idleLossFallback(a0, b0);
  const float r  = settings::drumRadiusM();
  const float uW = settings::wheelCircM();
  const float dv = (vFrom - vTo) / DESCENT_COAST_STEPS;
  float t = 0.0f;
  for (int i = 0; i < DESCENT_COAST_STEPS; i++) {
    const float w = (vFrom - (i + 0.5f) * dv) * KMH_TO_MS / r;
    const float m = calc::lossNm(w, r, a0, b0, true, settings::wheelA1(), settings::wheelB1(),
                                 settings::haveWheelModel(), uW);
    if (!(m > 0.0f)) return INFINITY;
    const float aKmhS = m / settings::drumJKgm2() * r * MS_TO_KMH;
    t += dv / aKmhS;
  }
  return t;
}

// Drum speed that can be trusted: the marks, otherwise the controller. The controller
// does not see the drum while the relays short the motor, and after they pull in its
// speed lags behind -- on 2026-11-25 it read 63 instead of 82 km/h 0.4 s after the
// release, the control picked up there, regenerated (45.3 V) and threw overvoltage
// on the next release (fault 1, 46.9 V).
float drumKmh() { return revsrc::angleReference() ? revsrc::kmh() : kmhSigned(); }

// Lead for the release: deceleration times latency plus the intended coast-down.
float descentLeadKmh() {
  const float d = revsrc::dvdtKmhS();
  const float decel = (!isnan(d) && -d > DESCENT_BRAKE_DECEL_KMH_S) ? -d : DESCENT_BRAKE_DECEL_KMH_S;
  return decel * DESCENT_RELEASE_LATENCY_S + DESCENT_COAST_REMAIN_KMH;
}

// No drive starts while a FAULT stands (docs/07-safety.md §4): it clears itself at standstill.
// Until 2026-12-06 'v' was accepted in FAULT, the stop became a descent and drove again.
bool faultBlocks() {
  if (state::phase() != state::FAULT) return false;
  g_refusal = "Fault active";
  return true;
}

bool setTargetKmh(float kmh) {
  if (kmh > 0.0f && faultBlocks()) return false;
  // New target while the relays brake in a descent: only update the target, the
  // loop releases as soon as it is reached (if it lies above the actual: at once).
  if (g_descBrake && kmh > 0.0f && kmh <= V_MAX_KMH) { g_refusal = ""; g_target = kmh; g_descDone = true; return true; }
  g_refusal = "";
  g_motorOpen = false;
  g_openSince = 0;
  g_coasting = false;
  g_stopping = false;
  g_descDone = false;
  g_offSince = 0; g_offTold = false;

  if (kmh <= 0.0f) { coast(); return true; }
  if (kmh > V_MAX_KMH) {
    g_refusal = "Above V_MAX_KMH (docs/07-safety.md §5)";
    return false;
  }

  // The relays brake (STOP, or a STOP during a descent), then a new target (builder 2026-12-03): no waiting for standstill,
  // it becomes a descent -- the relays let go at the target (at once if it lies above), then the
  // drive picks up from the turning drum.
  if (brake::active() && kmhSigned() >= -STANDSTILL_KMH) {   // g_stopping is already cleared above
    g_descBrake = true; g_descDone = true; g_descFrom = revsrc::kmh();
    g_target = kmh; g_run = true; g_fresh = true;
    return true;
  }
  // Relay brake: shorted, nothing drives, and freshly closed contacts bounce.
  if (brake::active()) { g_refusal = "Relay brake active"; return false; }
  brake::wake();   // idle drop: pull in now; serviceDrive() keeps the controller released until they settle

  // Reversing direction while running is a brake command (docs/07-safety.md §3.3).
  if (kmhSigned() < -STANDSTILL_KMH) {
    g_refusal = "Drum turning backwards";
    return false;
  }

  if (!g_run) g_fresh = true;   // starting: preset the output from the actual speed
  g_target = kmh;
  g_run    = true;
  return true;
}

// ---- service() and its parts (split 2026-12-06 without a change in behaviour) ----
namespace {

// Learning the sign: measure sign-free -- which sign does the controller speed have when the
// human turns in the measuring direction? That is exactly directionSign().
void serviceLearn(uint32_t now) {
  const float raw = kmhFromRevPerSec(rpmSigned() / 60.0f);
  if (fabsf(raw) >= SPEEDCTL_LEARN_MIN_KMH) {
    const int8_t sign = (raw > 0.0f) ? 1 : -1;
    g_learn = false;
    g_refusal = settings::setDirectionSign(sign)
                  ? "" : "Sign not saved";
    return;
  }
  if (now - g_learnStart > SPEEDCTL_LEARN_TIMEOUT_MS) {
    g_learn = false;
    g_refusal = "No rotation, learning aborted";
  }
}

// N2 for the slow drives (crawl, breakaway): relays dropped by someone else -> no output into
// shorted phases, the slow drive ends (2026-12-06).
void endSlowDriveOnRelays() {
  if (g_dirDet) { g_dirDet = false; g_dirRes = 0; }
  if (g_crawl) g_crawlWhy = "relay brake active";
  coast();
  g_refusal = "Relay brake active";
}

void serviceCrawl(float dt) {
  if (!vesc::connected()) { g_crawl = false; g_crawlWhy = "no controller data"; coast(); return; }
  const float v = kmhSigned() * g_crawlDir;      // positive = in the wanted direction
  if (v < -STANDSTILL_KMH) { g_crawl = false; g_crawlWhy = "drum turns the wrong way"; coast(); return; }
  if (v > CRAWL_MAX_FACTOR * g_crawlKmh) { g_crawl = false; g_crawlWhy = "drum too fast"; coast(); return; }
  // Feed-forward from the no-load characteristic plus a slow trim, the duty ramped towards it.
  if (!g_crawlFrozen && v > STANDSTILL_KMH) g_crawlTrim += CRAWL_TRIM_PER_KMH_S * (g_crawlKmh - v) * dt;
  const float want = rpmFromKmh(g_crawlKmh) / noLoadRpm() + g_crawlTrim;
  if (!g_crawlFrozen) {
    const float step = CRAWL_RAMP_PER_S * dt;
    g_crawlDuty += (want > g_crawlDuty + step) ? step : (want < g_crawlDuty - step ? -step : want - g_crawlDuty);
  }
  if (g_crawlDuty < 0.0f) g_crawlDuty = 0.0f;
  if (g_crawlDuty > CRAWL_DUTY_MAX) { g_crawl = false; g_crawlWhy = "duty limit reached"; coast(); return; }
  vesc::setDuty(g_crawlDuty * settings::directionSign() * g_crawlDir);
}

void serviceBreakaway(float dt) {
  if (!vesc::connected()) { g_brk = false; dropout("Abort: no controller data"); return; }
  const float actualKmh = kmhSigned();
  // Direction detection: the cell change against the start, judged at breakaway --
  // or already as soon as it exceeds the threshold (the drum need not move at all).
  if (g_dirDet) {
    const float f = torque::newtons();
    if (!isnan(f) && !isnan(g_dirBase)) g_dirDelta = f - g_dirBase;
  }
  const bool dirEnough = g_dirDet && !isnan(g_dirDelta) && fabsf(g_dirDelta) >= DIRDETECT_MIN_N;
  if (fabsf(actualKmh) >= BREAKAWAY_DETECT_KMH || dirEnough) {
    g_brkDuty = g_duty;
    g_brkAmps = vesc::values().currentMotor;
    g_brk = false;
    coast();
    if (g_dirDet) finishDirection();
    return;
  }
  g_duty += BREAKAWAY_RATE_PER_S * dt;
  if (g_duty > BREAKAWAY_DUTY_MAX) {
    g_brk = false;
    g_brkDuty = 0.0f;          // no breakaway -- no invented number
    g_brkAmps = vesc::values().currentMotor;
    coast();
    g_refusal = "No breakaway up to limit";
    if (g_dirDet) finishDirection();
    return;
  }
  vesc::setDuty(g_duty * settings::directionSign());
}

// STOP: track the brake with speed, release at standstill.
void serviceStop() {
  const float v = fabsf(kmhSigned());
  if (brake::active()) { vesc::release(); return; }        // relays brake down to standstill
  if (isnan(v) || v < STANDSTILL_KMH) { g_stopping = false; vesc::release(); }
  else                                { applyBrake(v); }
}

// Controller speed corrected by the learned difference to the drum marks (config.h SPEEDCTL_MARK_*).
// Both above the mark dv/dt floor, and not apart by more than the offset may be: starting, the marks
// still read 0 at 2.75 km/h with a mark dv/dt of 0, the offset ran to -0.5 in the first seconds, and
// the drum went 0.5 km/h over the target until it was unlearned (2026-12-07 live, every run-up from
// standstill; taken for a wrong inertia at first).
void learnMarkOffset(bool afterRelay, float dt) {
  const float vc = kmhSigned(), vm = revsrc::angleReference() ? revsrc::kmh() : NAN, d = revsrc::dvdtKmhS();
  if (!afterRelay && !isnan(vm) && !isnan(vc) && vc >= SPEEDCTL_DVDT_MIN_KMH && vm >= SPEEDCTL_DVDT_MIN_KMH
      && fabsf(vm - vc) <= 2.0f * SPEEDCTL_MARK_OFS_MAX_KMH && !isnan(d) && fabsf(d) < SPEEDCTL_MARK_LEARN_DVDT) {
    g_markOfs += (vm - vc - g_markOfs) * fminf(1.0f, dt / SPEEDCTL_MARK_TAU_S);
    g_markOfs = fmaxf(-SPEEDCTL_MARK_OFS_MAX_KMH, fminf(SPEEDCTL_MARK_OFS_MAX_KMH, g_markOfs));
  }
}

// Descent: relays brake ONCE, release ONCE, coast the rest (config.h DESCENT IN THE RUN).
// Speed here ONLY from the drum marks: the controller does not see the shorted
// motor and reports 0 -- that was the chopping of 2026-11-25.
void serviceDescentBrake() {
  vesc::release(); g_out = 0.0f;
  const float v = revsrc::angleReference() ? revsrc::kmh() : NAN;
  const float lead = descentLeadKmh();
  if (!brake::active() || isnan(v) || v <= g_target + lead) {
    brake::releaseEarly();
    g_descBrake = false;
    Serial.printf("# Descent: released at %.1f km/h (target %.1f, lead %.1f, braked from %.1f)\n",
                  v, g_target, lead, g_descFrom);
  }
}

// Slowing down: coast, the controller never brakes (config.h SPEEDCTL_COAST_*). Decides once per
// target whether a relay descent is worth it. True while it coasts (no output this round).
bool serviceCoasting(float actualKmh, float coastKmh, bool afterRelay) {
  if (coastKmh > g_target + SPEEDCTL_COAST_ABOVE_KMH) g_coasting = true;
  if (!g_coasting) return false;
  // Keep coasting while the target is not reached OR the controller speed does not
  // yet match the drum -- otherwise the control picks up too low and brakes.
  const bool synced = !afterRelay || fabsf(actualKmh - coastKmh) < DESCENT_SYNC_TOL_KMH;
  if (coastKmh > g_target + SPEEDCTL_COAST_UNTIL_KMH || !synced) {
    vesc::release();
    g_out = 0.0f;
    const float v = revsrc::kmh();
    if (!g_descDone && brake::available() && !brake::active() && revsrc::angleReference() &&
        v > g_target + descentLeadKmh() + SPEEDCTL_COAST_UNTIL_KMH) {
      const float tc = coastTimeS(v, g_target + SPEEDCTL_COAST_UNTIL_KMH);
      g_descDone = true;                 // decided is decided: never a second time
      if (tc >= DESCENT_MIN_COAST_S) {
        brake::engage();                 // releases the controller (N2), the relays drop after RELAY_DRIVER_OFF_MS
        g_descBrake = true; g_descFrom = v;
        Serial.printf("# Descent: braking from %.1f km/h to %.1f (coast-down would be %.0f s)\n", v, g_target, tc);
      } else {
        Serial.printf("# Descent: coasting only %.1f -> %.1f km/h (%.1f s)\n", v, g_target, tc);
      }
    }
    return true;
  }
  g_coasting = false;
  g_fresh = true;              // pick up again at the setpoint
  return false;
}

// Pick up where the drum is turning. See rule 1 in speedctl.h.
// A run-up measured the inertia (calc/speedloop.h JFit): the drum's share is learned (the wheel's
// comes off while it turns; with its J unknown nothing can be told apart); the loop takes it from
// there (jEffKgm2). Into the raw log, for the evaluation.
void learnedInertia() {
  const float j = g_loop.jMeasured;
  const bool wheel = wheelOnDrum();
  if (wheelTurning() && !wheel) return;   // the wheel spins on its own: its share cannot be told apart
  const float jw = wheel ? wheelJAtDrumKgm2() : 0.0f;
  char t[64]; snprintf(t, sizeof(t), "event jfit J=%.3f wheel=%d J_drum=%.3f", j, wheel ? 1 : 0, j - jw);
  rawlog::text(t); Serial.printf("# %s\n", t);
  if (!isnan(jw)) settings::learnDrumJKgm2(j - jw);   // into NVS at standstill; implausible ones are dropped
}

void pickUp(float actualKmh) {
  g_fresh = false;
  // The controller speed of a released, slowly coasting drum reads about 0 (5.6 km/h by the marks,
  // 0.1 by the controller, 2026-12-03): picked up there, the duty started at 0 and braked the drum
  // to 1.8 km/h -- a jolt. The marks count too when they show more.
  const float vMarks = revsrc::angleReference() ? revsrc::kmh() : NAN;
  const float vPick  = !isnan(vMarks) && vMarks > actualKmh ? vMarks : actualKmh;
  g_loop.pickUp(loopCfg(), vPick, vesc::values().vIn, vesc::values().currentMotor);
}

// Detect the emergency stop (speedctl.h, config.h ESTOP_*): output present, no current,
// AND the speed is far below the no-load speed for this output.
// Current only: false alarm at no load (0.2 A at 28 km/h). Standstill only: the
// Hall sensors still report the coasting drum for 25 s (both 2026-11-23).
// True when it dropped the drive.
bool detectEstop(float out) {
  const float imot = fabsf(vesc::values().currentMotor);
  const float rpmNoLoad = g_loop.out * noLoadRpm();
  const bool  lagging = rpmNoLoad > 0.0f &&
                        fabsf(rpmSigned()) < ESTOP_SPEED_RATIO * rpmNoLoad;
  const float dvdt = revsrc::dvdtKmhS();
  const bool  rampingDown = g_loop.ramp > g_target + ESTOP_RAMPDOWN_HYST_KMH;
  const bool  decel = !isnan(dvdt) && dvdt < -ESTOP_DECEL_KMH_S && !rampingDown;
  // While the firmware itself has let the relays drop, "no motor on the controller"
  // is the intended state, not an emergency stop (docs/04-hardware.md §9.4).
  if (brake::active()) {
    g_openSince = 0;
  } else if (out > ESTOP_DUTY_MIN && imot < ESTOP_IMOT_MAX_A && (lagging || decel)) {
    const uint32_t now = millis();
    if (g_openSince == 0) {
      g_openSince = now;
    } else if (now - g_openSince >= ESTOP_DETECT_MS) {
      g_motorOpen = true;
      dropout("Abort: no motor current (E-stop or motor disconnected)");
      return true;
    }
  } else {
    g_openSince = 0;
  }
  return false;
}

// The speed control proper: descent, coasting, pick-up, planned reference, PI-D with
// feed-forward, hold preset, anti-windup, emergency-stop and stall detection.
void serviceDrive(uint32_t now, float dt) {
  if (g_out <= 0.0f) { g_still = calc::StillTimer(); g_stillMs = 0; }   // not driven in the last round: fresh start

  // No output without data from the controller -- blindly raising the duty cycle
  // would be exactly the fault the feed-forward is built against.
  if (!vesc::connected()) {
    static char why[64];
    snprintf(why, sizeof(why), "Abort: no controller data for %g s (loop blocked?)", VESC_DATA_TIMEOUT_MS / 1000.0);
    dropout(why);
    return;
  }

  // Control on the controller speed: it arrives every 20 ms, the mark speed only once
  // per revolution (every 1 s at 10 km/h) -- as the actual value it held back the ramp,
  // and the run-up to 100 km/h took 100 instead of 75 s (2026-11-25). Only after a relay
  // descent, while the controller is not yet in sync again, do the marks count.
  const bool  afterRelay = brake::available() && brake::releasedForMs() < DESCENT_HANDOVER_MS;
  learnMarkOffset(afterRelay, dt);
  const float actualKmh = kmhSigned() + g_markOfs;
  const float coastKmh   = afterRelay ? drumKmh() : actualKmh;

  if (g_descBrake) { serviceDescentBrake(); return; }
  // Relays dropped or just pulled in: never drive into shorted phases (N2), and freshly closed
  // contacts bounce -- the controller stays released for now. releasedForMs() is 0 while they
  // are dropped, so this covers both (until 2026-12-06 only the second).
  if (brake::available() && brake::releasedForMs() < RELAY_SETTLE_MS) {
    vesc::release(); g_out = 0.0f; g_fresh = true;
    return;
  }

  if (serviceCoasting(actualKmh, coastKmh, afterRelay)) return;

  // Picking up after the relays let go: not before the controller speed matches the drum marks.
  // Until 2026-12-03 only the coasting branch waited; since a STOP turns into a descent on a new
  // target, the drive can pick up right after the relays at or below the target, and on a stale
  // controller speed (63 instead of 82 km/h, 2026-11-25) it would have regenerated.
  if (g_fresh && afterRelay && !(fabsf(actualKmh - coastKmh) < DESCENT_SYNC_TOL_KMH)) {
    vesc::release(); g_out = 0.0f;
    return;
  }
  if (g_fresh) pickUp(actualKmh);

  calc::SpeedIn in;
  in.dt = dt; in.target = g_target; in.actualKmh = actualKmh; in.dvdt = revsrc::dvdtKmhS();
  in.vin = vesc::values().vIn; in.imotA = vesc::values().currentMotor;
  in.cellN = torque::newtons() + CELL_PRELOAD_N;
  const int fits = g_loop.jFits;
  const float out = g_loop.step(loopCfg(), in);
  if (g_loop.jFits != fits) learnedInertia();

  if (detectEstop(out)) return;

  // Off target although the ramp has arrived: said once per target, so a drum that cannot get there
  // does not go unnoticed (2026-12-07: 1.1 km/h below 28.8 through a whole warm-up).
  const float vDrum = drumKmh();
  if (fabsf(g_loop.ramp - g_target) < RAMP_AT_TARGET_KMH && !isnan(vDrum) && fabsf(vDrum - g_target) > SPEEDCTL_OFF_TARGET_KMH) {
    if (!g_offSince) g_offSince = now ? now : 1;
    else if (!g_offTold && now - g_offSince >= SPEEDCTL_OFF_TARGET_MS) {
      static char msg[64];
      snprintf(msg, sizeof(msg), "Drum off target: %.1f instead of %.1f km/h", vDrum, g_target);
      logger::fail(msg);
      g_offTold = true;
    }
  } else {
    g_offSince = 0;
  }

  // Standing although driven: state.cpp makes a FAULT of it (stalledUnderDuty) -- since 2026-12-06
  // in manual driving too (driving()). This is the backstop should that not happen.
  g_stillMs = g_still.step(now, out > 0.0f && g_target > STANDSTILL_KMH, revsrc::kmh(), STANDSTILL_KMH);
  if (g_stillMs > STALL_DROPOUT_MS) { dropout("Abort: drum not turning"); return; }

  g_out = out;
  vesc::setDuty(out * settings::directionSign());
}

}  // namespace

// Idle loss learned from every free coast-down (calc/coastfit.h): drive released, no relay, wheel
// lifted, drum marks above the mark dv/dt floor. Fitted when the coast-down ends there.
calc::CoastFit g_coast;
// The coast-down ends (slow, braked, or a drive picks the drum up): fit what it gave, then start afresh.
void coastEnd() {
  float a0, b0;
  if (g_coast.fit(a0, b0, COAST_LOSS_MIN_POINTS, COAST_LOSS_SPREAD_W2)) {
    char t[64]; snprintf(t, sizeof(t), "event coastloss a0=%.4f b0=%.3e", a0, b0);
    rawlog::text(t); Serial.printf("# %s\n", t);
    settings::learnIdleLoss(a0, b0);   // into NVS at standstill
  }
  g_coast.reset();
}
void serviceCoastLearn(float dt) {
  const float v = revsrc::angleReference() ? revsrc::kmh() : NAN;
  const bool free = !vesc::driving() && !brake::active() && !wheelTurning() && !isnan(v) && v >= SPEEDCTL_DVDT_MIN_KMH;
  if (free) { g_coast.step(v * KMH_TO_MS / settings::drumRadiusM(), dt, settings::drumJKgm2(), COAST_LOSS_BLOCK_S); return; }
  coastEnd();
}

void service() {
  const uint32_t now = millis();
  if (now - g_lastMs < SPEEDCTL_PERIOD_MS) return;
  const float dt = (now - g_lastMs) / 1000.0f;
  g_lastMs = now;

  // A coast-down starts only from here; one cut short by a flying start (run.cpp flyingOk) is fitted first.
  if (g_learn || g_crawl || g_brk || g_stopping || g_run) coastEnd();
  // Relays just pulled in (idle drop, brake.h): the slow drive modes wait released until the contacts settle
  // (N2); the speed control has the same guard in serviceDrive().
  if ((g_learn || g_crawl || g_brk) && brake::available() && !brake::active() && brake::releasedForMs() < RELAY_SETTLE_MS) {
    brake::wake(); vesc::release(); return;
  }
  if (g_learn)                               { serviceLearn(now); return; }
  if ((g_crawl || g_brk) && brake::active()) { endSlowDriveOnRelays(); return; }
  if (g_crawl)                               { serviceCrawl(dt); return; }
  if (g_brk)                                 { serviceBreakaway(dt); return; }
  if (g_stopping)                            { serviceStop(); return; }
  if (!g_run)                                { clearMotorOpenIfStopped(); serviceCoastLearn(dt); return; }
  serviceDrive(now, dt);
}

bool motorOpen()  { return g_motorOpen; }

float targetKmh() { return g_target; }
void loopInner(float o[7]) { o[0] = g_loop.iPart; o[1] = g_loop.loadA; o[2] = g_loop.ff; o[3] = g_loop.aRef; o[4] = jEffKgm2(); o[5] = kmhSigned() + g_markOfs; o[6] = g_markOfs; }
float driveJKgm2() { return jEffKgm2(); }
int   jFits() { return g_loop.jFits; }
float rampKmh()   { return g_run ? g_loop.ramp : 0.0f; }
float kmh()       { const float k = kmhSigned(); return k > 0.0f ? k : 0.0f; }
// An output is also applied during the breakaway measurement -- without g_brk here
// the display showed 0 throughout, and that very number is the measurement result.
float duty()      { return g_run ? g_out : (g_brk ? g_duty : (g_crawl ? g_crawlDuty * g_crawlDir : 0.0f)); }
bool  running()   { return g_run; }
bool  driving()   { return g_run || g_brk || g_crawl; }
bool  slowingDown() { return (g_run && g_coasting) || g_stopping; }

void stop() {
  // Also ends a breakaway / direction run: until 2026-11-26 STOP did not, and the
  // duty cycle went on rising on the next tick (found while adding the detection).
  if (g_dirDet) { g_dirDet = false; g_dirRes = 0; }
  g_brk = false;
  g_crawl = false;
  g_descBrake = false;
  g_run = false;
  g_coasting = false;
  g_target = g_duty = g_out = 0.0f; g_loop.ramp = g_loop.out = 0.0f;
  g_fresh = true;
  g_stopping = true;
  applyBrake(fabsf(kmhSigned()));
}

// "Drives and does not turn": output above STALL_DUTY_MIN, ramp running, drum standing; or
// driven for START_TIMEOUT_MS without turning (2026-12-02: it hung for minutes without a FAULT).
// ONE finding for FAULT, status line and state output (until 2026-11-25 written out
// three times, each with its own standstill number).
bool stalledUnderDuty() {
  return g_run && revsrc::kmh() < STANDSTILL_KMH &&
         ((g_loop.ramp > STANDSTILL_KMH && g_out > STALL_DUTY_MIN) || (g_out > 0.0f && g_stillMs > START_TIMEOUT_MS));
}

void coast() {
  g_brk = false;          // breakaway() sets it again right after its own coast()
  g_crawl = false;        // crawl() too
  g_descBrake = false;
  g_run = false;
  g_coasting = false;
  g_stopping = false;
  g_target = g_duty = g_out = 0.0f; g_loop.ramp = g_loop.out = 0.0f;
  g_fresh = true;
  vesc::release();
}

void learn() {
  // Only at standstill and only with the drive released: whoever turns by hand
  // should not work against a holding torque.
  coast();
  g_learn = true;
  g_learnStart = millis();
  g_refusal = "";
}

bool learning() { return g_learn; }

void finishDirection() {
  g_dirDet = false;
  if (isnan(g_dirDelta) || fabsf(g_dirDelta) < DIRDETECT_MIN_N) { g_dirRes = 0; g_refusal = "Direction unclear, unchanged"; return; }
  if (g_dirDelta > 0.0f) { g_dirRes = 1; return; }
  g_dirRes = -1;
  if (!settings::setDirectionSign(static_cast<int8_t>(-settings::directionSign()))) g_refusal = "Sign not saved";
}
bool detectDirection(const char** why) {
  if (!settings::calibrated()) { *why = "Calibrate first"; return false; }
  const float f = torque::newtons();
  if (isnan(f)) { *why = "No load cell"; return false; }
  if (!breakaway()) { *why = lastRefusal(); return false; }
  g_dirDet = true; g_dirBase = f; g_dirDelta = NAN; g_dirRes = -2;
  return true;
}
bool  detectingDirection() { return g_dirDet; }
int   directionResult()    { return g_dirRes; }
float directionDeltaN()    { return g_dirDelta; }

bool breakaway() {
  if (faultBlocks()) return false;
  coast();
  g_duty = 0.0f;
  g_brkDuty = g_brkAmps = 0.0f;
  g_brk = true;
  g_refusal = "";
  return true;
}

// Crawl: from standstill only, drive released, no relay brake, no FAULT (change of direction
// only after standstill, docs/07-safety.md §3). While it drives, driving() is true: shutdown
// criteria and dead-man check apply as to every drive (since 2026-12-06).
bool crawl(int8_t dir, float kmh) {
  g_crawlWhy = "";
  if (faultBlocks())                           { g_crawlWhy = "fault active"; return false; }
  if (g_run || g_brk || g_learn)               { g_crawlWhy = "drive busy"; return false; }
  if (fabsf(kmhSigned()) >= STANDSTILL_KMH)    { g_crawlWhy = "drum not standing"; return false; }
  if (brake::active())                         { g_crawlWhy = "relay brake active"; return false; }
  brake::wake();   // idle drop: pull in now; service() waits until they settle
  if (!(kmh > STANDSTILL_KMH && kmh <= CRAWL_KMH_MAX)) { g_crawlWhy = "crawl speed out of range"; return false; }
  coast();
  g_crawlDir = dir < 0 ? -1 : 1; g_crawlKmh = kmh; g_crawlDuty = g_crawlTrim = 0.0f;
  g_crawlFrozen = false;
  g_crawl = true;
  return true;
}
void  crawlFreeze(bool f) { g_crawlFrozen = f; }
void  crawlBrake() {
  if (!g_crawl) return;
  g_crawl = false; g_crawlDuty = 0.0f;
  if (vesc::values().fault != 0 || vesc::lastFaultAgeMs() < BRAKE_FAULT_HOLD_MS) { vesc::release(); return; }
  vesc::setBrakeCurrent(VESC_BRAKE_CURRENT_STOP);
}
bool  crawling()          { return g_crawl; }
float crawlSpeed()        { return g_crawl ? kmhSigned() * g_crawlDir : 0.0f; }
const char* crawlWhy()    { return g_crawlWhy; }

bool  breakingAway()  { return g_brk; }
float breakawayDuty() { return g_brkDuty; }
float breakawayAmps() { return g_brkAmps; }

const char* lastRefusal() { return g_refusal; }

}  // namespace speedctl
