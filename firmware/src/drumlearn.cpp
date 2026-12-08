#include "drumlearn.h"
#include <Arduino.h>
#include "calc/drumlearn.h"
#include "config.h"
#include "lift.h"
#include "settings.h"
#include "brake.h"
#include "speed.h"
#include "speedctl.h"
#include "state.h"

namespace drumlearn {
namespace {
calc::DrumLearn g_l;
uint32_t g_lastMs = 0;
const calc::DrumLearnCfg CFG{DRUMLEARN_KMH, DRUMLEARN_HOLD_S, RAMP_AT_TARGET_KMH, DRUMLEARN_TIMEOUT_S, DRUMLEARN_RUNS};

calc::DrumLearnIn input(float dt) {
  const float v = speedctl::kmh();
  // Standing: slow, nothing braking, the relays released and settled (a target before that is
  // refused, "Relays settling": 2026-12-08 live, the second run-up).
  const bool still = !(fabsf(isnan(v) ? 0.0f : v) >= STANDSTILL_KMH) && !speedctl::slowingDown() && !brake::active()
                     && (!brake::available() || brake::releasedForMs() >= RELAY_SETTLE_MS) && state::phase() == state::IDLE
                     && (!settings::liftOn() || lift::isUp());
  return {dt, isnan(v) ? 0.0f : v, still,
          speedctl::running(), speedctl::targetKmh(), speedctl::jFits(), state::phase() == state::FAULT};
}
}  // namespace

const char* start() {
  if (g_l.active()) return "Learning already";
  if (speedctl::driving() || !(speedctl::kmh() < STANDSTILL_KMH)) return "Stop first";
  if (state::phase() != state::IDLE) return "Run active";
  if (settings::liftOn()) lift::raise();   // the lift takes it up; the first run-up waits for it (input().still)
  else if (speed::channel(speed::CH_WHEEL).sinceMs < SPEED_STOP_US / 1000UL) return "Lift the wheel";
  g_lastMs = millis();
  g_l.start(input(0.0f));
  return nullptr;
}

void service() {
  if (!g_l.active()) return;
  const uint32_t now = millis();
  const float dt = (now - g_lastMs) / 1000.0f;
  g_lastMs = now;
  switch (g_l.step(CFG, input(dt))) {
    case calc::DrumLearn::DRIVE: if (!speedctl::setTargetKmh(CFG.kmh)) { g_l.phase = calc::DrumLearn::ABORTED; g_l.why = speedctl::lastRefusal(); } break;
    case calc::DrumLearn::STOP:  state::stopRun(); break;
    case calc::DrumLearn::COAST: state::coastRun(); break;
    default: break;
  }
}

bool active() { return g_l.active(); }

void status(int& phase, int& run, int& runs, const char*& why) {
  phase = g_l.active() ? 1 : g_l.phase == calc::DrumLearn::DONE ? 2 : g_l.phase == calc::DrumLearn::ABORTED ? 3 : 0;
  run = g_l.run + 1; runs = CFG.runs; why = g_l.why;
}

}  // namespace drumlearn
