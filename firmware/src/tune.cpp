#include "tune.h"
#include <Arduino.h>
#include <Preferences.h>
#include <math.h>
#include <string.h>
#include "config.h"

namespace tune {
namespace {

struct Def { const char* key; float def; float hardMax; const char* unit; };
// Order as enum Id. hardMax NAN: only the TUNE_RANGE band around the default applies.
const Def DEF[N] = {
  {"ki",    SPEEDCTL_KI,              NAN, "duty/(km/h s)"},
  {"kpp",   SPEEDCTL_KPP,             NAN, "duty/(km/h)"},
  {"kd",    SPEEDCTL_KD,              NAN, "duty/(km/h/s)"},
  {"jerk",  SPEEDCTL_JERK_KMH_S2,     NAN, "km/h/s2"},
  {"amax",  SPEEDCTL_RAMP_KMH_PER_S,  NAN, "km/h/s"},
  {"ftgt",  SPEEDCTL_FORCE_SOFT_REL,  1.0f, "of hold force"},
  {"lff",   SPEEDCTL_LOAD_FF,         0.95f, "of load current"},
  {"aup",   SPEEDCTL_ALIM_UP_PER_S,   NAN, "1/s"},
  {"adown", SPEEDCTL_ALIM_DOWN_PER_S, NAN, "1/s"},
  {"lead",  SPEEDCTL_LEAD_KMH,        SPEEDCTL_LEAD_KMH, "km/h"},   // more: the ramp passes STANDSTILL_KMH at standstill, stall FAULT
  {"lag",   SPEEDCTL_MEAS_LAG_S,      NAN, "s"},
};
float g_v[N];
constexpr char NS[] = "tune";

}  // namespace

void begin() {
  Preferences p;
  const bool ok = p.begin(NS, true);
  for (uint8_t i = 0; i < N; i++) g_v[i] = ok && p.isKey(DEF[i].key) ? p.getFloat(DEF[i].key, DEF[i].def) : DEF[i].def;
  if (ok) p.end();
}

float v(Id i) { return i < N ? g_v[i] : NAN; }

bool command(const char* arg, const char** why) {
  *why = "";
  if (!*arg) return true;   // "K": the list goes out with the state
  const char* eq = strchr(arg, '=');
  if (!eq) { *why = "K<key>=<value>"; return false; }
  for (uint8_t i = 0; i < N; i++) {
    if (strlen(DEF[i].key) != static_cast<size_t>(eq - arg) || strncmp(DEF[i].key, arg, eq - arg)) continue;
    Preferences p;
    if (!p.begin(NS, false)) { *why = "NVS not writable"; return false; }
    if (!eq[1]) { p.remove(DEF[i].key); p.end(); g_v[i] = DEF[i].def; return true; }
    char* end = nullptr;
    const float x = strtof(eq + 1, &end);
    const float lo = DEF[i].def / TUNE_RANGE, hi0 = DEF[i].def * TUNE_RANGE;
    const float hi = isnan(DEF[i].hardMax) ? hi0 : fminf(hi0, DEF[i].hardMax);
    if (end == eq + 1 || *end || !(x >= lo && x <= hi)) { p.end(); *why = "Value out of range"; return false; }
    p.putFloat(DEF[i].key, x); p.end();
    g_v[i] = x;
    return true;
  }
  *why = "Unknown key";
  return false;
}

void json(char* buf, size_t len) {
  size_t n = snprintf(buf, len, "[");
  for (uint8_t i = 0; i < N && n < len; i++)
    n += snprintf(buf + n, len - n, "%s[\"%s\",%g,%g,\"%s\"]", i ? "," : "", DEF[i].key, g_v[i], DEF[i].def, DEF[i].unit);
  if (n < len) snprintf(buf + n, len - n, "]");
}

}  // namespace tune
