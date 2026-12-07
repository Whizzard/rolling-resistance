#pragma once
// The speed loop proper (2026-12-07): planned reference, duty clamp, feed-forward and PI. Out of
// speedctl.cpp so that it runs on the host against a plant model (test/test_speedloop); speedctl.cpp
// keeps the hardware around it: controller data, coasting and relay descent, emergency-stop and stall
// detection, crawl, breakaway.
//
// THE MODEL. The motor in duty mode: duty * Vin = back-EMF + R_eff * I, back-EMF from the measured
// no-load characteristic, torque kt * I. To hold the drum at v and accelerate it at a the drive needs
//     I = (J * alpha + M_load) / kt,   duty = (emf(v) + R_eff * I) / Vin.
// J * alpha comes from the plan, M_load from the motor current itself: kt * I - J * alpha_measured,
// low-passed. So the feed-forward carries the load whatever drum, wheel or tire is on, and the I part
// only corrects what the model gets wrong.
//
// Until 2026-12-07 the load came from learned hold duties per mode, and four conditions froze the I
// part (ramp, settling, breakaway pull-down, hold preset). A drum heavier than learned stuck 1.1 km/h
// below the target for good. Now nothing freezes the I part except the clamp it already sits on.
//
// Arduino-free: every measurement comes in through SpeedIn, every constant through SpeedCfg.
#include <algorithm>
#include <cmath>
#include <stdint.h>
#include "accel.h"
#include "start.h"

namespace calc {

struct SpeedCfg {
  // tuned on the stand (tune.h)
  float ki, kpp, jerk, amax, ftgt, aup, adown, lead;
  float loadFf;                        // share of the measured load in the feed-forward, < 1 (stability)
  // drive and drum
  float noLoadRpmPerV, vinFloorV;      // MOTOR_NO_LOAD_RPM_PER_V, NOLOAD_VIN_FLOOR_V
  float rpmPerKmh;                     // drum rpm per km/h at the surface: 60 / 3.6 / U
  float drumRadiusM, jEffKgm2;         // U / 2 pi; inertia the drive accelerates
  float rEffOhm, ktNmPerA, armM;       // duty-to-current resistance, torque constant, torque arm
  float loadTauS, lagS;                // load estimate low-pass; measurement lag taken off the I error
  float dvdtMinKmh;                    // below this the mark dv/dt is no measurement (a mark every 0.5 s)
  float iHoldKmhS;                     // planned acceleration at which the I part holds in full
  float jFitHoldS, jFitAvgS, jFitMinKmh, jScaleMin, jScaleMax;   // inertia from the run-up (JFit)
  // limits
  float clampFactor, clampOffset, startDuty, maxDuty;
  float upPerS, downPerS;              // output change per second: up; down near the no-load duty (rule 2)
  float standstillKmh;
  float forceN, preloadN, vinSoftV, vinHoldV;
};

struct SpeedIn {
  float dt;          // s
  float target;      // km/h
  float actualKmh;   // controller speed plus the learned mark offset
  float dvdt;        // km/h/s from the drum marks, NAN without
  float vin;         // V
  float cellN;       // absolute arm force from the cell (with preload), NAN without
  float imotA;       // motor current, A
};

class SpeedLoop {
 public:
  float ramp = 0.0f;       // ramped inner setpoint, km/h
  float iPart = 0.0f;      // integral part, duty
  float loadA = 0.0f;      // load current estimate, A
  float ff = 0.0f;         // feed-forward of the last round, duty
  float out = 0.0f;        // last output
  float aRef = 0.0f;       // planned acceleration, km/h/s
  float jScale = 1.0f;     // measured inertia over the assumed one; kept from one run-up to the next
  int   jFits = 0;         // run-ups the inertia was measured in

  float noLoadDuty(const SpeedCfg& c, float kmh, float vin) const {
    return kmh * c.rpmPerKmh / (c.noLoadRpmPerV * vinOf(c, vin));
  }
  // Duty that drives current amps at kmh.
  float duty(const SpeedCfg& c, float kmh, float amps, float vin) const {
    return noLoadDuty(c, kmh, vin) + c.rEffOhm * amps / vinOf(c, vin);
  }
  // Motor current to accelerate the drum at aKmhS.
  float accelA(const SpeedCfg& c, float aKmhS) const { return jScale * c.jEffKgm2 * aKmhS / 3.6f / c.drumRadiusM / c.ktNmPerA; }
  float jKgm2(const SpeedCfg& c) const { return jScale * c.jEffKgm2; }

