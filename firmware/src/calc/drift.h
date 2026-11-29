#pragma once
// Drift normalisation with reference brackets (2026-11-28), Arduino-free for the host tests.
//
// Review of 8 runs on 2026-11-28: the reference point after the plateaus was LOWER than right
// after the warm-up in every run (-0.4 to -2.1 % in Crr): the tire keeps warming while the
// plateaus climb, so 15 km/h was measured colder than 60 km/h and the speed dependence came out
// flattened. Now the reference point is measured between the plateaus as well (run.cpp
// buildSeq); every plateau is scaled with the reference F_roll interpolated at its time:
//     k(t) = F_ref(t0) / F_ref(t),   F_norm = F_plateau * k(t)
// i.e. normalised to the tire state right after the warm-up. ASSUMPTION: the thermal drift acts
// as the same relative factor at every speed. The unnormalised values stay in the protocol.
#include <cmath>

namespace calc {

struct RefSample { float tS, fN; };   // time since run start, F_roll at the reference speed

// F_ref at time t: linear between the samples (sorted by time), held at the ends.
inline float refAt(const RefSample* r, int n, float t) {
  if (n <= 0) return NAN;
  if (t <= r[0].tS) return r[0].fN;
  for (int i = 1; i < n; i++)
    if (t <= r[i].tS) {
      const float span = r[i].tS - r[i - 1].tS;
      return span > 0 ? r[i - 1].fN + (r[i].fN - r[i - 1].fN) * (t - r[i - 1].tS) / span : r[i].fN;
    }
  return r[n - 1].fN;
}

// Factor for a plateau measured at time t; 1 without at least two usable samples.
inline float driftFactor(const RefSample* r, int n, float t) {
  if (n < 2 || std::isnan(t) || !(r[0].fN > 0)) return 1.0f;
  const float f = refAt(r, n, t);
  return f > 0 ? r[0].fN / f : 1.0f;
}

// Insertion sort by time (a handful of samples).
inline void sortSamples(RefSample* r, int n) {
  for (int i = 1; i < n; i++) { RefSample x = r[i]; int j = i - 1; while (j >= 0 && r[j].tS > x.tS) { r[j + 1] = r[j]; j--; } r[j + 1] = x; }
}

}  // namespace calc
