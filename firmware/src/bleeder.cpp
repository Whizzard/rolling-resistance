#include "bleeder.h"
#include "config.h"
#include "evlog.h"
#include "rawlog.h"
#include "logger.h"
#include "settings.h"
#include "speed.h"

#include <math.h>

namespace bleeder {
namespace {
bool     g_pressed = false, g_on = false;
uint32_t g_pressMs = 0, g_maxMs = 0, g_zeroMs = 0;
uint16_t g_atUs = 0;       // last pulse driven: the servo stays there when the signal goes off
uint32_t g_settleMs = 0;   // AirSpy lag seen at the last judgement after a dose (0 = none yet)
// One valve pass (calc::bleedPassWin): 1 waiting for a pulse to time from, 2 waiting for the next (period),
// 3 timed, servo goes to press at g_onUs, 4 pushed until g_offUs. Result in g_passRes.
uint8_t  g_pass = 0;
PassRes  g_passRes = PASS_NONE;
bool     g_hold = false;       // pressed by Manual Bleed (blip()), not by a pass
bool     g_manual = false;     // the pass under way was started by Manual Bleed
uint32_t g_pPulses = 0, g_pUs = 0, g_onUs = 0, g_offUs = 0, g_passMs = 0;
calc::BleedPassWin g_win = {NAN, NAN};
float    g_winLeadDeg = NAN;

// Every valve pass and push into the raw log (builder 2026-12-12: record the tests in detail), whoever started it.
void rawNote(const char* fmt, ...) {
  char t[120]; va_list a; va_start(a, fmt); vsnprintf(t, sizeof(t), fmt, a); va_end(a);
  rawlog::text(t);
}
void passEnd(PassRes r) {
  g_pass = 0; g_passRes = r; g_manual = false;
  rawNote("event valve_pass_end res=%u", static_cast<unsigned>(r));
}
void passService(uint32_t now) {
  if (!g_pass) return;
  uint32_t n, us; speed::wheelPulses(n, us);
  if (g_pass <= 2) {
    if (n != g_pPulses) {
      if (g_pass == 2 && n == g_pPulses + 1) {   // two pulses in a row: this turn's period
        const float T = (us - g_pUs) / 1000.0f;
        g_win = calc::bleedPassWin(settings::bleedOffsetDeg(), settings::bleedLeadMs(), T, BLEED_PASS_HALF_DEG);
        g_winLeadDeg = 360.0f * settings::bleedLeadMs() / T;
        g_onUs  = us + static_cast<uint32_t>(g_win.sDeg / 360.0f * T * 1000.0f);
        g_offUs = us + static_cast<uint32_t>(g_win.eDeg / 360.0f * T * 1000.0f);
        g_pass = 3;
        rawNote("event valve_pass T_ms=%.1f on_deg=%.1f off_deg=%.1f lead_deg=%.1f manual=%d", T, g_win.sDeg, g_win.eDeg, g_winLeadDeg, g_manual ? 1 : 0);
      } else g_pass = 2;
      g_pPulses = n; g_pUs = us;
    } else if (now - g_passMs >= maxMs(2)) { passEnd(PASS_FAIL); }
    return;
  }
  const uint32_t t = micros();
  if (g_pass == 3) {
    if (static_cast<int32_t>(t - g_onUs) >= 0) { press(maxMs(1)); g_pass = 4; }
  } else if (static_cast<int32_t>(t - g_offUs) >= 0) { zero(); passEnd(PASS_DONE); }
  else if (!g_pressed) passEnd(PASS_FAIL);   // ended by its own time limit
}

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
  rawNote("event valve press us=%u max_ms=%lu", static_cast<unsigned>(settings::bleedPressUs()), static_cast<unsigned long>(maxMs));
}
void zero() {
  if (!positionsKnown()) return;
  if (g_pressed) rawNote("event valve zero after_ms=%lu", static_cast<unsigned long>(millis() - g_pressMs));
  g_pressed = false; g_hold = false; g_pass = 0; g_zeroMs = millis();
  out(settings::bleedZeroUs());
}
bool blip() {
  if (!positionsKnown() || g_pass || g_pressed) return false;
  if (speed::wheelRevPerSec() > 0.0f) {   // the wheel turns: one pass timed from the magnet, as a dose does (builder 2026-12-11)
    if (!passStart()) return false;
    g_manual = true;
    return true;
  }
  press(BLEED_MANUAL_MS); g_hold = true;   // standing: open and close at once
  return true;
}
bool manualOpen() { return (g_pressed && g_hold) || (g_pass && g_manual); }
void service() {
  passService(millis());
  // Read after the pass: it may have pressed or zeroed just now (g_pressMs, g_zeroMs = millis()); an older now
  // made now - g_pressMs wrap and ended the press at once, the pass counted as failed (run 1543, 2026-12-11).
  const uint32_t now = millis();
  if (g_pressed) { if (now - g_pressMs >= g_maxMs) zero(); return; }
  // At rest the signal goes off (no hum next to the load cell); any other position is held (builder 2026-12-09).
  if (g_on && positionsKnown() && g_atUs == settings::bleedZeroUs() && now - g_zeroMs >= BLEED_SERVO_OFF_MS) out(0);
}
bool passStart() {
  if (!positionsKnown() || g_pass || g_pressed) return false;
  uint32_t us; speed::wheelPulses(g_pPulses, us);
  g_pass = 1; g_passRes = PASS_NONE; g_passMs = millis();
  return true;
}
bool shooting() { return g_pass != 0; }
PassRes passResult() { return g_passRes; }
calc::BleedPassWin lastPassWin() { return g_win; }
float lastPassLeadDeg() { return g_winLeadDeg; }
uint16_t atUs() { return g_atUs; }
uint32_t lastSettleMs() { return g_settleMs; }

uint32_t maxMs(uint16_t n) { return static_cast<uint32_t>((n + 1) * WHEEL_CIRC_MAX_M / (BLEED_KMH * KMH_TO_MS) * 1000.0f); }

int8_t Doser::step(uint32_t now, float bar) {
  judged = calc::BLEED_WAIT;
  auto fail = [&](const char* w) { zero(); why = w; ph = 0; return static_cast<int8_t>(-1); };
  auto to = [&](uint8_t p) { ph = p; phMs = now; };
  const calc::BleedCfg cfg = calc::bleedCfgWait(settings::bleedWaitMs());
  if (ph) {   // armed: the rest position is held, not left unpowered (2026-12-10: the slider stayed on the valve)
    g_zeroMs = now;
    if (!g_on && !g_pressed && !g_pass && positionsKnown()) out(settings::bleedZeroUs());
  }
  if (isnan(start) && !isnan(bar)) start = bar;
  if (ph >= 2 && isnan(bar)) return fail("AirSpy lost while letting air out");
  if (ph >= 2 && calc::bleedFloor(b, cfg, bar)) return fail(calc::bleedWhy(calc::BLEED_TOO_MUCH));
  switch (ph) {
    case 1: {
      const float bef = b.before;
      const calc::BleedOut o = calc::bleedStep(b, cfg, now, bar);
      if (o == calc::BLEED_WAIT) return 0;
      judged = o;
      if (b.tries) { g_settleMs = b.settleMs; lastDrop = bef - bar; }
      if (o == calc::BLEED_PRESS) { passes = 0; to(2); return 0; }
      if (o == calc::BLEED_DONE) { ph = 0; return 1; }
      return fail(calc::bleedWhy(o)); }
    case 2:   // one valve pass, timed from the wheel magnet
      if (!passStart()) return fail("servo busy");
      to(3); return 0;
    case 3:
      if (g_pass) return 0;
      if (g_passRes != PASS_DONE) {   // the same pass again; given up only after several in a row (builder 2026-12-11)
        if (++passFails >= BLEED_PASS_FAILS_MAX) return fail("no wheel pulse");
        to(2); return 0;
      }
      passFails = 0;
      if (++passes < b.turns) { to(2); return 0; }   // the dose's next pass right away
      calc::bleedReleased(b, now); to(1);
      return 0;
    default: return 0;
  }
}
void Doser::log(float bar, const char* tag) const {
  char t[200];
  snprintf(t, sizeof(t), "event %s try=%u turns=%u bar=%.3f target=%.2f out=%u vol=%.4g c=%.4g cdose=%.4g drop=%.3f settle_ms=%lu",
           tag, b.tries, b.turns, bar, b.target, static_cast<unsigned>(judged), b.vol, b.c, b.cDose, lastDrop, static_cast<unsigned long>(b.settleMs));
  rawlog::text(t); evlog::add("%s", t);
}
bool testUs(uint16_t us) {
  if (us && (us < BLEED_US_MIN || us > BLEED_US_MAX)) return false;
  g_pressed = false; g_pass = 0; g_zeroMs = millis();   // held, except at rest (service)
  out(us);
  return true;
}

}  // namespace bleeder
