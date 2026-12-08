#pragma once
// Earlier runs as a reference during the warm-up (builder 2026-12-05): power at the end of the
// warm-up, drum revision and date of earlier runs of the same tire at the same pressure.
//
// INDEX /vmrr/refruns.csv, one line per run (REFRUN_HEADER), appended at the end of every run
// (run.cpp writeFiles). A card without it gets it once from its protocols after mounting
// (storage.cpp, ProtoParser): the stand reads one short file during the warm-up instead of
// every protocol.
//
//   id;tire;etrto;bar;start;drum;w;kmh
//   continental-gp5000-s-tr-30-584-2026-12-02-1134;Continental GP5000 S TR;30-584;6.06;2026-12-02 11:34;Drum 0.2;17.4;28.8
//
// bar = cold pressure, w = last minute mean of the warm-up (W at the tire, as the warm-up shows it),
// drum = stand revision up to its ':' ("" = not entered), kmh = warm-up speed (since 2026-12-08;
// lines without it are from the fixed warm-up speed, the caller's legacyKmh). Arduino-free, tested on the host.
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace calc {
namespace refruns {

constexpr const char* HEADER = "id;tire;etrto;bar;start;drum;w;kmh";

struct Run {
  char  id[64] = "", tire[40] = "", etrto[16] = "", start[20] = "", drum[24] = "";
  float bar = NAN, w = NAN, kmh = NAN;
};

// Copy at most n-1 characters of s[0..len), ';' and line breaks replaced: they would break the line.
inline void put(char* out, size_t n, const char* s, size_t len) {
  size_t k = 0;
  for (size_t i = 0; i < len && s[i] && k + 1 < n; i++) out[k++] = (s[i] == ';' || s[i] == '\n' || s[i] == '\r') ? ',' : s[i];
  while (k && out[k - 1] == ' ') k--;
  out[k] = '\0';
}

// Drum label from the stand revision text: up to the first ':', "" when not entered.
inline void drumLabel(const char* rev, char* out, size_t n) {
  if (!rev || !rev[0] || !strncmp(rev, "not entered", 11)) { out[0] = '\0'; return; }
  const char* c = strchr(rev, ':');
  put(out, n, rev, c ? static_cast<size_t>(c - rev) : strlen(rev));
}

inline int line(const Run& r, char* out, size_t n) {
  return snprintf(out, n, "%s;%s;%s;%.2f;%s;%s;%.1f;%.1f", r.id, r.tire, r.etrto, r.bar, r.start, r.drum, r.w, r.kmh);
}

// One index line back; false for the header and anything malformed. kmh stays NAN on a 7-field line.
inline bool parse(const char* s, Run& r) {
  const char* f[8]; size_t len[8]; int k = 0;
  const char* p = s;
  while (k < 8) {
    const char* e = p; while (*e && *e != ';' && *e != '\n' && *e != '\r') e++;
    f[k] = p; len[k] = static_cast<size_t>(e - p); k++;
    if (*e != ';') break;
    p = e + 1;
  }
  if (k < 7 || !strncmp(s, "id;", 3)) return false;
  r = Run();
  put(r.id, sizeof(r.id), f[0], len[0]); put(r.tire, sizeof(r.tire), f[1], len[1]); put(r.etrto, sizeof(r.etrto), f[2], len[2]);
  put(r.start, sizeof(r.start), f[4], len[4]); put(r.drum, sizeof(r.drum), f[5], len[5]);
  char* end;
  r.bar = strtof(f[3], &end); if (end == f[3]) r.bar = NAN;
  r.w = strtof(f[6], &end); if (end == f[6]) r.w = NAN;
  if (k == 8) { r.kmh = strtof(f[7], &end); if (end == f[7]) r.kmh = NAN; }
  return r.id[0] != '\0';
}

inline bool sameText(const char* a, const char* b) {
  for (; *a && *b; a++, b++) if (tolower(static_cast<unsigned char>(*a)) != tolower(static_cast<unsigned char>(*b))) return false;
  return !*a && !*b;
}

// Same tire (name and ETRTO, case ignored), cold pressure within barTol, a warm-up power, warmed up
// at the same speed (within kmhTol; a line without a speed counts as legacyKmh).
inline bool matches(const Run& r, const char* tire, const char* etrto, float bar, float barTol,
                    float kmh, float kmhTol, float legacyKmh) {
  const float rk = std::isnan(r.kmh) ? legacyKmh : r.kmh;
  return tire[0] && sameText(r.tire, tire) && sameText(r.etrto, etrto) && std::isfinite(r.bar) && std::isfinite(bar) &&
         std::fabs(r.bar - bar) <= barTol + 1e-4f && std::isfinite(r.w) && std::fabs(rk - kmh) < kmhTol;
}

// A protocol.md read line by line (for building the index from a card's protocols):
//   "# Measurement run <id>", "Tire: <t> · ETRTO: <e> · ... · Pressure cold: <bar> bar ...",
//   "... · start YYYY-MM-DD HH:MM · ...", "Stand revision: <rev>",
//   "## Warm-up ..." with its table "| min | M Nm | P W | ...". Reading may stop at "## Measurement points".
struct ProtoParser {
  Run r;
  bool inWarm = false, done = false;
  static const char* after(const char* s, const char* key) { const char* p = strstr(s, key); return p ? p + strlen(key) : nullptr; }
  static size_t field(const char* p) { const char* e = strstr(p, " \xc2\xb7 "); return e ? static_cast<size_t>(e - p) : strcspn(p, "\r\n"); }
  void feed(const char* s) {
    if (done) return;
    if (!strncmp(s, "## ", 3)) {
      inWarm = !strncmp(s, "## Warm-up", 10);
      if (inWarm) { char* e; const float v = strtof(s + 10, &e); if (e != s + 10) r.kmh = v; }
      if (!strncmp(s, "## Measurement points", 21)) done = true;
      return;
    }
    const char* p;
    if (!strncmp(s, "# Measurement run ", 18)) put(r.id, sizeof(r.id), s + 18, strcspn(s + 18, " \r\n"));
    else if (!strncmp(s, "Tire: ", 6)) put(r.tire, sizeof(r.tire), s + 6, field(s + 6));
    else if (!strncmp(s, "Stand revision: ", 16)) { char t[96]; put(t, sizeof(t), s + 16, strcspn(s + 16, "\r\n")); drumLabel(t, r.drum, sizeof(r.drum)); }
    if (!strncmp(s, "Tire: ", 6) && (p = after(s, "ETRTO: "))) put(r.etrto, sizeof(r.etrto), p, field(p));
    if ((p = after(s, "Pressure cold: "))) { char* e; const float b = strtof(p, &e); if (e != p) r.bar = b; }
    if ((p = after(s, " start ")) && isdigit(static_cast<unsigned char>(*p))) put(r.start, sizeof(r.start), p, field(p));
    if (inWarm && s[0] == '|') {   // | min | M | P | ...: the last row with a number wins
      const char* c = s; for (int k = 0; k < 2 && c; k++) { c = strchr(c + 1, '|'); }
      if (c) { char* e; const float w = strtof(c + 1, &e); if (e != c + 1 && isdigit(static_cast<unsigned char>(s[2]))) r.w = w; }
    }
  }
};

}  // namespace refruns
}  // namespace calc
