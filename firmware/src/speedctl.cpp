#include "speedctl.h"
#include "calc/start.h"
#include "calc/accel.h"
#include "calc/linfit.h"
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
float    g_ramp   = 0.0f;   // ramped inner setpoint
float    g_duty   = 0.0f;   // magnitude of the output, the sign comes from config
// Hold preset (config.h SPEEDCTL_HOLD_*): learned steady duty per context and target.
struct Hold { float kmh = NAN, duty = NAN; };
Hold    g_hold[SPEEDCTL_HOLD_CTX_N][SPEEDCTL_HOLD_N];
uint8_t g_holdCtx = 0, g_holdNext[SPEEDCTL_HOLD_CTX_N] = {};
bool    g_atTarget = false;
Hold* holdFind(float kmh) {
  for (Hold& h : g_hold[g_holdCtx]) if (!isnan(h.kmh) && fabsf(h.kmh - kmh) < SPEEDCTL_HOLD_MATCH_KMH) return &h;
  return nullptr;
}
Hold& holdSlot(float kmh) {
  if (Hold* h = holdFind(kmh)) return *h;
  Hold& h = g_hold[g_holdCtx][g_holdNext[g_holdCtx]];
  g_holdNext[g_holdCtx] = (g_holdNext[g_holdCtx] + 1) % SPEEDCTL_HOLD_N;
  h = Hold(); h.kmh = kmh;
  return h;
}
bool     g_run    = false;
bool     g_fresh  = true;   // preset from the actual speed on the next pass
calc::LimCtl  g_aLim;       // acceleration limit, km/h/s (calc/accel.h)
calc::Planner g_plan;       // planned reference speed and acceleration
bool          g_wasStill = false;   // drum stood in the last round (breakaway)
bool          g_brokeLoose = false; // broken loose: the breakaway duty is being taken back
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
  g_target = g_ramp = g_duty = g_out = 0.0f;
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
// Inertia the drive accelerates, as the cell sees it: drum and rotor, plus the wheel seen from the
// drum (circumference ratio squared) when its J is known -- measured, else estimated (wheel.h).
float jEffKgm2() {
  float jw = settings::wheelJKgm2();
  if (isnan(jw)) jw = wheel::jWheelKgm2();
  const float uw = settings::wheelCircM(), ud = settings::drumCircumferenceM();
  const float r = ud / uw;
  return CELL_INERTIA_KGM2 + (isnan(jw) || !(uw > 0.0f) ? 0.0f : jw * r * r);
}

float noLoadRpm() {
  const float v = vesc::values().vIn;
  return MOTOR_NO_LOAD_RPM_PER_V * (v > NOLOAD_VIN_FLOOR_V ? v : NOLOAD_VIN_FLOOR_V);
}

// Load share of the steady duty at kmh (2026-12-03): the learned hold duties of this context minus
// their no-load duty, as a straight line over speed, held constant outside the learned range (no
// extrapolation). Nothing learned yet: 0, the I part finds it as before.
float loadShare(float kmh) {
  calc::LinFit f; float lo = INFINITY, hi = -INFINITY;
  for (const Hold& h : g_hold[g_holdCtx]) {
    if (isnan(h.kmh) || isnan(h.duty)) continue;
    f.add(h.kmh, h.duty - rpmFromKmh(h.kmh) / noLoadRpm());
    lo = fminf(lo, h.kmh); hi = fmaxf(hi, h.kmh);
  }
  if (f.n < 1) return 0.0f;
  const float x = fminf(hi, fmaxf(lo, kmh));
  const double b = f.n >= 2 ? f.slope(2) : 0.0;
  const float y = static_cast<float>(f.intercept(isnan(b) ? 0.0 : b) + (isnan(b) ? 0.0 : b) * x);
  return y > 0.0f ? y : 0.0f;
}
// Steady duty the model expects at kmh: no-load plus load share.
float steadyDuty(float kmh) { return rpmFromKmh(kmh) / noLoadRpm() + loadShare(kmh); }

}  // namespace

void finishDirection();   // below, at the breakaway functions

