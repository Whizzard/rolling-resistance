#pragma once
//
// ARM PENDULUM (builder 2026-12-16): the second way to J_wheel beside the bifilar pendulum (pendulum.h). An arm
// with a weight on its own bearing about the wheel axis, the wheel clamped to it; a magnet on the arm passes the
// wheel Hall at rest. Here: the wheel input's edges (speed.h armCapture) into passes and swings, the shared
// measurement (calc::pend::Auto with calc::arm::LIMITS), the three runs and J (calc/armpend.h).
//
//   slot 0  empty arm, in Setup: T0 -> J_arm = M T0^2 / 4 pi^2, stored with "use" (settings::setArmT0)
//   slot 1  wheel, valve down  } step 1: J_wheel from both, 1/T^2 averaged
//   slot 2  wheel, valve up    }
//
// Only outside a run or in its step 1 (run::pendulumOk), like the bifilar one. Asked for by the UI; without a
// request for PEND_REQ_TIMEOUT_MS the wheel input goes back to counting revolutions.
//
#include <Arduino.h>

namespace armpend {

enum Slot : uint8_t { S_ARM = 0, S_DOWN, S_UP, S_N };

void request(bool on);               // web task
void measure(uint8_t slot);          // web task: forget the swings and that slot's result, measure it
void stop();                         // web task
void clearWheel();                   // web task: forget the wheel's two results (a new wheel)
bool useArm();                       // web task: the empty arm's result into the settings; false without one
// web task: J_wheel of the two valve positions and its uncertainty, and the J of each position alone; false without both
bool wheelJ(float& j, float& u, float& jDown, float& jUp);
void service();                      // main loop
void json(char* buf, size_t len);    // web task; also counts as a request that keeps it on

}  // namespace armpend
