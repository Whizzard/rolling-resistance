#pragma once
// Wheel lift (builder 2026-12-08): linear actuator on two relays (config.h PIN_LIFT_*), relay logic in
// calc/lift.h. Optional (Setup: on, travel time, buffer; settings::liftOn). Position by the travel
// time; contact of the wheel told by the wheel against the drum while the drum turns. Who moves it:
// state.cpp around a drive (lowered at LIFT_LOWER_KMH, lifted for idle loss and spin-down), run.cpp
// at the end of a run, the Manual buttons (console H+, H-, H0).
#include <stdint.h>

namespace lift {

enum Pos : uint8_t { UNKNOWN, UP, DOWN, RAISING, LOWERING, HALTED };   // = calc::Lift::Pos

void begin();
void service();

bool raise();    // false while the lift is off (Setup)
bool lower();
void stop();     // always
// Setup test (builder 2026-12-09): moves also while the lift is off or has no travel time; without one
// it runs until stop() or LIFT_TRAVEL_MAX_S. The position afterwards counts as unknown unless timed.
bool jog(int8_t dir);
float runS();    // relay on-time of the move under way, else of the last one: the travel time by stopwatch

Pos  pos();
bool isUp();
bool isDown();
bool moving();
uint32_t sinceDoneMs();   // since the last move ended
// Wheel against the drum: 1 rolls on it, 0 does not, -1 cannot tell (drum slower than LIFT_SEE_KMH).
int8_t contact();

}  // namespace lift
