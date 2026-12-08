#pragma once
// Learn a drum by itself (builder 2026-12-08): what the stand otherwise learns on the side, in one
// go. Wheel lifted, drum standing; then
//   runs times: run up to the learning speed, hold until the run-up measured the inertia (JFit) and
//               the marks had time to be counted (holdS at speed), then stop with the relays;
//   the last run-up coasts down freely instead: the idle loss comes from that coast-down.
// The sequencer only says what to do; drumlearn.cpp does it. Anything it did not ask for (a STOP, a
// new target, a fault) ends it. Arduino-free.
#include <cmath>

namespace calc {

struct DrumLearnCfg { float kmh, holdS, atKmh, timeoutS; int runs; };
struct DrumLearnIn {
  float dt, kmh;
  bool  still;      // drum stands
  bool  running;    // the speed control holds a target
  float target;     // the target it holds, km/h
  int   jFits;      // run-ups the inertia was measured in so far
  bool  fault;
};

class DrumLearn {
 public:
  enum Phase { OFF, UP, STOPPING, COASTING, DONE, ABORTED };
  enum Cmd { NONE, DRIVE, STOP, COAST };
  Phase phase = OFF;
  int   run = 0;                 // run-up under way, 0-based
  const char* why = "";          // why it ended early

  void start(const DrumLearnIn& in) { phase = UP; run = 0; t_ = 0.0f; at_ = 0.0f; fits0_ = in.jFits; sent_ = false; why = ""; }
  bool active() const { return phase == UP || phase == STOPPING || phase == COASTING; }

  Cmd step(const DrumLearnCfg& c, const DrumLearnIn& in) {
    if (!active()) return NONE;
    if (in.fault) return end("fault");
    t_ += in.dt;
    if (t_ > c.timeoutS) return end("timeout");
    switch (phase) {
      case UP:
        if (!sent_) { if (!in.still) return NONE; sent_ = true; return DRIVE; }   // e.g. the wheel lift still on its way up
        if (!in.running || std::fabs(in.target - c.kmh) > 0.01f) return end("stopped");
        if (in.kmh >= c.kmh - c.atKmh) at_ += in.dt;
        if (in.jFits > fits0_ && at_ >= c.holdS) { next(run + 1 < c.runs ? STOPPING : COASTING); return run + 1 < c.runs ? STOP : COAST; }
        return NONE;
      case STOPPING:
      case COASTING:
        if (in.running) return end("driven");
        if (!in.still) return NONE;
        if (phase == COASTING) { phase = DONE; return NONE; }
        run++; fits0_ = in.jFits; next(UP);
        return NONE;
      default: return NONE;
    }
  }

 private:
  float t_ = 0.0f, at_ = 0.0f;
  int   fits0_ = 0;
  bool  sent_ = false;
  void next(Phase p) { phase = p; t_ = 0.0f; at_ = 0.0f; sent_ = false; }
  Cmd  end(const char* w) { phase = ABORTED; why = w; return NONE; }
};

}  // namespace calc
