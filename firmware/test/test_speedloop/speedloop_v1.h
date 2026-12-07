#pragma once
// The law as on the stand until 2026-12-07 (firmware fw-2026-12-07, speedctl.cpp serviceDrive), kept
// for the comparison in test_speedloop. Not used by the firmware.
// The speed loop proper (2026-12-07): planned reference, duty clamp, PI-D with feed-forward, hold
// preset and anti-windup, out of speedctl.cpp so that it runs on the host against a plant model
// (test/test_speedloop). speedctl.cpp keeps the hardware around it: controller data, coasting and
// relay descent, emergency-stop and stall detection, crawl, breakaway.
//
// Arduino-free: every measurement comes in through In, every constant through Cfg.
#include <cmath>
#include <stdint.h>
#include "calc/accel.h"
#include "calc/linfit.h"
#include "calc/start.h"

namespace v1 {
using namespace calc;

struct SpeedCfg {
  // tuned on the stand (tune.h)
  float ki, kpp, kd, jerk, amax, ftgt, ff, aup, adown, lead, settle;
  // drive and drum
  float noLoadRpmPerV, vinFloorV;      // MOTOR_NO_LOAD_RPM_PER_V, NOLOAD_VIN_FLOOR_V
  float rpmPerKmh;                     // drum rpm per km/h at the surface: 60 / 3.6 / U
  float drumRadiusM, jEffKgm2;         // U / 2 pi; inertia the drive accelerates
  float rOhm, ktNmPerA, armM;          // MOTOR_R_OHM, MOTOR_KT_NM_PER_A, torque arm
  // limits
  float clampFactor, clampOffset, startDuty, maxDuty, satEps;
  float upPerS, downPerS;              // SPEEDCTL_DUTY_UP/DOWN_PER_S
  float standstillKmh, rampAtTargetKmh;
  float forceN, preloadN, vinSoftV, vinHoldV;
  // hold preset
  float holdLearnKmh, holdLearnDvdt, holdTauS, holdMatchKmh;
};

struct SpeedIn {
  float dt;          // s
  float target;      // km/h
  float actualKmh;   // controller speed plus the learned mark offset
  float dvdt;        // km/h/s from the drum marks, NAN without
  float vin;         // V
  float cellN;       // absolute arm force from the cell (with preload), NAN without
  float imotA;       // motor current
};

class SpeedLoop {
 public:
  static constexpr int HOLD_N = 8, CTX_N = 3;   // config.h SPEEDCTL_HOLD_N, SPEEDCTL_HOLD_CTX_N (static_assert there)

  float ramp = 0.0f;       // ramped inner setpoint, km/h
  float duty = 0.0f;       // I part including the feed-forward of the reference
  float out = 0.0f;        // last output
  float aRef = 0.0f;       // planned acceleration, km/h/s
  bool  presetDone = false;   // the last step preset the I part from a learned hold
  float presetFrom = 0.0f;

  void setContext(uint8_t ctx) { ctx_ = ctx < CTX_N ? ctx : 0; atTarget_ = false; }

  float noLoadRpm(const SpeedCfg& c, float vin) const { return c.noLoadRpmPerV * (vin > c.vinFloorV ? vin : c.vinFloorV); }
  float noLoadDuty(const SpeedCfg& c, float kmh, float vin) const { return kmh * c.rpmPerKmh / noLoadRpm(c, vin); }

  // Load share of the steady duty at kmh (2026-12-03): the learned hold duties of this context minus
  // their no-load duty, as a straight line over speed, held constant outside the learned range.
  float loadShare(const SpeedCfg& c, float kmh, float vin) const {
    LinFit f; float lo = INFINITY, hi = -INFINITY;
    for (const Hold& h : hold_[ctx_]) {
      if (std::isnan(h.kmh) || std::isnan(h.duty)) continue;
      f.add(h.kmh, h.duty - noLoadDuty(c, h.kmh, vin));
      lo = std::fmin(lo, h.kmh); hi = std::fmax(hi, h.kmh);
    }
    if (f.n < 1) return 0.0f;
    const float x = std::fmin(hi, std::fmax(lo, kmh));
    const double b = f.n >= 2 ? f.slope(2) : 0.0;
    const float y = static_cast<float>(f.intercept(std::isnan(b) ? 0.0 : b) + (std::isnan(b) ? 0.0 : b) * x);
    return y > 0.0f ? y : 0.0f;
  }
  float steadyDuty(const SpeedCfg& c, float kmh, float vin) const { return noLoadDuty(c, kmh, vin) + loadShare(c, kmh, vin); }

