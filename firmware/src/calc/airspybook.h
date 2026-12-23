#pragma once
// Every AirSpy the stand ever heard (builder 2026-12-23: once seen it stays listed): name, when it was last
// heard, battery and pressure from its last connection or scan. Kept as /vmrr/airspy.csv on the SD and mirrored in the flash (airspybook.cpp).
//
// A deleted sensor stays as a tombstone (del = when it was deleted) so that the other medium, which may have
// missed the delete, does not bring it back on the next merge; connecting it again makes it visible again
// (last > del). Merge = per name the newer of each time stamp, battery and pressure of the newer connection.
// Pure, host-tested (test/test_calc).
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "../config.h"
#include "timefmt.h"

namespace calc {

struct AirKnown {
  char name[AIRSPY_NAME_LEN + 1] = "";
  uint32_t last = 0;   // local time it was last heard [s], 0 = never (tombstone only)
  uint32_t del = 0;    // local time of the delete [s], 0 = never deleted
  float batt = NAN;    // battery [%], last read
  float bar = NAN;     // pressure [bar], last read
  bool used() const { return name[0] != 0; }
  bool shown() const { return used() && last > del; }
};

struct AirBook {
  AirKnown e[AIRSPY_BOOK_MAX];

  int find(const char* n) const {
    for (int i = 0; i < AIRSPY_BOOK_MAX; i++) if (e[i].used() && strncmp(e[i].name, n, AIRSPY_NAME_LEN) == 0) return i;
    return -1;
  }
  // A free slot, else the one to give up: a tombstone first, then the oldest connection.
  int slot() const {
    int best = -1;
    for (int i = 0; i < AIRSPY_BOOK_MAX; i++) {
      if (!e[i].used()) return i;
      if (best < 0) { best = i; continue; }
      const bool ts = !e[i].shown(), tb = !e[best].shown();
      if (ts != tb ? ts : e[i].last < e[best].last) best = i;
    }
    return best;
  }
  int take(const char* n) {
    int i = find(n);
    if (i < 0) { i = slot(); e[i] = AirKnown{}; snprintf(e[i].name, sizeof(e[i].name), "%s", n); }
    return i;
  }
  // Heard or connected at t (local time); battery and pressure only when known (NAN keeps the old value).
  void seen(const char* n, uint32_t t, float batt, float bar) {
    if (!n[0] || !t) return;
    AirKnown& k = e[take(n)];
    k.last = t;
    if (std::isfinite(batt)) k.batt = batt;
    if (std::isfinite(bar)) k.bar = bar;
  }
  // Deleted at t; false if not in the book.
  bool forget(const char* n, uint32_t t) {
    const int i = find(n);
    if (i < 0 || !e[i].shown()) return false;
    e[i].del = t > e[i].last ? t : e[i].last + 1;
    return true;
  }
  // Take what the other side knows better; true if anything changed.
  bool merge(const AirBook& o) {
    bool ch = false;
    for (const AirKnown& k : o.e) {
      if (!k.used()) continue;
      const int had = find(k.name);
      AirKnown& m = e[had >= 0 ? had : take(k.name)];
      if (had < 0) { m = k; ch = true; continue; }
      if (k.last > m.last) {
        m.last = k.last; ch = true;
        if (std::isfinite(k.batt)) m.batt = k.batt;   // heard only: the older reading stays
        if (std::isfinite(k.bar)) m.bar = k.bar;
      }
      if (k.del > m.del) { m.del = k.del; ch = true; }
    }
    return ch;
  }
  int count() const { int n = 0; for (const AirKnown& k : e) n += k.shown(); return n; }
};

// The file: one header line, then one line per sensor (tombstones too).
constexpr const char* AIRBOOK_HEAD = "name,last_epoch,last_local,battery_pct,p_tire_bar,deleted_epoch";

inline void airLine(const AirKnown& k, char* out, size_t n) {
  char t[24]; fmtTime(k.last, t, sizeof(t), true);
  char b[12] = "", p[12] = "";
  if (std::isfinite(k.batt)) snprintf(b, sizeof(b), "%.0f", k.batt);
  if (std::isfinite(k.bar)) snprintf(p, sizeof(p), "%.2f", k.bar);
  snprintf(out, n, "%s,%lu,%s,%s,%s,%lu", k.name, (unsigned long)k.last, t, b, p, (unsigned long)k.del);
}

// One line of the file; false for the header and anything unreadable.
inline bool airParse(const char* l, AirKnown& k) {
  char f[6][32]; int nf = 0; size_t w = 0;
  for (const char* c = l;; c++) {
    if (*c == ',' || !*c || *c == '\n' || *c == '\r') {
      if (nf < 6) { f[nf][w] = 0; nf++; }
      w = 0;
      if (*c != ',') break;
    } else if (nf < 6 && w < sizeof(f[0]) - 1) f[nf][w++] = *c;
  }
  if (nf < 6 || !f[0][0] || strcmp(f[0], "name") == 0) return false;
  k = AirKnown{};
  snprintf(k.name, sizeof(k.name), "%.*s", static_cast<int>(AIRSPY_NAME_LEN), f[0]);
  k.last = strtoul(f[1], nullptr, 10);
  k.batt = f[3][0] ? strtof(f[3], nullptr) : NAN;
  k.bar = f[4][0] ? strtof(f[4], nullptr) : NAN;
  k.del = strtoul(f[5], nullptr, 10);
  return true;
}

}  // namespace calc
