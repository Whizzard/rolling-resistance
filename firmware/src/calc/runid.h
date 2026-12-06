#pragma once
// Run id (2026-11-28, builder): tire type, date and time, e.g.
//   "Schwalbe SX-R", "42-406", 2026-11-28 13:19  ->  "schwalbe-sx-r-42-406-2026-11-28-1319"
// Lower case, everything but a-z and 0-9 becomes one '-', at most 40 characters of tire.
// The id names the session directory /vmrr/<id>/ and the URL vmrr.de/logs/<id>.
// Without a tire the time stamp alone, as before 2026-11-28.
#include <cstdio>
#include <cstring>

#include "timefmt.h"

namespace calc {

inline size_t slugAppend(char* out, size_t pos, size_t n, const char* s, size_t maxLen) {
  bool dash = pos > 0 && out[pos - 1] != '-';
  size_t added = 0;
  for (const unsigned char* p = reinterpret_cast<const unsigned char*>(s); *p && pos + 2 < n && added < maxLen; p++) {
    unsigned char c = *p;
    if (c >= 'A' && c <= 'Z') c = static_cast<unsigned char>(c - 'A' + 'a');
    const bool keep = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
    if (!keep) { dash = pos > 0; continue; }
    if (dash && pos > 0 && out[pos - 1] != '-') { out[pos++] = '-'; added++; }
    dash = false;
    out[pos++] = static_cast<char>(c); added++;
  }
  out[pos] = '\0';
  return pos;
}

inline void runId(char* out, size_t n, const char* tire, const char* etrto, uint32_t epoch) {
  if (!n) return;
  out[0] = '\0';
  size_t p = 0;
  // The time stamp "-YYYY-MM-DD-HHMM" (16 characters) must always fit whole: cut the slug, not
  // the time (2026-11-28: 40 + 1 + 12 + 16 = 69 characters did not fit 64 and two runs of the
  // same minute-less prefix would have shared an id). Host test test_run_id_length.
  const size_t ns = epoch ? (n > 17 ? n - 16 : 1) : n;   // slugAppend keeps pos <= ns - 1
  if (tire && *tire) p = slugAppend(out, p, ns, tire, 40);
  if (etrto && *etrto && !(tire && strstr(tire, etrto))) p = slugAppend(out, p, ns, etrto, 12);
  char t[24]; fmtTime(epoch, t, sizeof(t), false);
  if (!epoch) return;
  if (p && p + 1 < n) out[p++] = '-';
  snprintf(out + p, n - p, "%s", t);
}

// Id of pressure k (0 = the first) of a series when no clock gives a time: the series' id plus
// "-p<k+1>". The suffix always fits whole, the series id is cut instead (review 2026-12-06: the
// suffix used to be appended to the id before, "-p2-p3", and wrote over the end of a long id).
inline void seriesStageId(char* out, size_t n, const char* seriesId, unsigned k) {
  if (!n) return;
  char suf[16]; const int ls = snprintf(suf, sizeof(suf), "-p%u", k + 1);
  const size_t room = n - 1 > static_cast<size_t>(ls) ? n - 1 - static_cast<size_t>(ls) : 0;
  snprintf(out, n, "%.*s%s", static_cast<int>(room), seriesId ? seriesId : "", suf);
}

}  // namespace calc
