#pragma once
// Drum marks, robust against missed pulses (2026-11-29, run schwalbe-sx-r-42-406-2026-11-29-1857:
// the Hall missed the intermediate magnet and the mark before it once per revolution; the speed
// read 16.5 instead of 28.8 km/h and the wheel watch tripped "circumference jump" four times).
#include <stdint.h>

namespace calc {

// Echo filter reference: the last accepted spacing, but growing by at most growthPct % per
// spacing. A gap from a missed pulse (3 spacings) used to become the reference, and the next
// real mark (1/3 of it) was thrown away as an echo. Inline for the ISR.
__attribute__((always_inline)) inline uint32_t markEchoRef(uint32_t prevRef, uint32_t dt, uint32_t growthPct) {
  if (prevRef == 0) return dt;
  const uint32_t cap = prevRef / 100UL * growthPct;
  return dt > cap ? cap : dt;
}

// One drum revolution in us. spanUs: time over the last pulsesPerRev pulses (exact when every
// pulse came); medianUs: median of the recent spacings, always a regular one (at most 2 of 9 are
// halves, a missed intermediate pulse leaves a regular spacing, a missed mark one long one).
// If the span disagrees with marksPerRev regular spacings by more than tolRel, pulses are
// missing (or the pattern is not locked yet): the median gives the revolution instead.
inline float markRevUs(float spanUs, float medianUs, uint8_t marksPerRev, float tolRel) {
  if (!(medianUs > 0.0f)) return spanUs;
  const float expect = medianUs * marksPerRev;
  const float d = spanUs - expect;
  return (d > tolRel * expect || -d > tolRel * expect) ? expect : spanUs;
}

// One drum revolution in us while the next mark is overdue (2026-12-06, builder: below 3 km/h the
// display jumped between 0 and 2.2 km/h on a roll-out). The drum cannot be faster than one mark
// spacing over the time since the last mark, so the revolution is at least ageUs * marksPerRev;
// tolRel keeps a regular, slightly long spacing (uneven marks) from pulling the value down at
// steady speed. The value falls smoothly instead of dropping to 0 and coming back.
inline float markRevOverdueUs(float revUs, float ageUs, uint8_t marksPerRev, float tolRel) {
  const float bound = ageUs * marksPerRev / (1.0f + tolRel);
  return bound > revUs ? bound : revUs;
}

// How many of the last pulses make up the speed (2026-12-07, builder: below 3 km/h the speed jumped
// up and down). A whole revolution cancels the uneven spacing of the magnets (drum 2.0: -2.6 to
// +2.0 %, repeatable to 0.02 %), but at 3 km/h it takes 3.5 s: braking, it read 3.1 km/h while the
// overdue mark said 2.0, and the two took turns. So: a whole revolution while it lasts at most
// maxSpanUs, below that as many spacings as fit into it, at least one.
inline uint8_t markSpanCount(float revSpanUs, uint8_t pulsesPerRev, float maxSpanUs) {
  if (!(revSpanUs > maxSpanUs)) return pulsesPerRev;
  const int k = static_cast<int>(pulsesPerRev * maxSpanUs / revSpanUs);
  return static_cast<uint8_t>(k < 1 ? 1 : k);
}

}  // namespace calc
