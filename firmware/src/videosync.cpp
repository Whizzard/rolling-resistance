#include "videosync.h"
#include <Arduino.h>
#include "rawlog.h"

namespace videosync {
namespace {
uint32_t g_n = 0, g_ms = 0;
}

void mark() {
  g_n++; g_ms = millis();
  char t[48];
  snprintf(t, sizeof(t), "event video_sync n=%lu", static_cast<unsigned long>(g_n));
  rawlog::text(t);
}
uint32_t count() { return g_n; }
uint32_t atMs() { return g_ms; }

}  // namespace videosync
