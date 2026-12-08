#pragma once
// Learn a drum by itself (calc/drumlearn.h): console "b" starts it, any STOP or target ends it.
namespace drumlearn {
const char* start();   // nullptr when started, else why not
void service();
bool active();
// For the state JSON: 0 off, 1 running, 2 done, 3 ended early; run-up (1-based) and run-ups; why.
void status(int& phase, int& run, int& runs, const char*& why);
}  // namespace drumlearn