  // Pick up where the drum turns (rule 1, speedctl.h): the output starts at the duty of the actual
  // speed and current, so nothing jumps.
  void pickUp(const SpeedCfg& c, float vPick, float vin, float imotA) {
    ramp = vPick > 0.0f ? vPick : 0.0f;
    plan_.reset(ramp);
    const float fTgt = c.forceN * c.ftgt;
    const float aModel = (fTgt - c.preloadN) * c.armM / jKgm2(c) * c.drumRadiusM * 3.6f;
    aLim_.reset(std::fmin(c.amax, std::fmax(0.0f, aModel)));
    loadA = ramp >= c.standstillKmh && imotA > 0.0f ? imotA : 0.0f;
    iPart = 0.0f;
    out = duty(c, ramp, c.loadFf * loadA, vin);
  }

  // One control round; returns the duty to send (>= 0).
  float step(const SpeedCfg& c, const SpeedIn& in) {
    aRef = planReference(c, in);
    // The mark dv/dt only where marks come often enough (2026-12-07-2015: 0 to 3.3 km/h on the first
    // marks). No D term on it since that run: it took 0.04 off the duty at breakaway, the drum stuck
    // again, and the arm hit the force limit; the planned reference and the feed-forward do its job.
    const float dvdt = in.actualKmh >= c.dvdtMinKmh ? in.dvdt : NAN;

    // Load estimate: what the current does beyond accelerating the drum, low-passed. Only while it
    // rolls: standing, the current fights stiction, which is gone once it turns. Held, not dropped,
    // when the drum sticks again, and never taken over in one step: nothing jumps at the threshold.
    if (in.actualKmh >= c.standstillKmh) {
      const float l = std::fmax(0.0f, in.imotA - accelA(c, std::isnan(dvdt) ? aRef : dvdt));
      loadA += (l - loadA) * std::fmin(1.0f, in.dt / c.loadTauS);
    }

    ff = duty(c, ramp, accelA(c, aRef) + c.loadFf * loadA, in.vin);
    const float err = ramp - in.actualKmh;
    const float errI = ramp - aRef * c.lagS - in.actualKmh;   // the drum lags the plan by the measurement
    // The clamp guards against the I part running away (rule 3); the measured load is no runaway,
    // so it sits above the feed-forward too (else a heavy wheel had no reserve left to accelerate).
    const float clamp = std::fmin(c.maxDuty, std::fmax(dutyClamp(c, in), ff + c.clampOffset));
    // Never below the no-load duty of the actual speed: below it the motor regenerates, and the
    // supply takes nothing back (docs/07-safety.md §3.2d).
    const float floor = in.actualKmh > 0.0f ? std::fmin(clamp, noLoadDuty(c, in.actualKmh, in.vin)) : 0.0f;

    const float want = ff + iPart + c.kpp * err;
    // Anti-windup only: no integration into a limit it already presses against.
    const bool atTop = want >= clamp && errI > 0.0f, atBottom = want <= floor && errI < 0.0f;
    // The I part takes what the drum misses at a steady reference; while the plan accelerates it
    // holds, in proportion to the planned acceleration: an error then is mostly a wrong inertia, in
    // proportion to the acceleration, and an I part that took it would be wrong the moment the drum
    // arrives (2026-12-07 live, drum 2.0 lifted: J 1.6 against 1.82 assumed, the I part ran to -0.03
    // over the run-up, the drum hung 0.5 km/h below, then went 0.6 over). The inertia itself is
    // measured in the run-up (JFit). It holds only while the plan accelerates, so it is back in full
    // as the plan arrives -- unlike the freezes before 2026-12-07.
    // Not while the plan waits for a drum that falls behind (lead): then torque is missing, not
    // inertia, and a hold there would be the freeze of before 2026-12-07.
    const float w = aRef > 0.0f && !waits_ ? std::fmin(1.0f, aRef / c.iHoldKmhS) : 0.0f;
    if (!atTop && !atBottom) iPart += c.ki * errI * in.dt * (1.0f - w);
    float o = ff + iPart + c.kpp * err;
    // Rule 2: down only slowly once near the no-load duty of the actual speed -- below it the motor
    // regenerates; above it, it only drives less, and may fall as fast as it rises.
    const float up = c.upPerS * in.dt;
    const float down = (out > floor + up ? c.upPerS : c.downPerS) * in.dt;
    if (o > out + up) o = out + up;
    if (o < out - down) o = out - down;
    if (o > clamp) o = clamp;
    if (o < floor) o = floor;
    if (o < 0.0f) o = 0.0f;
    out = o;
    fitInertia(c, in);
    return o;
  }

