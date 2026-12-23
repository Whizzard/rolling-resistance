#pragma once
// Arm pendulum (builder 2026-12-16): an arm with a weight swings on its own bearing about the wheel axis, the
// wheel clamped to it (a pin in the spokes). A magnet on the arm passes the wheel Hall at rest; the input takes
// both edges while it measures (speed.h armCapture).
//
//   PASS     magnet arrives (falling edge) to magnet leaves (rising edge): its middle tc and its length tau.
//            One pass per half swing, alternately in either direction.
//   PERIOD   tc to tc of the next pass in the same direction; the mean of the two directions (a magnet a little
//            off the rest position and the Hall's hysteresis shift the two kinds of pass in opposite directions,
//            the mean cancels that, as the bifilar Detector's up/down mean does).
//   AMPLITUDE theta(t) = theta0 sin(w t) stays within the Hall zone +-alpha for tau = 2 asin(alpha / theta0) / w,
//            so theta0 / alpha = 1 / sin(pi tau / T) exactly. alpha is not known, but the period's growth with the
//            amplitude, T = T0 (1 + theta0^2 / 16), is a line in (theta0 / alpha)^2: the fit of calc/pendulum.h
//            (fitT0) takes T0 at zero amplitude, and its slope gives alpha (alphaDeg). pp of a Cycle is therefore
//            2 theta0 / alpha here (end to end, in Hall half-zones), not degrees.
//   J        torque of the arm from a scale under it held horizontal: M = m_scale g r. Empty arm: J_arm = M T0^2 / 4 pi^2.
//            Wheel clamped, valve down and valve up: 1/T^2 averaged (the wheel's own imbalance adds a torque of
//            opposite sign in the two positions and cancels exactly), J_wheel = M T^2 / 4 pi^2 - J_arm.
//
// Arduino-free: host tests in test/test_calc.
#include <cmath>
#include <cstdint>

#include "../config.h"
#include "pendulum.h"

namespace calc { namespace arm {

// The arm's swings for the shared fit and measurement (calc::pend::Auto): pp in Hall half-zones, never swaying,
// always extrapolated (without a known alpha a mean period has an unknown amplitude in it).
constexpr pend::Limits LIMITS = {2.0f * ARM_AMP_MIN_REL, INFINITY, ARM_EXTRAP_RATIO, 0.0f, ARM_T_MIN_S, ARM_T_MAX_S, false, ARM_ACCEPT_REL_U};

// Passes from the Hall edges. low = the level after the edge (true: magnet at the sensor). An edge is taken once
// the next one is ARM_GLITCH_US away or that much time has gone by (tick); two edges closer than that are a spike
// and both are dropped. true and tc, tau filled when a pass is complete.
class PassFinder {
 public:
  void reset() { have_ = false; level_ = -1; startOk_ = false; }
  bool feed(double t, bool low, double& tc, double& tau) {
    bool got = false;
    if (have_) {
      if (t - pt_ < ARM_GLITCH_US * 1e-6) { have_ = false; return false; }   // spike: drop the pending edge and this one
      got = take(tc, tau);
    }
    pt_ = t; plow_ = low; have_ = true;
    return got;
  }
  bool tick(double now, double& tc, double& tau) {
    if (!have_ || now - pt_ < ARM_GLITCH_US * 1e-6) return false;
    return take(tc, tau);
  }
  bool atSensor() const { return level_ == 1; }

 private:
  bool have_ = false, plow_ = false, startOk_ = false;
  double pt_ = 0, start_ = 0;
  int level_ = -1;   // -1 unknown, 1 low (magnet at the sensor), 0 high
  bool take(double& tc, double& tau) {
    have_ = false;
    const int lv = plow_ ? 1 : 0;
    if (lv == level_) return false;
    const bool was = level_ == 1;
    level_ = lv;
    if (lv == 1) { start_ = pt_; startOk_ = true; return false; }
    if (!was || !startOk_) return false;
    startOk_ = false;
    tc = 0.5 * (start_ + pt_); tau = pt_ - start_;
    return true;
  }
};

// Swings from the passes: one Cycle every second pass, from the fourth on. A gap of PEND_GAP_S starts afresh.
class Swings {
 public:
  void reset() { k_ = 0; }
  bool feed(double tc, double tau, pend::Cycle& c) {
    if (k_ && tc - tc_[(k_ - 1) & 3] > PEND_GAP_S) k_ = 0;
    if (!k_) t0_ = tc;
    tc_[k_ & 3] = tc; tau_[k_ & 3] = tau; k_++;
    if (k_ < 4 || (k_ & 1)) return false;
    const double a = tc_[(k_ - 1) & 3] - tc_[(k_ - 3) & 3], b = tc_[(k_ - 2) & 3] - tc_[(k_ - 4) & 3];
    const double T = 0.5 * (a + b), tm = 0.5 * (tau_[(k_ - 1) & 3] + tau_[(k_ - 2) & 3]);
    c = pend::Cycle();
    c.t = static_cast<float>(tc - t0_);
    c.T = static_cast<float>(T);
    c.pp = static_cast<float>(2.0 * ampRel(tm, T));
    return true;
  }
  // theta0 / alpha from the time at the sensor; 1 when the magnet only just reaches the zone edge.
  static double ampRel(double tau, double T) {
    const double f = T > 0 ? tau / T : 0.5;
    return f >= 0.5 || f <= 0 ? 1.0 : 1.0 / std::sin(M_PI * f);
  }