  // Pick up where the drum turns (rule 1, speedctl.h).
  void pickUp(const SpeedCfg& c, float vPick, float vin) {
    ramp = vPick > 0.0f ? vPick : 0.0f;
    plan_.reset(ramp);
    const float fTgt = c.forceN * c.ftgt;
    const float aModel = (fTgt - c.preloadN) * c.armM / c.jEffKgm2 * c.drumRadiusM * 3.6f;
    aLim_.reset(std::fmin(c.amax, std::fmax(0.0f, aModel)));
    duty = steadyDuty(c, ramp, vin);
    if (duty < 0.0f) duty = 0.0f;
    brokeLoose_ = false;
  }

  // One control round; returns the duty to send (>= 0).
  float step(const SpeedCfg& c, const SpeedIn& in) {
    presetDone = false;
    const float rampBefore = ramp;
    aRef = planReference(c, in);
    const float clamp = dutyClamp(c, in);

    // Feed-forward of the reference into the I part (2026-12-03), never below the no-load duty of
    // the actual speed going down (the supply takes nothing back).
    const float dFf = steadyDuty(c, ramp, in.vin) - steadyDuty(c, rampBefore, in.vin);
    const float ffActual = (in.actualKmh > 0.0f ? noLoadDuty(c, in.actualKmh, in.vin) : 0.0f);
    duty = dFf >= 0.0f ? duty + dFf : std::fmax(duty + dFf, std::fmin(duty, ffActual));
    const float vinA = in.vin > c.vinFloorV ? in.vin : c.vinFloorV;
    const float ffAcc = c.ff * accelDuty(aRef / 3.6f, c.jEffKgm2, c.drumRadiusM, c.rOhm, c.ktNmPerA, vinA);

    const float err = ramp - in.actualKmh;
    const float dTerm = std::isnan(in.dvdt) ? 0.0f : -c.kd * (in.dvdt - aRef);
    const bool settlingIn = aRef <= 0.0f && ramp >= in.target - c.rampAtTargetKmh && err > 0.0f
                            && !std::isnan(in.dvdt) && in.dvdt * c.settle > err;
    const float pTerm = c.kpp * err;
    float step = c.ki * err * in.dt;
    const float up = c.upPerS * in.dt;
    const float down = (duty > ffActual + c.upPerS * in.dt ? c.upPerS : c.downPerS) * in.dt;
    if (step > up) step = up;
    if (step < -down) step = -down;

    if (holdPreset(c, in, err, ffActual, clamp)) step = 0.0f;

    const bool saturated = (duty >= clamp - c.satEps) && err > 0.0f;
    const bool accelerating = aRef > 0.0f && in.actualKmh >= c.standstillKmh;
    if (wasStill_ && in.actualKmh >= c.standstillKmh) brokeLoose_ = true;
    if (brokeLoose_) {
      const float excess = duty - steadyDuty(c, ramp, in.vin);
      if (excess > 0.0f) duty -= std::fmin(excess, c.downPerS * in.dt);
      else               brokeLoose_ = false;
    }
    wasStill_ = in.actualKmh < c.standstillKmh;
    if (!saturated && !accelerating && !settlingIn) duty += step;
    if (duty > clamp) duty = clamp;
    if (duty < 0.0f) duty = 0.0f;
    float o = duty + ffAcc + pTerm + dTerm;
    if (o > clamp) o = clamp;
    if (o < 0.0f) o = 0.0f;
    out = o;
    return o;
  }

