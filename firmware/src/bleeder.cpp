#include "bleeder.h"
#include "config.h"
#include "logger.h"
#include "settings.h"
#include "wheel.h"

#include <math.h>

namespace bleeder {
namespace {
bool     g_pressed = false, g_on = false;
uint32_t g_pressMs = 0, g_maxMs = 0, g_zeroMs = 0;
uint16_t g_atUs = 0;       // last pulse driven: the servo stays there when the signal goes off
uint32_t g_settleMs = 0;   // AirSpy lag seen at the last judgement after a dose (0 = none yet)
uint8_t  g_shot = 0;       // Manual Bleed: 0 none, 1 waiting for a wheel pulse, 2 pushed for one turn
uint32_t g_shotRev = 0, g_shotMs = 0;

void out(uint16_t us) {   // 0 = no pulses, line low
  ledcWrite(BLEED_LEDC_CH, (static_cast<uint32_t>(us) << BLEED_LEDC_BITS) / (1000000UL / BLEED_SERVO_HZ));
  g_on = us != 0;
  if (us) g_atUs = us;
}
}  // namespace

void begin() {
  ledcSetup(BLEED_LEDC_CH, BLEED_SERVO_HZ, BLEED_LEDC_BITS);
  out(0);
  ledcAttachPin(PIN_BLEED_SERVO, BLEED_LEDC_CH);
  zero();
}
bool positionsKnown() { return settings::bleedZeroUs() != 0 && settings::bleedPressUs() != 0; }
bool pressed() { return g_pressed; }

void press(uint32_t maxMs) {
  if (!positionsKnown()) return;
  g_pressed = true; g_pressMs = millis(); g_maxMs = maxMs;
  out(settings::bleedPressUs());
}
void zero() {
  if (!positionsKnown()) return;
  g_pressed = false; g_shot = 0; g_zeroMs = millis();
  out(settings::bleedZeroUs());
}
void service() {
  const uint32_t now = millis();
  if (g_shot) {   // Manual Bleed: from one wheel pulse to the next
    const uint32_t rev = wheel::revCount();
    if (g_shot == 1) {
      if (rev != g_shotRev) { g_shotRev = rev; press(maxMs(1)); g_shot = 2; }
      else if (now - g_shotMs >= maxMs(1)) { g_shot = 0; logger::fail("Bleed: no wheel pulse"); }
    } else if (rev != g_shotRev) { g_shot = 0; zero(); }
    else if (!g_pressed) { g_shot = 0; logger::fail("Bleed: no wheel pulse"); }   // ended by its own time limit
  }
  if (g_pressed) { if (now - g_pressMs >= g_maxMs) { g_shot = 0; zero(); } return; }
  // At rest the signal goes off (no hum next to the load cell); any other position is held (builder 2026-12-09).
  if (g_on && positionsKnown() && g_atUs == settings::bleedZeroUs() && now - g_zeroMs >= BLEED_SERVO_OFF_MS) out(0);
}
bool shot() {
  if (!positionsKnown() || g_shot || g_pressed) return false;
  g_shot = 1; g_shotRev = wheel::revCount(); g_shotMs = millis();
  return true;
}
bool shooting() { return g_shot != 0; }
uint16_t atUs() { return g_atUs; }
uint32_t lastSettleMs() { return g_settleMs; }

uint32_t maxMs(uint16_t n) { return static_cast<uint32_t>((n + 1) * WHEEL_CIRC_MAX_M / (BLEED_KMH * KMH_TO_MS) * 1000.0f); }

int8_t Doser::step(uint32_t now, uint32_t rev, float bar) {
  judged = calc::BLEED_WAIT;
  auto fail = [&](const char* w) { zero(); why = w; ph = 0; return static_cast<int8_t>(-1); };
  auto to = [&](uint8_t p) { ph = p; phMs = now; };
  const calc::BleedCfg cfg = calc::bleedCfgWait(settings::bleedWaitMs());
  if (ph >= 2 && isnan(bar)) return fail("AirSpy lost while letting air out");
  if (ph >= 2 && calc::bleedFloor(b, cfg, bar)) return fail(calc::bleedWhy(calc::BLEED_TOO_MUCH));
  switch (ph) {
    case 1: {
      const calc::BleedOut o = calc::bleedStep(b, cfg, now, bar);
      if (o == calc::BLEED_WAIT) return 0;
      judged = o;
      if (b.tries) g_settleMs = b.settleMs;
      if (o == calc::BLEED_PRESS) { rev0 = rev; to(2); return 0; }
      if (o == calc::BLEED_DONE) { ph = 0; return 1; }
      return fail(calc::bleedWhy(o)); }
    case 2:   // start on a wheel pulse
      if (rev != rev0) { rev0 = rev; press(maxMs(b.turns)); to(3); }
      else if (now - phMs >= maxMs(1)) return fail("no wheel pulse");
      return 0;
    case 3:   // and end on one
      if (rev - rev0 >= b.turns) { zero(); calc::bleedReleased(b, now); to(1); }
      else if (!pressed()) return fail("no wheel pulse");   // ended by its own time limit
      return 0;
    default: return 0;
  }
}
bool testUs(uint16_t us) {
  if (us && (us < BLEED_US_MIN || us > BLEED_US_MAX)) return false;
  g_pressed = false; g_shot = 0; g_zeroMs = millis();   // held, except at rest (service)
  out(us);
  return true;
}

}  // namespace bleeder
