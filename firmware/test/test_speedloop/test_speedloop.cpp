// The speed loop (calc/speedloop.h) against a plant model of drum, motor and load (2026-12-07).
// Every case must reach its target within a time and stay close, whatever drum, wheel or history.
// The case that started it: drum 2.0 with the wheel down, stuck 1.1 km/h below 28.8 in the warm-up
// (runs schwalbe-pro-one-sr-28-406-2026-12-07-1929 and -1937). The law of before (v1, kept here as
// speedloop_v1.h) runs the same cases for comparison; only the current law is asserted.
//
// Plant, fitted to run -1937 (drum 2.0, Pro One at 49 kg):
//   motor     I = (duty * Vin - rpm / MOTOR_NO_LOAD_RPM_PER_V) / R_EFF, torque kt * I, current through
//             a 50 ms lag, input current limited (VESC l_in_current_max 10 A). R_EFF from the hold
//             (duty 0.245 at 27.66 km/h and 2.8 A, no-load 0.196) and the run-up (0.210 at 15.8 km/h
//             and 5.4 A, no-load 0.112): 0.73 and 0.76 ohm
//   load      idle 0.078 Nm (pre-run A0) plus the wheel: 1.09 Nm in all at 27.7 km/h (cell 12.3 N on
//             0.085 m and kt * 2.8 A agree), rising a little with speed
//   stiction  the drum stands until the motor torque passes the breakaway torque
//   speed     the controller speed through a 0.1 s lag; dv/dt as the stand takes it from the marks,
//             a line through the last second
//
// SIM_TRACE=<target km/h> prints the run to that target every 2 s.
#include <unity.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include "config.h"
#include "calc/speedloop.h"
#include "speedloop_v1.h"

namespace {

constexpr float U = 2.934f, R_DRUM = U / (2.0f * 3.14159265f), VIN = 41.9f, R_EFF = 0.73f, ARM = 0.085f;
constexpr float DT = SPEEDCTL_PERIOD_MS / 1000.0f;

template <class C> void common(C& c, float jAssumed) {
  c.ki = SPEEDCTL_KI; c.kpp = SPEEDCTL_KPP; c.kd = SPEEDCTL_KD; c.jerk = SPEEDCTL_JERK_KMH_S2;
  c.amax = SPEEDCTL_RAMP_KMH_PER_S; c.ftgt = SPEEDCTL_FORCE_SOFT_REL;
  c.aup = SPEEDCTL_ALIM_UP_PER_S; c.adown = SPEEDCTL_ALIM_DOWN_PER_S; c.lead = SPEEDCTL_LEAD_KMH;
  c.noLoadRpmPerV = MOTOR_NO_LOAD_RPM_PER_V; c.vinFloorV = NOLOAD_VIN_FLOOR_V;
  c.rpmPerKmh = 60.0f / 3.6f / U; c.drumRadiusM = R_DRUM; c.jEffKgm2 = jAssumed;
  c.ktNmPerA = MOTOR_KT_NM_PER_A; c.armM = ARM;
  c.clampFactor = SPEEDCTL_CLAMP_FACTOR; c.clampOffset = SPEEDCTL_CLAMP_OFFSET; c.startDuty = SPEEDCTL_START_DUTY;
  c.maxDuty = VESC_MAX_DUTY; c.standstillKmh = STANDSTILL_KMH;
  c.forceN = SPEEDCTL_ACCEL_FORCE_N; c.preloadN = CELL_PRELOAD_N;
  c.vinSoftV = SPEEDCTL_ACCEL_VIN_SOFT_V; c.vinHoldV = SPEEDCTL_ACCEL_VIN_HOLD_V;
}

calc::SpeedCfg cfg2(float jAssumed = CELL_INERTIA_KGM2) {
  calc::SpeedCfg c; common(c, jAssumed);
  c.loadFf = SPEEDCTL_LOAD_FF; c.rEffOhm = SPEEDCTL_R_EFF_OHM; c.loadTauS = SPEEDCTL_LOAD_TAU_S; c.lagS = SPEEDCTL_MEAS_LAG_S;
  c.upPerS = SPEEDCTL_DUTY_UP_PER_S; c.downPerS = SPEEDCTL_DUTY_DOWN_PER_S;
  return c;
}
v1::SpeedCfg cfg1(float jAssumed = CELL_INERTIA_KGM2) {
  v1::SpeedCfg c; common(c, jAssumed);
  c.ff = 1.0f; c.settle = 7.0f; c.rOhm = MOTOR_R_OHM;
  c.satEps = 1e-4f; c.upPerS = SPEEDCTL_DUTY_UP_PER_S; c.downPerS = SPEEDCTL_DUTY_DOWN_PER_S; c.rampAtTargetKmh = RAMP_AT_TARGET_KMH;
  c.holdLearnKmh = 0.2f; c.holdLearnDvdt = 0.05f; c.holdTauS = 10.0f; c.holdMatchKmh = 0.05f;
  return c;
}

struct Plant {
  float j = 1.82f;          // true inertia, kg m^2
  float wheelNm = 1.0f;     // wheel down: about 1 Nm at 28 km/h; 0 = lifted
  float breakawayNm = 1.6f;
  float v = 0.0f, i = 0.0f, vMeas = 0.0f;
  std::deque<float> hist;   // true speed over the last second, for dv/dt

