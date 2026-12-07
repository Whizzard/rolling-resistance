#pragma once
// Drum magnet check (2026-12-07, builder: one of the 8 magnets was mounted the wrong way round; the
// Hall skipped it, the control jerked, and only the sensor LED gave it away). Arduino-free so the
// host tests cover it (test_calc.cpp, test_markcheck_*).
//
// speed.cpp classifies every mark interval against the median of the recent ones: above
// MARK_MISSED_RATIO a mark is missing (a magnet the wrong way round, lost or too far from the
// sensor), below MARK_SHORT_RATIO an extra edge split the interval (a magnet too close or with two
// poles towards the sensor, interference). Counted here per drum revolution, only at steady speed
// (on a ramp the median lags and a regular interval can look short); more than maxBad faults within
// the last windowRevs revolutions trip. One fault alone does not: it may be a spark.
#include <cstdint>

namespace calc {

constexpr uint8_t MARKCHECK_MAX_REVS = 32;

struct MarkCheck {
  uint8_t  miss[MARKCHECK_MAX_REVS] = {0}, extra[MARKCHECK_MAX_REVS] = {0};
  uint8_t  head = 0;
  bool     armed = false;
  uint32_t rev = 0, missSeen = 0, extraSeen = 0;   // counters at the last revolution
  uint32_t missSum = 0, extraSum = 0;              // over the window
};

enum MarkTrip : uint8_t { MARK_OK, MARK_MISSING, MARK_EXTRA };

// revs, missed, extra: running counters from speed.cpp; steady: speed held, fast enough to classify.
inline MarkTrip markStep(MarkCheck& w, bool steady, uint32_t revs, uint32_t missed, uint32_t extra,
                         uint8_t windowRevs, uint8_t maxBad) {
  if (windowRevs > MARKCHECK_MAX_REVS) windowRevs = MARKCHECK_MAX_REVS;
  if (!steady) { w = MarkCheck(); return MARK_OK; }
  if (!w.armed) { w.armed = true; w.rev = revs; w.missSeen = missed; w.extraSeen = extra; return MARK_OK; }
  if (revs == w.rev) return MARK_OK;
  w.rev = revs;
  const uint32_t m = missed - w.missSeen, e = extra - w.extraSeen;
  w.missSeen = missed; w.extraSeen = extra;
  w.missSum -= w.miss[w.head]; w.extraSum -= w.extra[w.head];
  w.miss[w.head] = m > 255 ? 255 : static_cast<uint8_t>(m);
  w.extra[w.head] = e > 255 ? 255 : static_cast<uint8_t>(e);
  w.missSum += w.miss[w.head]; w.extraSum += w.extra[w.head];
  w.head = (w.head + 1) % windowRevs;
  if (w.missSum + w.extraSum <= maxBad) return MARK_OK;
  return w.missSum >= w.extraSum ? MARK_MISSING : MARK_EXTRA;
}

}  // namespace calc
