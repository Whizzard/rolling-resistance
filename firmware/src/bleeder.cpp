#include "bleeder.h"
#include "config.h"
#include "settings.h"

namespace bleeder {
namespace {
bool     g_pressed = false, g_on = false;
uint32_t g_pressMs = 0, g_maxMs = 0, g_zeroMs = 0;
uint16_t g_atUs = 0;   // last pulse driven: the servo stays there when the signal goes off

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
  g_pressed = false; g_zeroMs = millis();
  out(settings::bleedZeroUs());
}
void service() {
  const uint32_t now = millis();
  if (g_pressed) { if (now - g_pressMs >= g_maxMs) zero(); return; }
  if (g_on && positionsKnown() && now - g_zeroMs >= BLEED_SERVO_OFF_MS) out(0);
}
uint16_t atUs() { return g_atUs; }
bool testUs(uint16_t us) {
  if (us && (us < BLEED_US_MIN || us > BLEED_US_MAX)) return false;
  g_pressed = false; g_zeroMs = millis();   // with known positions the signal ends by itself
  out(us);
  return true;
}

}  // namespace bleeder
