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

  float noLoadDuty(const SpeedCfg& c, float kmh, float vin) const {
    return kmh * c.rpmPerKmh / (c.noLoadRpmPerV * vinOf(c, vin));
  }
  // Duty that drives current amps at kmh.
  float duty(const SpeedCfg& c, float kmh, float amps, float vin) const {
    return noLoadDuty(c, kmh, vin) + c.rEffOhm * amps / vinOf(c, vin);
  }
  // Motor current to accelerate the drum at aKmhS.
  float accelA(const SpeedCfg& c, float aKmhS) const { return c.jEffKgm2 * aKmhS / 3.6f / c.drumRadiusM / c.ktNmPerA; }

  // Pick up where the drum turns (rule 1, speedctl.h): the output starts at the duty of the actual
  // speed and current, so nothing jumps.
  void pickUp(const SpeedCfg& c, float vPick, float vin, float imotA) {
    ramp = vPick > 0.0f ? vPick : 0.0f;
    plan_.reset(ramp);
    const float fTgt = c.forceN * c.ftgt;
    const float aModel = (fTgt - c.preloadN) * c.armM / c.jEffKgm2 * c.drumRadiusM * 3.6f;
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
    if (!atTop && !atBottom) iPart += c.ki * errI * in.dt;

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
    return o;
  }

 private:
  LimCtl  aLim_;
  Planner plan_;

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
      if (plan_.v > lead && lead < in.target) plan_.v = lead;   // waits for a drum that falls behind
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
};

}  // namespace calc
