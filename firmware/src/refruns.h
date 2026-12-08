#pragma once
// Earlier runs as a reference during the warm-up (builder 2026-12-05), index on the card:
// calc/refruns.h. build() once after mounting (storage task), append() at the end of a run
// (run.cpp, the main loop touches the file system there anyway), json() for /api/refs (web task).
#include <FS.h>

#include "calc/refruns.h"

namespace refruns {
void buildIfMissing(fs::FS& f);   // from the protocols under storage::ROOT_DIR
void append(fs::FS& f, const calc::refruns::Run& r);
// {"r":[[start,drum,bar,w],...]} for the tire warmed up at kmh, newest first, without the run exclude.
void json(fs::FS& f, char* buf, size_t n, const char* tire, const char* etrto, float bar, float kmh, const char* exclude);
}
