#pragma once
// J_wheel history per wheel (builder 2026-12-21), Arduino-free for the host tests.
//
// Every J measured on the stand is kept with its time (profiles.cpp, /jhist.tsv); the wheel page picks
// which one counts. The default is the newest; the value of the vmrr.de list may be chosen as well.
#include <cmath>
#include <cstdint>

namespace calc {

// m: 'a' arm pendulum; jd, ju: J from the valve-down and the valve-up swing alone (the imbalance shows as their difference)
struct JRec { uint32_t ep; float j, u; char m; float jd, ju; };

constexpr uint32_t J_SEL_NEWEST = 0;   // the newest record (default)
constexpr uint32_t J_SEL_LIST   = 1;   // the vmrr.de list's J (or the estimate without one)

// Index of the record in use, -1 = the list's J. sel: J_SEL_NEWEST, J_SEL_LIST or a record's epoch
// (a record that is gone falls back to the newest).
inline int pickJ(const JRec* r, int n, uint32_t sel) {
  if (sel == J_SEL_LIST || n <= 0) return -1;
  int newest = 0;
  for (int i = 0; i < n; i++) {
    if (sel != J_SEL_NEWEST && r[i].ep == sel) return i;
    if (r[i].ep >= r[newest].ep) newest = i;
  }
  return newest;
}

// The same result posted twice (a page reloaded after the save): same J and uncertainty.
inline bool sameJ(const JRec& a, float j, float u) {
  return std::fabs(a.j - j) < 5e-7f && (std::isnan(a.u) ? std::isnan(u) : std::fabs(a.u - u) < 5e-7f);
}

}  // namespace calc
