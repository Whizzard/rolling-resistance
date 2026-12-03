#pragma once
//
// UPLOAD to vmrr.de (2026-11-30): every completed run is pushed to the server and published
// there at once (builder: no approval step). The server (tools/vmrr_api) builds report.pdf
// and the zip with the same code as tools/publish_run.sh and moves the run to vmrr.de/logs/<id>;
// chart and list on vmrr.de read it from there by themselves.
//
// QUEUE ON THE CARD: at the end of a completed run run.cpp leaves an empty UPLOAD_MARK in the
// run directory. The upload task looks for such directories, sends every file in them
// (protocol.md, points.csv, raw_*) and asks the server to publish; then it removes the mark.
// Aborted runs get no mark, nor do runs from before this firmware. A run the server already
// has (409) counts as done: a re-evaluation published by hand is never overwritten.
//
// NEVER DURING A MEASUREMENT: only online (net.h), with the stand idle and no raw log open.
// A run that starts mid-upload stops it at the next chunk; it starts over later. The SD lock
// is held for one chunk (UPLOAD_CHUNK) at a time, because rawlog's writer needs it.
//
// HTTPS with Let's Encrypt's roots pinned (upload_ca.h), shared secret UPLOAD_TOKEN
// (secrets.h) as Bearer token. Empty token: no task, nothing is sent.
//
#include <Arduino.h>
#include "storage.h"

namespace upload {

constexpr const char* UPLOAD_MARK = "upload.pending";

void begin();                                   // own task on core 0
void queue(const char* dir, storage::Media m);  // run.cpp, end of a completed run
bool busy();                                    // sending right now
void retryNow();                                // console Nu
size_t json(char* out, size_t n);               // {"on":..,"pend":..,"busy":..,"p":percent sent,"all":nothing pending on the card,"last":"..","err":".."}

}  // namespace upload