void begin() {
  g_target = g_ramp = g_duty = 0.0f;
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
  const float a0 = base ? settings::baselineA0() : DRUM_LOSS_CONST_NM;
  const float b0 = base ? settings::baselineB0() : DRUM_LOSS_OMEGA2_NM;
  const float r  = settings::drumRadiusM();
  const float uW = settings::wheelCircM();
  const float dv = (vFrom - vTo) / DESCENT_COAST_STEPS;
  float t = 0.0f;
  for (int i = 0; i < DESCENT_COAST_STEPS; i++) {
    const float w = (vFrom - (i + 0.5f) * dv) * KMH_TO_MS / r;
    const float m = calc::lossNm(w, r, a0, b0, true, settings::wheelA1(), settings::wheelB1(),
                                 settings::haveWheelModel(), uW);
    if (!(m > 0.0f)) return INFINITY;
    const float aKmhS = m / DRUM_INERTIA_KGM2 * r * MS_TO_KMH;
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
  if (brake::available() && brake::releasedForMs() < RELAY_SETTLE_MS) { g_refusal = "Relays settling"; return false; }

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
void learnMarkOffset(bool afterRelay, float dt) {
  const float vc = kmhSigned(), vm = revsrc::angleReference() ? revsrc::kmh() : NAN, d = revsrc::dvdtKmhS();
  if (!afterRelay && !isnan(vm) && !isnan(vc) && vc > STANDSTILL_KMH && !isnan(d) && fabsf(d) < SPEEDCTL_HOLD_LEARN_DVDT) {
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
void pickUp(float actualKmh) {
  g_fresh = false;
  // The controller speed of a released, slowly coasting drum reads about 0 (5.6 km/h by the marks,
  // 0.1 by the controller, 2026-12-03): picked up there, the duty started at 0 and braked the drum
  // to 1.8 km/h -- a jolt. The marks count too when they show more.
  const float vMarks = revsrc::angleReference() ? revsrc::kmh() : NAN;
  const float vPick  = !isnan(vMarks) && vMarks > actualKmh ? vMarks : actualKmh;
  g_ramp  = vPick > 0.0f ? vPick : 0.0f;
  g_plan.reset(g_ramp);
  // Acceleration limit from the model: force target over the inertia; trimmed below (calc/accel.h).
  const float fTgt = SPEEDCTL_ACCEL_FORCE_N * tune::v(tune::FTGT);
  const float aModel = (fTgt - CELL_PRELOAD_N) * settings::torqueArmM() / jEffKgm2()
                       * (settings::drumCircumferenceM() / (2.0f * PI_F)) * MS_TO_KMH;
  g_aLim.reset(fminf(tune::v(tune::AMAX), fmaxf(0.0f, aModel)));
  g_duty  = steadyDuty(g_ramp);
  if (g_duty < 0.0f) g_duty = 0.0f;
  g_brokeLoose = false;
}

// Planned reference (calc/accel.h): jerk-limited, zero acceleration on the target, below the
// acceleration limit. That limit is trimmed along the headroom to the force and supply targets
// (2026-11-28 builder: "up to the cell's full scale"; 2026-12-03 "80-90 %"; 2026-12-04 supply voltage);
// the force is the larger of cell and motor current, so an arm on its stop cannot fool it.
// Advances g_ramp; returns the planned acceleration, km/h/s (zero except while the curve rises).
float planReference(float actualKmh, float dt) {
  if (g_ramp < g_target) {
    // Supply (builder 2026-12-04): not a fixed input current but the supply voltage, fixed limits as
    // for a 10S battery. The lab supply limits its current softly (constant current), a battery sags
    // by its internal resistance; both show it in vin, which is measured (iin is only computed).
    const float vin = vesc::values().vIn;
    const float fN  = calc::accelForceN(torque::newtons() + CELL_PRELOAD_N, vesc::values().currentMotor,
                                        MOTOR_KT_NM_PER_A, settings::torqueArmM(), CELL_PRELOAD_N);   // absolute
    const float fTgt = SPEEDCTL_ACCEL_FORCE_N * tune::v(tune::FTGT);
    const float h = calc::accelHeadroom(fN, fTgt, calc::supplyHeadroom(vin, SPEEDCTL_ACCEL_VIN_SOFT_V, SPEEDCTL_ACCEL_VIN_HOLD_V));
    const bool limiting = g_plan.a + tune::v(tune::JERK) * dt >= g_aLim.val;   // the limit binds (also when it is 0)
    g_aLim.step(isnan(h) ? 0.0f : h, limiting, dt, tune::v(tune::AUP), tune::v(tune::ADOWN), tune::v(tune::AMAX));
    // Hard guard past the targets: down to the hold voltage or up to the hold force the acceleration fades to zero.
    float lim = 1.0f;
    if (!(vin >= SPEEDCTL_ACCEL_VIN_SOFT_V)) lim = (vin - SPEEDCTL_ACCEL_VIN_HOLD_V) / (SPEEDCTL_ACCEL_VIN_SOFT_V - SPEEDCTL_ACCEL_VIN_HOLD_V);
    if (!isnan(fN) && fN > fTgt) lim = fminf(lim, (SPEEDCTL_ACCEL_FORCE_N - fN) / (SPEEDCTL_ACCEL_FORCE_N - fTgt));
    if (lim < 0.0f) lim = 0.0f;
    g_plan.step(g_target, dt, g_aLim.val * lim, tune::v(tune::JERK));
    // ... and never more than the lead ahead of the drum (a guard: stalled or heavy drum).
    const float lead = (actualKmh > 0.0f ? actualKmh : 0.0f) + tune::v(tune::LEAD);
    // Capped, the plan does not accelerate: it waits for the drum. Until 2026-12-07 its acceleration
    // stayed > 0 under the cap, the I part counted that as a ramp and froze, and a drum that needed
    // more than the model's duty stuck 1.1 km/h below 28.8 for good (drum 2.0, wheel down).
    if (g_plan.v > lead && lead < g_target) { g_plan.v = lead; g_plan.a = 0.0f; }
    g_ramp = g_plan.v;
  } else if (g_ramp > g_target) {
    g_ramp -= tune::v(tune::AMAX) * dt;
    if (g_ramp < g_target) g_ramp = g_target;
    g_plan.reset(g_ramp);
  } else {
    g_plan.a = 0.0f;
  }
  return g_plan.a;
}

// Clamp from the no-load characteristic of the setpoint (rule 3)
float dutyClamp(float actualKmh) {
  float clamp = rpmFromKmh(g_ramp) / noLoadRpm() * SPEEDCTL_CLAMP_FACTOR
                 + SPEEDCTL_CLAMP_OFFSET;
  // Start window: while the drum is still standing, the output may rise up to the
  // breakaway -- otherwise it waits under current until the ramp allows it (config.h).
  clamp = calc::startClamp(clamp, actualKmh, g_target, STANDSTILL_KMH, SPEEDCTL_START_DUTY);
  if (clamp > VESC_MAX_DUTY) clamp = VESC_MAX_DUTY;
  return clamp;
}

// Hold preset: the ramp has just arrived at the target -- start the I part at the duty this
// target needed last time (same context), if that is not a brake command (>= no-load duty of
// the actual speed) and within the clamp. Then learn while the drum holds the target.
// True when it preset the I part (no integration step this round).
bool holdPreset(float err, float dvdtNow, float ffNow, float clamp, float dt) {
  bool preset = false;
  const bool atTarget = g_target > 0.0f && fabsf(g_ramp - g_target) < RAMP_AT_TARGET_KMH;
  if (atTarget && !g_atTarget) {
    const Hold* h = holdFind(g_target);
    if (h && !isnan(h->duty) && h->duty >= ffNow && h->duty <= clamp) {
      Serial.printf("# Hold preset %.1f km/h: duty %.4f -> %.4f\n", g_target, g_duty, h->duty);
      g_duty = h->duty;
      preset = true;
    }
  }
  g_atTarget = atTarget;
  if (atTarget && fabsf(err) < SPEEDCTL_HOLD_LEARN_KMH && !isnan(dvdtNow) && fabsf(dvdtNow) < SPEEDCTL_HOLD_LEARN_DVDT) {
    Hold& h = holdSlot(g_target);
    h.duty = isnan(h.duty) ? g_duty : h.duty + (g_duty - h.duty) * fminf(1.0f, dt / SPEEDCTL_HOLD_TAU_S);
  }
  return preset;
}

// Detect the emergency stop (speedctl.h, config.h ESTOP_*): output present, no current,
// AND the speed is far below the no-load speed for this output.
// Current only: false alarm at no load (0.2 A at 28 km/h). Standstill only: the
// Hall sensors still report the coasting drum for 25 s (both 2026-11-23).
// True when it dropped the drive.
bool detectEstop(float out) {
  const float imot = fabsf(vesc::values().currentMotor);
  const float rpmNoLoad = g_duty * noLoadRpm();
  const bool  lagging = rpmNoLoad > 0.0f &&
                        fabsf(rpmSigned()) < ESTOP_SPEED_RATIO * rpmNoLoad;
  const float dvdt = revsrc::dvdtKmhS();
  const bool  rampingDown = g_ramp > g_target + ESTOP_RAMPDOWN_HYST_KMH;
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

  const float rampBefore = g_ramp;
  const float aRef  = planReference(actualKmh, dt);   // km/h/s
  const float clamp = dutyClamp(actualKmh);

  // Model (2026-12-03): the no-load duty follows the reference directly into the I part, so the
  // trim integrates only the load; the accelerating duty R·J·α/(kt·Vin) is added on top and not
  // integrated -- it is gone the moment the planned acceleration is.
  // Since 2026-12-03 evening the load share of the learned holds too (loadShare): at 40 km/h the
  // drum needs more holding current than at 28, and the frozen I part did not know it (+0.4 km/h).
  // Going down it never takes the I part below the no-load duty of the actual speed: below it
  // the motor regenerates, and the power supply takes nothing back (docs/07-safety.md §3.2d).
  const float dFf = steadyDuty(g_ramp) - steadyDuty(rampBefore);
  const float ffActual = (actualKmh > 0.0f ? rpmFromKmh(actualKmh) : 0.0f) / noLoadRpm();
  g_duty = dFf >= 0.0f ? g_duty + dFf : fmaxf(g_duty + dFf, fminf(g_duty, ffActual));
  const float vin = vesc::values().vIn;
  const float ffAcc = tune::v(tune::FF) * calc::accelDuty(aRef * KMH_TO_MS, jEffKgm2(),
      settings::drumCircumferenceM() / (2.0f * PI_F), MOTOR_R_OHM, MOTOR_KT_NM_PER_A, vin > NOLOAD_VIN_FLOOR_V ? vin : NOLOAD_VIN_FLOOR_V);

  // Trim as PI-D (config.h, tune.h), change per round limited asymmetrically (rule 2).
  // g_duty is the I part including the preset; P and D are added on top each round
  // and are not integrated.
  const float err  = g_ramp - actualKmh;
  const float dvdtNow = revsrc::dvdtKmhS();
  // D only on the acceleration BEYOND the planned one (2.1 km/h overshoot on 2026-11-23 with a D
  // against all acceleration; +1.0 km/h at 30 on 2026-12-03 with a D against the full ramp slope).
  const float dTerm = isnan(dvdtNow) ? 0.0f : -tune::v(tune::KD) * (dvdtNow - aRef);
  // Settling in (2026-12-03): the reference has arrived, the drum is still below it and still
  // rising (the motor follows the duty with about J·R/kt² = 3 s). The I part waits while the drum
  // would arrive within SPEEDCTL_SETTLE_S at its present rate: integrating over that creep carried
  // it 0.005 duty past the steady one, +0.2-0.3 km/h at 15, 40 and 60. Waiting for as long as it
  // rose at all made the last bit take ages. P stays on -- P alone does not overshoot here.
  const bool settlingIn = aRef <= 0.0f && g_ramp >= g_target - RAMP_AT_TARGET_KMH && err > 0.0f
                          && !isnan(dvdtNow) && dvdtNow * tune::v(tune::SETTLE) > err;
  const float pTerm = tune::v(tune::KPP) * err;
  float       step = tune::v(tune::KI) * err * dt;
  const float up   = SPEEDCTL_DUTY_UP_PER_S   * dt;
  // Down fast as long as the duty stays above the no-load duty of the ACTUAL speed: there
  // the motor still drives, nothing regenerates (2026-11-28: the slow way down held the
  // accelerating share of the duty and the drum overshot +0.9 km/h at 28.8).
  const float ffNow = ffActual;
  const float down = (g_duty > ffNow + SPEEDCTL_DUTY_UP_PER_S * dt ? SPEEDCTL_DUTY_UP_PER_S : SPEEDCTL_DUTY_DOWN_PER_S) * dt;
  if (step >  up)   step =  up;
  if (step < -down) step = -down;

  if (holdPreset(err, dvdtNow, ffNow, clamp, dt)) step = 0.0f;

  // Anti-windup: if the output sits at the clamp and the error keeps pushing
  // upwards, the I part does not integrate -- otherwise there is a surplus on
  // reaching the setpoint that has to be worked off first.
  const bool saturated = (g_duty >= clamp - SPEEDCTL_SAT_EPS_DUTY) && err > 0.0f;
  // No integration while the planned curve accelerates a turning drum (2026-12-03): the measured
  // speed lags about 0.3 s, at 2 km/h/s a phantom error of 0.8 km/h, which the I part wound up over
  // the run-up and carried past the target (+1.3 to +2.1 km/h at 30). The model accelerates; the
  // I part only learns the load, and breaks the drum loose from standstill.
  const bool accelerating = aRef > 0.0f && actualKmh >= STANDSTILL_KMH;
  // Broken loose: the I part holds the breakaway duty (stiction), more than rolling needs -- small
  // targets overshot with it (builder 2026-12-03). Back to the model's steady duty once it turns.
  // Stepping it down at once dropped the current from 4 to 0.2 A at 4 km/h, a jolt (2026-12-03); it
  // falls at SPEEDCTL_DUTY_DOWN_PER_S instead.
  if (g_wasStill && actualKmh >= STANDSTILL_KMH) g_brokeLoose = true;
  // It ends in the round it arrives there. Until 2026-12-07 it ended only on a round that started at
  // or below the steady duty -- but the I step comes after this, so with the drum below target the
  // duty was pulled back to the model's steady duty every round and never let go: whatever load the
  // model did not know became a lasting offset (0.24 km/h at 28.8, drum 2.0, wheel down).
  if (g_brokeLoose) {
    const float excess = g_duty - steadyDuty(g_ramp), down = SPEEDCTL_DUTY_DOWN_PER_S * dt;
    if (excess > down) g_duty -= down;
    else { if (excess > 0.0f) g_duty -= excess; g_brokeLoose = false; }
  }
  g_wasStill = actualKmh < STANDSTILL_KMH;
  if (!saturated && !accelerating && !settlingIn) g_duty += step;
  if (g_duty > clamp) g_duty = clamp;
  if (g_duty < 0.0f)   g_duty = 0.0f;
  float out = g_duty + ffAcc + pTerm + dTerm;
  if (out > clamp) out = clamp;
  if (out < 0.0f)   out = 0.0f;

  if (detectEstop(out)) return;

  // Standing although driven: state.cpp makes a FAULT of it (stalledUnderDuty) -- since 2026-12-06
  // in manual driving too (driving()). This is the backstop should that not happen.
  g_stillMs = g_still.step(now, out > 0.0f && g_target > STANDSTILL_KMH, revsrc::kmh(), STANDSTILL_KMH);
  if (g_stillMs > STALL_DROPOUT_MS) { dropout("Abort: drum not turning"); return; }

  g_out = out;
  vesc::setDuty(out * settings::directionSign());
}

}  // namespace

void service() {
  const uint32_t now = millis();
  if (now - g_lastMs < SPEEDCTL_PERIOD_MS) return;
  const float dt = (now - g_lastMs) / 1000.0f;
  g_lastMs = now;

  if (g_learn)                               { serviceLearn(now); return; }
  if ((g_crawl || g_brk) && brake::active()) { endSlowDriveOnRelays(); return; }
  if (g_crawl)                               { serviceCrawl(dt); return; }
  if (g_brk)                                 { serviceBreakaway(dt); return; }
  if (g_stopping)                            { serviceStop(); return; }
  if (!g_run)                                { clearMotorOpenIfStopped(); return; }
  serviceDrive(now, dt);
}

bool motorOpen()  { return g_motorOpen; }

float targetKmh() { return g_target; }
float rampKmh()   { return g_run ? g_ramp : 0.0f; }
float kmh()       { const float k = kmhSigned(); return k > 0.0f ? k : 0.0f; }
void setHoldContext(uint8_t ctx) { g_holdCtx = ctx < SPEEDCTL_HOLD_CTX_N ? ctx : 0; g_atTarget = false; }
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
  g_target = g_ramp = g_duty = g_out = 0.0f;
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
         ((g_ramp > STANDSTILL_KMH && g_out > STALL_DUTY_MIN) || (g_out > 0.0f && g_stillMs > START_TIMEOUT_MS));
}

void coast() {
  g_brk = false;          // breakaway() sets it again right after its own coast()
  g_crawl = false;        // crawl() too
  g_descBrake = false;
  g_run = false;
  g_coasting = false;
  g_stopping = false;
  g_target = g_ramp = g_duty = g_out = 0.0f;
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
  if (brake::available() && brake::releasedForMs() < RELAY_SETTLE_MS) { g_crawlWhy = "relays settling"; return false; }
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
