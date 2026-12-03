#include "motors.h"
#include <math.h>

// step, direction, enable pin per motor
const uint8_t STEP_PINS[NUM_MOTORS] = {14, 17};
const uint8_t DIR_PINS[NUM_MOTORS] = {15, 18};
const uint8_t ENABLE_PINS[NUM_MOTORS] = {16, 19};

AccelStepper steppers[NUM_MOTORS] = {
    AccelStepper(AccelStepper::DRIVER, STEP_PINS[0], DIR_PINS[0]),
    AccelStepper(AccelStepper::DRIVER, STEP_PINS[1], DIR_PINS[1]),
};

const float MAX_POSSIBLE_SPEED = 1840.0f; // steps/sec ceiling, tune to your hardware
const float ACCELERATION = 1840.0f;       // steps/sec^2, kept high so speed (not ramp) sets the timing

// Each motor's keyframe positions are in its own physical unit (degrees for
// a rotary axis, cm for a linear one); this is how many steps make up one
// unit, per motor. M3 (cm, linear) isn't wired yet -- when it is, extend
// this array to 3 entries with its real steps/cm figure.
const float STEPS_PER_UNIT[NUM_MOTORS] = {
    92.027f, // M1, degrees
    92.027f, // M2, degrees
    // TODO: 3rd entry for M3, steps/cm (linear) -- placeholder until measured
};

long toSteps(uint8_t motor, float value) {
  return lround(value * STEPS_PER_UNIT[motor]);
}

float toUnits(uint8_t motor, long steps) {
  return (float)steps / STEPS_PER_UNIT[motor];
}

void setupMotors() {
  for (uint8_t i = 0; i < NUM_MOTORS; i++) {
    pinMode(ENABLE_PINS[i], OUTPUT);
    digitalWrite(ENABLE_PINS[i], LOW); // active LOW: enables the driver

    steppers[i].setMaxSpeed(MAX_POSSIBLE_SPEED);
    steppers[i].setAcceleration(ACCELERATION);
    // No endstops yet: assume motors start at position 0.
    steppers[i].setCurrentPosition(0);
  }
}

void releaseMotors() {
  for (uint8_t i = 0; i < NUM_MOTORS; i++) {
    digitalWrite(ENABLE_PINS[i], HIGH); // active LOW: disables the driver
  }
}

void resetMotors() {
  for (uint8_t i = 0; i < NUM_MOTORS; i++) {
    digitalWrite(ENABLE_PINS[i], LOW); // re-enable in case releaseMotors() disabled it
    steppers[i].setCurrentPosition(0);
  }
}

bool startMove(const Keyframe &kf) {
  bool anyMoving = false;
  for (uint8_t i = 0; i < NUM_MOTORS; i++) {
    long targetSteps = toSteps(i, kf.positions[i]);
    long distance = targetSteps - steppers[i].currentPosition();
    if (kf.duration_ms == 0 || distance == 0) {
      steppers[i].setCurrentPosition(targetSteps);
      continue;
    }
    float speed = fabs((float)distance) / (kf.duration_ms / 1000.0f);
    if (speed > MAX_POSSIBLE_SPEED) speed = MAX_POSSIBLE_SPEED;
    steppers[i].setMaxSpeed(speed);
    steppers[i].setAcceleration(ACCELERATION);
    steppers[i].moveTo(targetSteps);
    anyMoving = true;
  }
  return anyMoving;
}

bool stepMotors() {
  bool moving = false;
  for (uint8_t i = 0; i < NUM_MOTORS; i++) {
    if (steppers[i].distanceToGo() != 0) {
      steppers[i].run();
      moving = true;
    }
  }
  return moving;
}