 private:
  double tc_[4] = {}, tau_[4] = {}, t0_ = 0;
  uint32_t k_ = 0;
};

// Half the Hall zone in degrees from the fit's slope (k per (pp/2 taken as degrees)^2, see fitT0):
// T0 alpha^2 / 16 = k (pi/180)^2  ->  alpha = 4 sqrt(k / T0) degrees. NAN without an extrapolated fit.
inline float alphaDeg(const pend::T0Fit& f) {
  return f.extrap && f.k > 0 && f.T0 > 0 ? 4.0f * std::sqrt(f.k / f.T0) : NAN;
}

// Torque of the arm about the axis, N m, from the scale reading in g at r m from the axis. NAN outside the
// accepted range (ARM_SCALE_*).
inline float torqueNm(float grams, float rM) {
  if (!(grams >= ARM_SCALE_G_MIN && grams <= ARM_SCALE_G_MAX && rM >= ARM_SCALE_R_MIN_M && rM <= ARM_SCALE_R_MAX_M)) return NAN;
  return grams * 1e-3f * GRAVITY_MS2 * rM;
}
// Moment of inertia swinging with period T0 under the torque M: J = M T0^2 / 4 pi^2.
inline float inertia(float M, float T0) { return M > 0 && T0 > 0 ? static_cast<float>(M * T0 * T0 / (4.0 * M_PI * M_PI)) : NAN; }

// Effective T^2 of the two valve positions: 1/T^2 averaged; and its standard error from those of Ta and Tb.
inline double tEff2(double Ta, double Tb) { return 2.0 / (1.0 / (Ta * Ta) + 1.0 / (Tb * Tb)); }
inline double uTEff2(double Ta, double uA, double Tb, double uB) {
  const double y = 0.5 * (1.0 / (Ta * Ta) + 1.0 / (Tb * Tb));
  const double uy = std::sqrt(std::pow(Ta, -6) * uA * uA + std::pow(Tb, -6) * uB * uB);
  return uy / (y * y);
}

// J of the wheel and its standard error (periods only, not the scale): torque M, the empty arm's T0 and u, the
// wheel valve down (Ta, uA) and up (Tb, uB). J NAN if anything is missing or J is outside WHEEL_J_MIN/MAX_KGM2.
// Tubeless sealant (builder 2026-12-23): while the wheel swings it lies as a puddle at the bottom and only damps;
// in a run it spreads round the tread and turns with it. Added as a ring at the tread's inside: r = BSD / 2 + tire
// width (section height taken as the width) - SEALANT_CASING_M. ETRTO width and BSD in mm; 0 without sealant.
inline float sealantJ(float ml, float widthMm, float bsdMm) {
  if (!(ml > 0 && widthMm > 0 && bsdMm > 0)) return 0.0f;
  const double r = (bsdMm / 2.0 + widthMm) * 1e-3 - SEALANT_CASING_M;
  return static_cast<float>(ml * 1e-6 * SEALANT_DENSITY_KG_M3 * r * r);
}

struct WheelJ { float J = NAN, u = NAN; };
inline WheelJ wheelJ(float M, float T0arm, float uArm, float Ta, float uA, float Tb, float uB) {
  WheelJ r;
  if (!(M > 0 && T0arm > 0 && Ta > 0 && Tb > 0)) return r;
  const double c = M / (4.0 * M_PI * M_PI);
  const double J = c * (tEff2(Ta, Tb) - static_cast<double>(T0arm) * T0arm);
  if (!(J > WHEEL_J_MIN_KGM2 && J < WHEEL_J_MAX_KGM2)) return r;
  r.J = static_cast<float>(J);
  const double u1 = uTEff2(Ta, std::isnan(uA) ? 0 : uA, Tb, std::isnan(uB) ? 0 : uB), u0 = 2.0 * T0arm * (std::isnan(uArm) ? 0 : uArm);
  r.u = static_cast<float>(c * std::sqrt(u1 * u1 + u0 * u0));
  return r;
}

}  }  // namespace calc::arm
