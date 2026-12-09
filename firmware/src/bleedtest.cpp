#include "bleedtest.h"

#include <Arduino.h>
#include <math.h>

#include "bleeder.h"
#include "config.h"
#include "evlog.h"
#include "logger.h"
#include "revsrc.h"
#include "run.h"
#include "settings.h"
#include "state.h"
#include "tirepressure.h"
#include "wheel.h"

namespace bleedtest {
namespace {
Phase g_ph = IDLE;
float g_delta = NAN, g_target = NAN;
uint32_t g_ms = 0;          // phase start
bool g_atSpeed = false;
uint32_t g_speedMs = 0;     // when BLEED_KMH was reached (wait for the AirSpy from there)
bleeder::Doser g_d;

void finish() {
  bleeder::zero();
  if (state::phase() == state::HOLD) state::stopRun();
  g_ph = IDLE;
}
}  // namespace

bool start(float delta) {
  if (g_ph != IDLE) { logger::fail("Test running"); return false; }
  if (run::busy()) { logger::fail("Run active"); return false; }
  if (state::phase() != state::IDLE) { logger::fail("Drum busy"); return false; }
  if (!bleeder::positionsKnown()) { logger::fail("Teach rest and press first"); return false; }
  if (!(delta > 0.0f)) { logger::fail("Pressure drop implausible"); return false; }
  if (!state::startHold(BLEED_KMH)) return false;
  g_delta = delta; g_target = NAN; g_atSpeed = false; g_ms = millis(); g_ph = SPIN;
  evlog::add("event bleedtest start delta=%.2f", delta);
  logger::note("Bleed test");
  return true;
}

void stop() {
  if (g_ph == IDLE) return;
  evlog::add("event bleedtest stop");
  finish();
  logger::note("Bleed test stopped");
}

void service() {
  if (g_ph == IDLE) return;
  const uint32_t now = millis();
  if (state::phase() != state::HOLD) { bleeder::zero(); g_ph = IDLE; logger::fail("Bleed test: drum stopped"); return; }
  const float bar = tirepressure::liveBar();
  if (g_ph == SPIN) {
    if (!g_atSpeed) {
      if (!state::liftStaging() && fabsf(revsrc::kmh() - BLEED_KMH) < SPEED_TOLERANCE_KMH) { g_atSpeed = true; g_speedMs = now; }
      else if (now - g_ms >= SETTLE_GIVEUP_MS) { finish(); logger::fail("Bleed test: speed not reached"); }
      return;
    }
    if (isnan(bar)) {   // the AirSpy reports only while the wheel turns
      if (now - g_speedMs >= BLEED_WAIT_MAX_MS) { finish(); logger::fail("Bleed test: no AirSpy value"); }
      return;
    }
    g_target = bar - g_delta;
    if (g_target < BLEED_MIN_END_BAR) { finish(); logger::fail("Bleed test: target below the lowest end pressure"); return; }
    g_d.arm(g_target, BLEED_WIN_BAR, now, calc::bleedVolumeM3(settings::runMeta().etrto), NAN);
    g_ph = DOSE;
    return;
  }
  const int8_t r = g_d.step(now, wheel::revCount(), bar);
  const calc::Bleed& b = g_d.b;
  if (g_d.judged != calc::BLEED_WAIT)
    evlog::add("event bleedtest try=%u turns=%u bar=%.3f target=%.2f out=%u vol=%.4g c=%.4g", b.tries, b.turns, bar, b.target,
               static_cast<unsigned>(g_d.judged), b.vol, b.c);
  if (r > 0) { finish(); logger::note("Bleed test: target reached"); }
  else if (r < 0) { finish(); char w[64]; snprintf(w, sizeof(w), "Bleed test: %s", g_d.why); logger::fail(w); }
}

Phase phase() { return g_ph; }
float target() { return g_target; }
uint8_t doserPhase() { return g_ph == DOSE ? g_d.ph : 0; }

}  // namespace bleedtest