  float loadNm(float kmh) const { return 0.078f + wheelNm * (0.9f + 0.004f * kmh); }
  void step(float duty) {
    const float rpm = v * 60.0f / 3.6f / U;
    float iWant = (duty * VIN - rpm / MOTOR_NO_LOAD_RPM_PER_V) / R_EFF;
    if (duty > 0.01f && iWant * duty > 10.0f) iWant = 10.0f / duty;   // input current limit
    i += (iWant - i) * DT / 0.05f;
    const float tq = MOTOR_KT_NM_PER_A * i;
    if (v <= 0.0f && tq < breakawayNm) { v = 0.0f; }
    else {
      const float w = v / 3.6f / R_DRUM;
      const float dw = (tq - (w > 0 ? loadNm(v) : 0.0f)) / j * DT;
      v = std::fmax(0.0f, (w + dw) * R_DRUM * 3.6f);
    }
    vMeas += (v - vMeas) * DT / 0.1f;
    hist.push_back(v);
    if (hist.size() > static_cast<size_t>(1.0f / DT)) hist.pop_front();
  }
  float dvdt() const {   // least-squares slope over the last second, km/h/s
    const size_t n = hist.size();
    if (n < 10) return NAN;
    double st = 0, sv = 0, stt = 0, stv = 0;
    for (size_t k = 0; k < n; k++) { const double t = k * DT; st += t; sv += hist[k]; stt += t * t; stv += t * hist[k]; }
    return static_cast<float>((n * stv - st * sv) / (n * stt - st * st));
  }
  float cellN() const { return MOTOR_KT_NM_PER_A * i / ARM + CELL_PRELOAD_N; }
};

struct Result { float vEnd, maxOver, tReach, worst, minI; };

void pick(calc::SpeedLoop& l, const calc::SpeedCfg& c, const Plant& p) { l.pickUp(c, p.vMeas, VIN, p.i); }
void pick(v1::SpeedLoop& l, const v1::SpeedCfg& c, const Plant& p) { l.pickUp(c, p.vMeas, VIN); }

// Drives to target for seconds from where the plant is; reports the end speed, the largest overshoot
// past the target, the time to come within 0.2 km/h, and the largest deviation in the last 20 s.
template <class L, class C, class I>
Result drive(L& loop, Plant& p, const C& c, float target, float seconds, bool fresh) {
  if (fresh) pick(loop, c, p);
  Result r{0, -1e9f, NAN, 0, 0};
  const char* tr = getenv("SIM_TRACE");
  const int n = static_cast<int>(seconds / DT);
  const float dir = target >= p.v ? 1.0f : -1.0f;   // overshoot is past the target in the direction of travel
  for (int k = 0; k < n; k++) {
    I in{DT, target, p.vMeas, p.dvdt(), VIN, p.cellN(), p.i};
    const float o = loop.step(c, in);
    p.step(o);
    const float t = k * DT;
    if (tr && std::fabs(std::atof(tr) - target) < 0.01f && k % 100 == 0)
      printf("t %5.1f v %6.2f ramp %6.2f aRef %5.2f out %.3f i %5.1f\n", t, p.v, loop.ramp, loop.aRef, o, p.i);
    r.maxOver = std::fmax(r.maxOver, dir * (p.v - target));
    r.minI = std::fmin(r.minI, p.i);
    if (std::isnan(r.tReach) && std::fabs(p.v - target) < 0.2f) r.tReach = t;
    if (t > seconds - 20.0f) r.worst = std::fmax(r.worst, std::fabs(p.v - target));
  }
  r.vEnd = p.v;
  return r;
}

void report(const char* law, const char* name, const Result& r) {
  printf("%s %-36s end %6.2f  over %+5.2f  reach %5.1f s  last-20s %4.2f  min I %+5.1f A\n", law, name, r.vEnd, r.maxOver, r.tReach, r.worst, r.minI);
}

void check(const char* name, const Result& r, float target, float maxReachS) {
  report("v2", name, r);
  char m[96];
  snprintf(m, sizeof m, "%s: end %.2f", name, r.vEnd);
  TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.1f, target, r.vEnd, m);
  TEST_ASSERT_TRUE_MESSAGE(r.worst < 0.2f, name);
  TEST_ASSERT_TRUE_MESSAGE(r.maxOver < 0.5f, name);
  TEST_ASSERT_TRUE_MESSAGE(!std::isnan(r.tReach) && r.tReach < maxReachS, name);
  TEST_ASSERT_TRUE_MESSAGE(r.minI > -0.5f, name);   // never regenerates (the supply takes nothing back)
}

