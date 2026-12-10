#pragma once

#include <AccelStepper.h>
#include "animation_types.h"

extern AccelStepper steppers[NUM_MOTORS];

void setupMotors();

// Disables the drivers (active LOW enable) so motors can be moved by hand.
void releaseMotors();

// Re-enables the drivers, without touching tracked position (unlike resetMotors()).
void enableMotors();

// Zeroes each motor's tracked position, without moving it.
void resetMotors();

// Converts a position in motor `motor`'s own unit (degrees, cm, ...) to steps.
long toSteps(uint8_t motor, float value);

// Converts a step count back to motor `motor`'s own unit. Inverse of toSteps.
float toUnits(uint8_t motor, long steps);

// Non-blocking: computes per-motor speed so all motors arrive at kf.positions
// together after kf.duration_ms, and issues moveTo(). Call stepMotors() every
// loop() afterwards to actually drive the move. Returns true if any motor
// needs to move (false if every motor is already at its target).
bool startMove(const Keyframe &kf);

// Ticks every motor one step closer to its target. Call every loop().
// Returns true if any motor is still moving.
bool stepMotors();
