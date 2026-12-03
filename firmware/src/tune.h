#pragma once
// Control values that can be tuned on the stand without flashing (builder 2026-12-03). The
// defaults are the config.h constants; a tuned value lives in the NVS until it is reset.
// Console/API: "K" lists, "K<key>=<value>" sets, "K<key>=" back to the default.
#include <stddef.h>
#include <stdint.h>

namespace tune {

enum Id : uint8_t { KI, KPP, KD, JERK, AMAX, FTGT, FF, AUP, ADOWN, LEAD, SETTLE, N };

void  begin();
float v(Id i);
bool  command(const char* arg, const char** why);   // the text after 'K'
void  json(char* buf, size_t len);                  // [[key,value,default,unit],...]

}  // namespace tune
