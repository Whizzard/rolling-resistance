#include "drivespeed.h"

#include <Arduino.h>

#include "config.h"
#include "settings.h"
#include "vesc/vesc.h"

namespace drivespeed {

float rpm() {
  if (!vesc::connected()) return NAN;
  return static_cast<float>(vesc::values().erpm) / MOTOR_POLE_PAIRS * settings::directionSign();
}

float revPerSec() { return rpm() / 60.0f; }
float kmh() { return kmhFromRevPerSec(revPerSec()); }

}  // namespace drivespeed
