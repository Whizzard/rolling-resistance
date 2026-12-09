#include "lift.h"

#include <Arduino.h>
#include <math.h>

#include "calc/lift.h"
#include "config.h"
#include "logger.h"
#include "revsrc.h"
#include "settings.h"
#include "speed.h"
#include "speedctl.h"

namespace lift {
namespace {

calc::Lift g_l;
bool g_jog = false;   // Setup test move: allowed without the lift chosen or a travel time (builder 2026-12-09)

void write(uint8_t pin, bool on) { digitalWrite(pin, (on != LIFT_RELAY_ACTIVE_LOW) ? HIGH : LOW); }
void out() {   // reversed in Setup: the relays swap roles instead of the actuator's wires (builder 2026-12-09)
  const bool r = settings::liftReversed();
  write(PIN_LIFT_UP, r ? g_l.relDown : g_l.relUp); write(PIN_LIFT_DOWN, r ? g_l.relUp : g_l.relDown);
}

bool move(calc::Lift::Dir d) {
  if (!settings::liftOn()) { logger::fail(settings::liftChosen() ? "Lift: travel time missing" : "Lift off (Setup)"); return false; }
  g_jog = false;
  g_l.command(d, millis());
  return true;
}

}  // namespace

void begin() {
  write(PIN_LIFT_UP, false); write(PIN_LIFT_DOWN, false);   // released before they are outputs
  pinMode(PIN_LIFT_UP, OUTPUT); pinMode(PIN_LIFT_DOWN, OUTPUT);
  out();
}

void service() {
  if (!settings::liftOn() && !g_jog && g_l.moving()) g_l.command(calc::Lift::STOP, millis());   // switched off in Setup
  // A test move without a travel time runs until Stop or LIFT_TRAVEL_MAX_S (the end switches stop the actuator).
  const float t = settings::liftTravelS();
  const calc::LiftCfg c{g_jog && !(t > 0.0f) ? LIFT_TRAVEL_MAX_S : t, LIFT_REVERSE_MS};
  const calc::Lift::Pos before = g_l.pos;
  g_l.step(c, millis());
  if (!g_l.moving()) g_jog = false;
  out();
  if (g_l.pos != before && (g_l.pos == calc::Lift::UP || g_l.pos == calc::Lift::DOWN))
    logger::note(g_l.pos == calc::Lift::UP ? "Wheel lifted" : "Wheel lowered");
}

bool jog(int8_t dir) {
  g_jog = true;
  g_l.command(dir > 0 ? calc::Lift::RAISE : calc::Lift::LOWER, millis());
  return true;
}
float runS() { return g_l.runMs(millis()) / 1000.0f; }
bool raise() { return move(calc::Lift::RAISE); }
bool lower() { return move(calc::Lift::LOWER); }
void stop()  { g_l.command(calc::Lift::STOP, millis()); out(); }

Pos  pos()    { return static_cast<Pos>(g_l.pos); }
bool isUp()   { return g_l.pos == calc::Lift::UP; }
bool isDown() { return g_l.pos == calc::Lift::DOWN; }
bool moving() { return g_l.moving(); }
uint32_t sinceDoneMs() { return millis() - g_l.doneMs; }

int8_t contact() {
  if (!(fabsf(revsrc::kmh()) >= LIFT_SEE_KMH)) return -1;
  // The circumference in the settings may be another wheel's (a new one is measured only in the
  // wizard spin-up): rolling = turning at a speed that makes a plausible wheel of it.
  const float wr = speed::wheelRevPerSec();
  if (!speedctl::wheelTurning() || !(wr > 0.0f)) return 0;
  const float u = fabsf(revsrc::kmh()) * KMH_TO_MS / wr;   // circumference the wheel would have on the drum
  return u >= WHEEL_CIRC_MIN_M && u <= WHEEL_CIRC_MAX_M ? 1 : 0;
}

}  // namespace lift
