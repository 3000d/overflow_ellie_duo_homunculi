#pragma once

#include <AccelStepper.h>
#include "animation_types.h"

extern AccelStepper steppers[NUM_MOTORS];

void setupMotors();

// Drives all motors toward kf.positions at a speed chosen so they all arrive
// together after kf.duration_ms, then blocks until every motor gets there.
void playKeyframe(const Keyframe &kf);
