#pragma once

#include <stdint.h>

#define NUM_MOTORS 2

struct Keyframe {
  uint32_t duration_ms;        // time to travel from the previous keyframe to this one
  float positions[NUM_MOTORS]; // absolute target position per motor, in degrees
};

struct Animation {
  const char* name;
  const Keyframe* keyframes;
  uint8_t count;
};
