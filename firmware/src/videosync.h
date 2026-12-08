#pragma once
// Video sync mark (builder 2026-12-08): a camera films the stand while a recorder on a computer
// stores the stand's state (tools/record_ui.py); later both are mixed with the web UI rendered from
// that state. Console 'k' sets a mark: a note in the raw log ("event video_sync n=<n>") and
// "vsync":[n, stand ms] in the state, and every open UI flashes white and shows the number, so the
// frame of the flash in the video and the stand time match.
#include <cstdint>

namespace videosync {
void     mark();      // main loop (console command)
uint32_t count();     // marks since start, 0 = none yet
uint32_t atMs();      // millis() of the last mark
}  // namespace videosync
