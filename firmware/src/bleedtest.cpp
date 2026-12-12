#include "bleedtest.h"

#include <Arduino.h>
#include <math.h>

#include "bleeder.h"
#include "config.h"
#include "evlog.h"
#include "logger.h"
#include "notify.h"
#include "rawlog.h"
#include "revsrc.h"
#include "run.h"
#include "settings.h"
#include "state.h"
#include "tirepressure.h"
#include "wheel.h"

namespace bleedtest {
namespace {
Phase g_ph = IDLE;
float g_start = NAN, g_end = NAN, g_step = NAN, g_win = NAN;   // as entered (g_start NAN = as is)
float g_bar0 = NAN;         // AirSpy at the start
float g_nom = NAN;          // nominal pressure reached so far (as run.cpp nomBar)
float g_c = NAN;            // valve constant of this test, carried from stage to stage (as run.cpp seriesCM3)
float g_target = NAN;
bool g_pre = false;         // going down to the start pressure
uint8_t g_stage = 0;
uint32_t g_ms = 0;          // phase start
bool g_atSpeed = false;
uint32_t g_speedMs = 0;     // when BLEED_KMH was reached (wait for the AirSpy from there)
bool g_rawOurs = false;     // the raw log was started by this test
bleeder::Doser g_d;

void note(const char* fmt, ...) {   // raw log and events.log alike
  char t[160]; va_list a; va_start(a, fmt); vsnprintf(t, sizeof(t), fmt, a); va_end(a);
  rawlog::text(t); evlog::add("%s", t);
}
void finish() {
  bleeder::zero();
  if (state::phase() == state::HOLD) state::stopRun();
  g_ph = IDLE;
  if (g_rawOurs && rawlog::manual()) rawlog::stop();   // it drains the rest (the drum's run-down) by itself
  g_rawOurs = false;
}
// Something went wrong: valve released, drum stopped, a push so somebody looks (builder 2026-12-09).
void giveUp(const char* why) {
  note("event bleedtest giveup stage=%u bar=%.3f why=%s", g_stage, tirepressure::liveBar(), why);
  char w[80]; snprintf(w, sizeof(w), "Bleed test: %s", why);
  finish();
  logger::fail(w);
  notify::send(notify::URGENT, "warning", "Bleed test stopped", "%s", why);
}
// The next dose loop: the start pressure first, else the next stage; false = the end is reached.
bool armNext(uint32_t now) {
  if (g_pre) g_target = g_start;
  else if (calc::bleedMore(g_nom, g_end, g_win)) g_target = calc::bleedNext(g_nom, g_end, g_step, g_win);
  else return false;
  g_d.arm(g_target, g_win, now, calc::bleedVolumeM3(settings::runMeta().etrto), g_c, g_step * BLEED_UNDER_STEP);
  note("event bleedtest stage=%u pre=%d nom=%.2f target=%.2f vol=%.4g c=%.4g", g_stage, g_pre ? 1 : 0, g_nom, g_target, g_d.b.vol, g_c);
  return true;
}
}  // namespace

bool start(float startBar, float endBar, float stepBar, float winBar) {
  if (g_ph != IDLE) { logger::fail("Test running"); return false; }
  if (run::busy()) { logger::fail("Run active"); return false; }
  if (bleeder::shooting()) { logger::fail("Bleed running"); return false; }
  if (state::phase() != state::IDLE) { logger::fail("Drum busy"); return false; }
  if (!bleeder::positionsKnown()) { logger::fail("Teach rest and press first"); return false; }
  if (!(startBar > 0.0f)) startBar = NAN;
  // The plan checked as the run checks it (run.cpp), from the start pressure or the last reading.
  const float from = isnan(startBar) ? tirepressure::liveBar() : startBar;
  if (isnan(from)) { logger::fail("Tire pressure missing"); return false; }
  if (const char* e = calc::bleedPlanError(from, endBar, stepBar, winBar, calc::BLEED_LIM)) { logger::fail(e); return false; }
  bleeder::zero();   // left pressed from Setup or Manual: rest before the drum starts
  g_rawOurs = !rawlog::active() && rawlog::start();
  if (!state::startHold(BLEED_KMH)) { if (g_rawOurs) rawlog::stop(); g_rawOurs = false; return false; }
  g_start = startBar; g_end = endBar; g_step = stepBar; g_win = winBar;
  g_bar0 = g_nom = g_c = g_target = NAN; g_pre = false; g_stage = 0;
  g_atSpeed = false; g_ms = millis(); g_ph = SPIN;
  note("event bleedtest start start=%.2f end=%.2f step=%.2f win=%.2f under=%.2f kmh=%.1f etrto=%s raw=%d", startBar, endBar, stepBar, winBar,
       stepBar * BLEED_UNDER_STEP, BLEED_KMH, settings::runMeta().etrto, rawlog::active() ? 1 : 0);
  logger::note("Bleed test");
  return true;
}

void stop() {   // by the operator: no push
  if (g_ph == IDLE) return;
  note("event bleedtest stop stage=%u bar=%.3f", g_stage, tirepressure::liveBar());
  finish();
  logger::note("Bleed test stopped");
}

void service() {
  if (g_ph == IDLE) return;
  const uint32_t now = millis();
  if (state::phase() != state::HOLD) {   // the state machine's own stop (fault, lift) is a failure, the operator's STOP not
    const char* w = state::stopWhy();
    if (w || state::phase() == state::FAULT) giveUp(w ? w : "drum fault");
    else stop();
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
    g_bar0 = bar;
    // As the run (run.cpp startFirst): above the start pressure's window down to it first; the series
    // counts from the start pressure, or from the reading without one.
    if (!isnan(g_start) && g_start > bar + g_win) { giveUp("start pressure above the tire's"); return; }
    g_pre = !isnan(g_start) && bar > g_start + g_win;
    g_nom = isnan(g_start) ? bar : g_start;
    if (!armNext(now)) { giveUp("nothing to let out"); return; }
    g_ph = DOSE;
    return;
  }
  const int8_t r = g_d.step(now, bar);
  if (g_d.judged != calc::BLEED_WAIT) { g_d.log(bar, "bleedtest"); g_c = g_d.b.c; }
  if (r < 0) { giveUp(g_d.why); return; }
  if (r == 0) return;
  note("event bleedtest reached stage=%u pre=%d bar=%.3f target=%.2f doses=%u", g_stage, g_pre ? 1 : 0, bar, g_target, g_d.b.tries);
  if (g_pre) g_pre = false;
  else { g_nom = g_target; g_stage++; }
  if (armNext(now)) return;
  note("event bleedtest done stages=%u bar=%.3f end=%.2f", g_stage, bar, g_end);
  finish(); logger::note("Bleed test: end reached");
  notify::send(notify::NORMAL, "white_check_mark", "Bleed test done", "%.2f bar (end %.2f), %u stages", bar, g_end, g_stage);
}

Phase phase() { return g_ph; }
float target() { return g_target; }
uint8_t doserPhase() { return g_ph == DOSE ? g_d.ph : 0; }
float startBar() { return g_bar0; }
float endBar() { return g_end; }
uint8_t stage() { return g_stage; }
bool pre() { return g_pre; }
const bleeder::Doser& doser() { return g_d; }
uint32_t phaseS() { return (millis() - (g_ph == DOSE ? g_d.b.waitMs : g_ms)) / 1000; }

}  // namespace bleedtest