 private:
  LimCtl  aLim_;
  Planner plan_;
  bool    waits_ = false;   // the plan was held back by the lead this round

  // JFit: the inertia measured in every run-up, from the momentum it took. From the mark dv/dt floor
  // on, the motor current is summed up, and once more over the last seconds of a hold after the plan
  // arrived. With a load L that stays the same, both are momentum plus load:
  //     kt * int I = J * dw + L * T,   kt * int_hold I = J * dw_hold + L * T_hold,
  // so  J = kt * (int I - T / T_hold * int_hold I) / (dw - T / T_hold * dw_hold).
  // The hold need not be settled: what it still gains comes off (it took 6 % off J in the sim).
  // No derivative: the mark dv/dt read 7 % high in the run-up of the sim and gave J 8 % low as a line
  // of current against it. 2026-12-07 live, drum 2.0 lifted: 5.5 A at 2.0 km/h/s, 0.4 A at rest,
  // J 1.6. The load at lower speeds is taken as the one at the target (lifted 0.09 to 0.22 Nm, about
  // 3 % of J; with the wheel a little more, and J a little high).
  float fitIntA_ = 0.0f, fitT0_ = 0.0f, fitV0_ = 0.0f, arrivedS_ = 0.0f, holdInt_ = 0.0f, holdT_ = 0.0f, holdV0_ = 0.0f;
  bool fitOpen_ = false, fitStarted_ = false;

  void fitInertia(const SpeedCfg& c, const SpeedIn& in) {
    if (ramp < in.target - 1e-3f) {                       // a run-up: (re)open the fit
      if (!fitOpen_) { fitOpen_ = true; fitStarted_ = false; }
      arrivedS_ = 0.0f;
    } else if (fitOpen_) {
      arrivedS_ += in.dt;
    }
    if (!fitOpen_) return;
    if (!fitStarted_) {
      if (in.actualKmh < c.dvdtMinKmh || arrivedS_ > 0.0f) return;
      fitStarted_ = true; fitIntA_ = 0.0f; fitT0_ = 0.0f; fitV0_ = in.actualKmh; holdInt_ = holdT_ = 0.0f;
    }
    fitIntA_ += in.imotA * in.dt; fitT0_ += in.dt;
    if (arrivedS_ >= c.jFitHoldS - c.jFitAvgS) {
      if (holdT_ == 0.0f) holdV0_ = in.actualKmh;
      holdInt_ += in.imotA * in.dt; holdT_ += in.dt;
    }
    if (arrivedS_ < c.jFitHoldS) return;
    fitOpen_ = false;
    const float dv = in.actualKmh - fitV0_;
    if (!(dv >= c.jFitMinKmh) || !(holdT_ > 0.0f)) return;      // too short a run-up
    const float k = fitT0_ / holdT_;
    const float dw = (dv - k * (in.actualKmh - holdV0_)) / 3.6f / c.drumRadiusM;
    if (!(dw > 0.0f)) return;
    const float j = c.ktNmPerA * (fitIntA_ - k * holdInt_) / dw;
    jScale = std::fmin(c.jScaleMax, std::fmax(c.jScaleMin, j / c.jEffKgm2));
    jFits++;
  }

  static float vinOf(const SpeedCfg& c, float vin) { return vin > c.vinFloorV ? vin : c.vinFloorV; }

  // Planned reference: jerk-limited, below the acceleration limit trimmed along the force and supply
  // headroom (2026-11-28 / 12-03 / 12-04), never more than the lead ahead of the drum. Returns the
  // planned acceleration, km/h/s.
  float planReference(const SpeedCfg& c, const SpeedIn& in) {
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
      waits_ = plan_.v > lead && lead < in.target;
      if (waits_) plan_.v = lead;   // waits for a drum that falls behind
      ramp = plan_.v;
    } else if (ramp > in.target) {
      waits_ = false;
      ramp -= c.amax * in.dt;
      if (ramp < in.target) ramp = in.target;
      plan_.reset(ramp);
    } else {
      waits_ = false;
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
};

}  // namespace calc
