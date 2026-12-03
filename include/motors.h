#pragma once

#include <AccelStepper.h>
#include "animation_types.h"

extern AccelStepper steppers[NUM_MOTORS];

void setupMotors();

// Disables the drivers (active LOW enable) so motors can be moved by hand.
void releaseMotors();

// Zeroes each motor's tracked position, without moving it.
void resetMotors();

// Converts a position in motor `motor`'s own unit (degrees, cm, ...) to steps.
long toSteps(uint8_t motor, float value);

// Drives all motors toward kf.positions at a speed chosen so they all arrive
// together after kf.duration_ms, then blocks until every motor gets there.
void playKeyframe(const Keyframe &kf);
