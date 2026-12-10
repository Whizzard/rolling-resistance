#include "bleedtest.h"

#include <Arduino.h>
#include <math.h>

#include "bleeder.h"
#include "config.h"
#include "evlog.h"
#include "logger.h"
#include "notify.h"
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
// Something went wrong: valve released, drum stopped, a push so somebody looks (builder 2026-12-09).
void giveUp(const char* why) {
  finish();
  char w[80]; snprintf(w, sizeof(w), "Bleed test: %s", why);
  logger::fail(w);
  evlog::add("event bleedtest giveup why=%s", why);
  notify::send(notify::URGENT, "warning", "Bleed test stopped", "%s", why);
}
}  // namespace

bool start(float delta) {
  if (g_ph != IDLE) { logger::fail("Test running"); return false; }
  if (run::busy()) { logger::fail("Run active"); return false; }
  if (bleeder::shooting()) { logger::fail("Bleed running"); return false; }
  if (state::phase() != state::IDLE) { logger::fail("Drum busy"); return false; }
  if (!bleeder::positionsKnown()) { logger::fail("Teach rest and press first"); return false; }
  if (!(delta > 0.0f)) { logger::fail("Pressure drop implausible"); return false; }
  bleeder::zero();   // left pressed from Setup or Manual: rest before the drum starts
  if (!state::startHold(BLEED_KMH)) return false;
  g_delta = delta; g_target = NAN; g_atSpeed = false; g_ms = millis(); g_ph = SPIN;
  evlog::add("event bleedtest start delta=%.2f", delta);
  logger::note("Bleed test");
  return true;
}

void stop() {   // by the operator: no push
  if (g_ph == IDLE) return;
  evlog::add("event bleedtest stop");
  finish();
  logger::note("Bleed test stopped");
}

void service() {
  if (g_ph == IDLE) return;
  const uint32_t now = millis();
  if (state::phase() != state::HOLD) {   // the state machine's own stop (fault, lift) is a failure, the operator's STOP not
    const char* w = state::stopWhy();
    if (w || state::phase() == state::FAULT) giveUp(w ? w : "drum fault");
    else { bleeder::zero(); g_ph = IDLE; evlog::add("event bleedtest stop"); logger::note("Bleed test stopped"); }
    return;
  }
  const float bar = tirepressure::liveBar();
  if (g_ph == SPIN) {
    if (!g_atSpeed) {
      if (!state::liftStaging() && fabsf(revsrc::kmh() - BLEED_KMH) < SPEED_TOLERANCE_KMH) { g_atSpeed = true; g_speedMs = now; }
      else if (now - g_ms >= SETTLE_GIVEUP_MS) giveUp("speed not reached");
      return;
    }
    if (isnan(bar)) {   // the AirSpy reports only while the wheel turns
      if (now - g_speedMs >= BLEED_WAIT_MAX_MS) giveUp(calc::bleedWhy(calc::BLEED_NO_SENSOR));
      return;
    }
    g_target = bar - g_delta;
    if (g_target < BLEED_MIN_END_BAR) { giveUp("target below the lowest end pressure"); return; }
    g_d.arm(g_target, BLEED_WIN_BAR, now, calc::bleedVolumeM3(settings::runMeta().etrto), NAN, g_delta * BLEED_UNDER_STEP);
    g_ph = DOSE;
    return;
  }
  const int8_t r = g_d.step(now, bar);
  const calc::Bleed& b = g_d.b;
  if (g_d.judged != calc::BLEED_WAIT)
    evlog::add("event bleedtest try=%u turns=%u bar=%.3f target=%.2f out=%u vol=%.4g c=%.4g", b.tries, b.turns, bar, b.target,
               static_cast<unsigned>(g_d.judged), b.vol, b.c);
  if (r > 0) {
    finish(); logger::note("Bleed test: target reached");
    notify::send(notify::NORMAL, "white_check_mark", "Bleed test done", "%.2f bar (target %.2f), %u doses", bar, g_target, b.tries);
  } else if (r < 0) giveUp(g_d.why);
}

Phase phase() { return g_ph; }
float target() { return g_target; }
uint8_t doserPhase() { return g_ph == DOSE ? g_d.ph : 0; }
float startBar() { return g_target + g_delta; }
const bleeder::Doser& doser() { return g_d; }
uint32_t phaseS() { return (millis() - (g_ph == DOSE ? g_d.b.waitMs : g_ms)) / 1000; }

}  // namespace bleedtest