// One scenario for both laws: setup(plant, pass) per law, the targets driven one after the other.
struct Step { float target, seconds, maxReachS; };
template <class Setup>
void scenario(const char* name, Setup setup, std::initializer_list<Step> steps, int passes = 1) {
  v1::SpeedLoop l1; calc::SpeedLoop l2;
  l1.setContext(2);
  for (int pass = 0; pass < passes; pass++) {
    Plant p1, p2; setup(p1, pass); setup(p2, pass);
    bool fresh = true;
    for (const Step& s : steps) {
      char n[80]; snprintf(n, sizeof n, "%s%s %.1f", name, passes > 1 ? (pass ? " #2" : " #1") : "", s.target);
      report("v1", n, drive<v1::SpeedLoop, v1::SpeedCfg, v1::SpeedIn>(l1, p1, cfg1(), s.target, s.seconds, fresh));
      check(n, drive<calc::SpeedLoop, calc::SpeedCfg, calc::SpeedIn>(l2, p2, cfg2(), s.target, s.seconds, fresh), s.target, s.maxReachS);
      fresh = false;
    }
  }
}

}  // namespace

void setUp() {}
void tearDown() {}

// The fault of 2026-12-07: from standstill, wheel down, nothing learned; and a heavier drum than assumed.
void test_warmup_wheel_down() {
  scenario("warm-up, J 1.82", [](Plant& p, int) { p.j = 1.82f; }, {{28.8f, 120.0f, 60.0f}});
  scenario("warm-up, J 2.6", [](Plant& p, int) { p.j = 2.6f; }, {{28.8f, 120.0f, 60.0f}});
}

void test_wheel_lifted() {
  scenario("lifted", [](Plant& p, int) { p.wheelNm = 0.0f; }, {{28.8f, 90.0f, 45.0f}});
}

// The plateaus of a run, twice (v1 learns in between).
void test_plateaus() {
  scenario("plateaus", [](Plant& p, int) { p.j = 2.2f; },
           {{10.0f, 60.0f, 40.0f}, {15.0f, 60.0f, 40.0f}, {28.8f, 60.0f, 40.0f}, {40.0f, 60.0f, 40.0f}, {60.0f, 90.0f, 60.0f}}, 2);
}

// Small steps down (the larger ones coast in speedctl.cpp, SPEEDCTL_COAST_ABOVE_KMH): no regeneration.
void test_small_steps_down() {
  scenario("down", [](Plant& p, int) { p.wheelNm = 0.0f; }, {{40.0f, 60.0f, 40.0f}, {39.0f, 40.0f, 20.0f}, {38.0f, 40.0f, 20.0f}});
}

// Learned with a light wheel, then a heavy one on a heavier drum.
void test_light_then_heavy() {
  scenario("light then heavy", [](Plant& p, int pass) { p.wheelNm = pass ? 1.5f : 0.5f; p.j = pass ? 2.6f : 1.82f; },
           {{28.8f, 120.0f, 60.0f}}, 2);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_warmup_wheel_down);
  RUN_TEST(test_wheel_lifted);
  RUN_TEST(test_plateaus);
  RUN_TEST(test_light_then_heavy);
  RUN_TEST(test_small_steps_down);
  return UNITY_END();
}
