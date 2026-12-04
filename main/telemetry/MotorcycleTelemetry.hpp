#pragma once

#include <cstdint>

class MotorcycleTelemetry {
 public:
  float leanAngle = 0.0f;
  float breakingForce = 0.0f;
  float corneringForce = 0.0f;
  uint32_t timestamp = 0;
};
