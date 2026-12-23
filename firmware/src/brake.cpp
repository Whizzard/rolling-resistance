#include "brake.h"

#include "config.h"
#include "logger.h"
#include "bleedtest.h"
#include "drumlearn.h"
#include "evlog.h"
#include "relaytest.h"
#include "revsrc.h"
#include "run.h"
#include "speedctl.h"
#include "vesc/vesc.h"

namespace brake {
namespace {

enum St : uint8_t { RELEASED, PENDING, ENGAGED, IDLE_OFF };
St       g_st = ENGAGED;
uint32_t g_sinceMs = 0, g_releasedMs = 0, g_stillMs = 0, g_restMs = 0;   // g_restMs: at rest since (0 = not)

void setPin(bool release) { digitalWrite(PIN_BRAKE_RELEASE, release ? HIGH : LOW); }

}  // namespace

void begin() {
  pinMode(PIN_BRAKE_RELEASE, OUTPUT);
  setPin(false);                       // as at reset: braked
  g_st = ENGAGED; g_sinceMs = millis();
  if (RELAY_BRAKE_WIRED) g_st = IDLE_OFF;   // idle drop from the start: a drive pulls them in (brake.h)
}

bool available() { return RELAY_BRAKE_WIRED; }

// Descent during a run (speedctl): energise the relays again BEFORE standstill, ONCE per
// setpoint. The controller is released (N2); the contacts open the short under current.
void releaseEarly() {
  if (!RELAY_BRAKE_WIRED || g_st == RELEASED) return;
  setPin(true); g_st = RELEASED; g_releasedMs = millis(); g_stillMs = 0;
}

// N2: the driver goes off HERE, not by trusting the caller (until 2026-12-06 the relay pulse
// test relied on nothing driving). The relays drop RELAY_DRIVER_OFF_MS later in service(); the
// drive control keeps the controller released while active() (speedctl.cpp).
void engage() {
  if (!RELAY_BRAKE_WIRED || g_st != RELEASED) return;
  vesc::release();
  g_st = PENDING; g_sinceMs = millis();   // first RELAY_DRIVER_OFF_MS, then drop out (N2)
}

void wake() {
  if (!RELAY_BRAKE_WIRED || g_st != IDLE_OFF) return;
  setPin(true); g_st = RELEASED; g_releasedMs = millis(); g_restMs = 0;
  evlog::add("relays idle on");
}

void service() {
  if (!RELAY_BRAKE_WIRED) return;
  const uint32_t now = millis();
  // Idle drop (RELAY_IDLE_DROP_MS, builder 2026-12-23): dropped while nothing drives. A run, the bleed test, any
  // drive mode, the drum learning or the relay test pulls them in; a drum turned by hand does not (the shorted motor is fine there).
  const bool busy = run::busy() || bleedtest::phase() != bleedtest::IDLE || speedctl::driving() || speedctl::learning()
                    || relaytest::active() || drumlearn::active() || vesc::driving();
  if (g_st == IDLE_OFF && busy) wake();
  if (g_st == RELEASED) {
    if (busy || !revsrc::standing()) g_restMs = 0;
    else if (!g_restMs) g_restMs = now | 1;
    else if (now - g_restMs >= RELAY_IDLE_DROP_MS) {
      setPin(false); g_st = IDLE_OFF; g_sinceMs = now;
      evlog::add("relays idle off");
    }
  }
  if (g_st == PENDING && now - g_sinceMs >= RELAY_DRIVER_OFF_MS) {
    setPin(false); g_st = ENGAGED; g_sinceMs = now; g_stillMs = 0;
    logger::note("Relay brake: motor shorted");
  }
  if (g_st == ENGAGED) {
    // Standstill from revsrc (drum marks, otherwise controller Hall below 267 1/min).
    // NAN -> no standstill: without a speed the brake stays until someone measures.
    if (revsrc::standing()) {
      if (g_stillMs == 0) g_stillMs = now;
      else if (now - g_stillMs >= RELAY_RELEASE_STILL_MS) {
        // Nothing to drive next: they stay dropped (idle drop) instead of pulling in only to drop again.
        if (!busy) { g_st = IDLE_OFF; g_sinceMs = now; evlog::add("relays idle off"); }
        else { setPin(true); g_st = RELEASED; g_releasedMs = now; logger::note("Relay brake: drum stopped, relays on"); }
      }
    } else {
      g_stillMs = 0;
    }
  }
}

bool active()  { return RELAY_BRAKE_WIRED && (g_st == PENDING || g_st == ENGAGED); }
bool engaged() { return RELAY_BRAKE_WIRED && (g_st == ENGAGED || g_st == IDLE_OFF); }
bool idleOff() { return RELAY_BRAKE_WIRED && g_st == IDLE_OFF; }
uint32_t releasedForMs() { return g_st == RELEASED ? millis() - g_releasedMs : 0; }
const char* stateName() {
  if (!RELAY_BRAKE_WIRED) return "not wired";
  switch (g_st) { case RELEASED: return "energized"; case PENDING: return "dropping"; case IDLE_OFF: return "idle off"; default: return "shorted"; }
}

}  // namespace brake
