#include "wallclock.h"
#include "config.h"

namespace wallclock {
namespace {
// Epoch and the millis() it belongs to: set by the web task, read by every task -- as a pair,
// under g_mux. now() moves the pair forward by the whole seconds elapsed, so millis() - g_atMs
// stays small and the clock survives the wrap of millis() after 49.7 days (now() is called
// every second or so: raw log sync, event log, state JSON).
portMUX_TYPE g_mux = portMUX_INITIALIZER_UNLOCKED;
uint32_t g_epoch = 0, g_atMs = 0;
}  // namespace

void set(uint32_t localEpochS) {
  // Ignore implausible values (before 2020).
  if (localEpochS < WALLCLOCK_MIN_EPOCH) return;
  portENTER_CRITICAL(&g_mux);
  g_epoch = localEpochS; g_atMs = millis();
  portEXIT_CRITICAL(&g_mux);
}

uint32_t now() {
  portENTER_CRITICAL(&g_mux);
  if (g_epoch) {
    const uint32_t s = (millis() - g_atMs) / 1000;
    g_epoch += s; g_atMs += s * 1000;
  }
  const uint32_t e = g_epoch;
  portEXIT_CRITICAL(&g_mux);
  return e;
}

}  // namespace wallclock