 private:
  struct Hold { float kmh = NAN, duty = NAN; };
  Hold    hold_[CTX_N][HOLD_N];
  uint8_t ctx_ = 0, next_[CTX_N] = {};
  bool    atTarget_ = false, wasStill_ = false, brokeLoose_ = false, capped_ = false;
  LimCtl  aLim_;
  Planner plan_;

  Hold* holdFind(const SpeedCfg& c, float kmh) {
    for (Hold& h : hold_[ctx_]) if (!std::isnan(h.kmh) && std::fabs(h.kmh - kmh) < c.holdMatchKmh) return &h;
    return nullptr;
  }
  Hold& holdSlot(const SpeedCfg& c, float kmh) {
    if (Hold* h = holdFind(c, kmh)) return *h;
    Hold& h = hold_[ctx_][next_[ctx_]];
    next_[ctx_] = (next_[ctx_] + 1) % HOLD_N;
    h = Hold(); h.kmh = kmh;
    return h;
  }

  // Planned reference: jerk-limited, below the acceleration limit trimmed along the force and supply
  // headroom, never more than the lead ahead of the drum. Returns the planned acceleration.
  float planReference(const SpeedCfg& c, const SpeedIn& in) {
    capped_ = false;
    if (ramp < in.target) {
      const float fN = accelForceN(in.cellN, in.imotA, c.ktNmPerA, c.armM, c.preloadN);
      const float fTgt = c.forceN * c.ftgt;
      const float h = accelHeadroom(fN, fTgt, supplyHeadroom(in.vin, c.vinSoftV, c.vinHoldV));
      const bool limiting = plan_.a + c.jerk * in.dt >= aLim_.val;
      aLim_.step(std::isnan(h) ? 0.0f : h, limiting, in.dt, c.aup, c.adown, c.amax);
      float lim = 1.0f;
      if (!(in.vin >= c.vinSoftV)) lim = (in.vin - c.vinHoldV) / (c.vinSoftV - c.vinHoldV);
      if (!std::isnan(fN) && fN > fTgt) lim = std::fmin(lim, (c.forceN - fN) / (c.forceN - fTgt));
      if (lim < 0.0f) lim = 0.0f;
      plan_.step(in.target, in.dt, aLim_.val * lim, c.jerk);
      const float lead = (in.actualKmh > 0.0f ? in.actualKmh : 0.0f) + c.lead;
      if (plan_.v > lead && lead < in.target) plan_.v = lead;
      ramp = plan_.v;
    } else if (ramp > in.target) {
      ramp -= c.amax * in.dt;
      if (ramp < in.target) ramp = in.target;
      plan_.reset(ramp);
    } else {
      plan_.a = 0.0f;
    }
    return plan_.a;
  }

  // Clamp from the no-load characteristic of the reference (rule 3), start window from standstill.
  float dutyClamp(const SpeedCfg& c, const SpeedIn& in) const {
    float clamp = noLoadDuty(c, ramp, in.vin) * c.clampFactor + c.clampOffset;
    clamp = startClamp(clamp, in.actualKmh, in.target, c.standstillKmh, c.startDuty);
    return clamp > c.maxDuty ? c.maxDuty : clamp;
  }

  // Hold preset on arrival at the target, learning while it holds. True when it preset.
  bool holdPreset(const SpeedCfg& c, const SpeedIn& in, float err, float ffNow, float clamp) {
    bool preset = false;
    const bool at = in.target > 0.0f && std::fabs(ramp - in.target) < c.rampAtTargetKmh;
    if (at && !atTarget_) {
      const Hold* h = holdFind(c, in.target);
      if (h && !std::isnan(h->duty) && h->duty >= ffNow && h->duty <= clamp) {
        presetFrom = duty; duty = h->duty; preset = presetDone = true;
      }
    }
    atTarget_ = at;
    if (at && std::fabs(err) < c.holdLearnKmh && !std::isnan(in.dvdt) && std::fabs(in.dvdt) < c.holdLearnDvdt) {
      Hold& h = holdSlot(c, in.target);
      h.duty = std::isnan(h.duty) ? duty : h.duty + (duty - h.duty) * std::fmin(1.0f, in.dt / c.holdTauS);
    }
    return preset;
  }
};

}  // namespace v1
