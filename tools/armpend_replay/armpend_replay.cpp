// Arm pendulum replayed from a raw recording (builder 2026-12-23: "everything must be reconstructable"): the wheel
// Hall edges recorded in arm pendulum mode (W rows, echo 3 = magnet arrives, 4 = leaves) run through the same
// calc code as on the stand (calc/armpend.h PassFinder, Swings, calc/pendulum.h Auto with calc::arm::LIMITS).
// A note "arm pendulum: <slot>" starts a measurement as armpend::measure() does.
//
//   c++ -std=c++17 -O2 -I firmware/src -o /tmp/armpend_replay tools/armpend_replay/armpend_replay.cpp
//   /tmp/armpend_replay raw_<session>.csv [M_Nm T0arm_s]
//
// Prints every swing and every result; with M and the empty arm's T0 also J of each position.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include "calc/armpend.h"

using namespace calc;

int main(int argc, char** argv) {
  if (argc < 2) { fprintf(stderr, "usage: armpend_replay raw.csv [M_Nm T0arm_s]\n"); return 2; }
  FILE* f = fopen(argv[1], "r");
  if (!f) { perror(argv[1]); return 1; }
  const double M = argc > 3 ? atof(argv[2]) : 0, T0a = argc > 3 ? atof(argv[3]) : 0;
  arm::PassFinder pf; arm::Swings sw; pend::Auto au(arm::LIMITS);
  static pend::Cycle cy[PEND_MAX_CYCLES];
  int n = 0; std::string slot = "-";
  char line[512];
  auto result = [&](const char* why) {
    const pend::T0Fit& r = au.fit();
    printf("  %s %s: phase %d, T0 %.5f +- %.5f s, %d swings, extrap %d", slot.c_str(), why, (int)au.phase(), r.T0, r.u, r.n, r.extrap);
    if (M > 0 && T0a > 0 && r.T0 > 0) printf(", J %.5f kg m2 (J_arm %.5f)", arm::inertia(M, r.T0) - arm::inertia(M, T0a), arm::inertia(M, T0a));
    printf("\n");
  };
  while (fgets(line, sizeof line, f)) {
    if (line[0] == 'N' && strstr(line, "arm pendulum: ")) {
      if (n) result("end");
      slot = strstr(line, "arm pendulum: ") + 14;
      while (!slot.empty() && (slot.back() == '\n' || slot.back() == '\r' || slot.back() == '"')) slot.pop_back();
      pf.reset(); sw.reset(); au.start(0); n = 0;
      printf("%s", line);
      continue;
    }
    if (line[0] != 'W') continue;
    unsigned long long us = 0; int echo = 0;
    if (sscanf(line, "W,%llu,%d", &us, &echo) != 2 || (echo != 3 && echo != 4)) continue;
    double tc, tau;
    if (!pf.feed(us * 1e-6, echo == 3, tc, tau)) continue;
    pend::Cycle c;
    if (!sw.feed(tc, tau, c) || n >= PEND_MAX_CYCLES) continue;
    cy[n++] = c;
    const pend::Phase before = au.phase();
    au.feed(cy, n);
    printf("  swing %2d t %8.3f T %.5f pp %6.3f why %u phase %d\n", n, cy[n - 1].t, cy[n - 1].T, cy[n - 1].pp, cy[n - 1].why, (int)au.phase());
    if (au.phase() != before && (au.phase() == pend::P_DONE || au.phase() == pend::P_FAIL)) result("result");
  }
  if (n) result("end");
  fclose(f);
  return 0;
}
