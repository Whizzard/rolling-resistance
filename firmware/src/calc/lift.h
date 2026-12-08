#pragma once
// Wheel lift by linear actuator, relay logic (lift.h, builder 2026-12-08). Two relays reverse the
// actuator's polarity; never both pulled in, and between the two directions both stay released for
// reverseMs. The actuator has no position output and stops on its own end switches: a move counts
// as done after travelS + bufferS. A move stopped half-way leaves HALTED (position unknown); the next
// move then runs the full time again. Arduino-free, host tests in test_calc.
#include <cstdint>

namespace calc {

struct LiftCfg { float travelS, bufferS; uint32_t reverseMs; };

class Lift {
 public:
  enum Pos : uint8_t { UNKNOWN, UP, DOWN, RAISING, LOWERING, HALTED };
  enum Dir : int8_t { STOP = 0, RAISE = 1, LOWER = -1 };

  Pos pos = UNKNOWN;
  bool relUp = false, relDown = false;   // outputs
  uint32_t doneMs = 0;                   // when the last move ended (by time)

  void command(Dir d, uint32_t now) {
    if (d == STOP) {
      if (want_ != STOP || relUp || relDown) { if (pos == RAISING || pos == LOWERING) pos = HALTED; }
      want_ = STOP;
      if (relUp || relDown) offMs_ = now;
      relUp = relDown = false;
      return;
    }
    if ((d == RAISE && pos == UP) || (d == LOWER && pos == DOWN)) return;   // already there
    if (d == want_) return;                                                 // already on the way
    if (relUp || relDown) { relUp = relDown = false; offMs_ = now; }        // reversing: release first
    want_ = d;
    pos = d == RAISE ? RAISING : LOWERING;
  }

  void step(const LiftCfg& c, uint32_t now) {
    if (want_ == STOP) { relUp = relDown = false; return; }
    bool& on = want_ == RAISE ? relUp : relDown;
    bool& other = want_ == RAISE ? relDown : relUp;
    if (other) { other = false; offMs_ = now; return; }
    if (!on) {
      if (now - offMs_ >= c.reverseMs) { on = true; moveMs_ = now; }
      return;
    }
    const float s = c.travelS + c.bufferS;
    if (!(s > 0.0f) || now - moveMs_ >= static_cast<uint32_t>(s * 1000.0f)) {
      on = false; offMs_ = now; doneMs = now;
      pos = want_ == RAISE ? UP : DOWN;
      want_ = STOP;
    }
  }
  bool moving() const { return want_ != STOP; }

 private:
  Dir want_ = STOP;
  uint32_t offMs_ = 0, moveMs_ = 0;
};

}  // namespace calc
