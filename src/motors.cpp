#include "motors.h"
#include <math.h>

// step, direction, enable pin per motor
// TODO: M3/M4 pins are placeholders (free on the Mega, clear of the switch on
// 4/5 and M1/M2 on 14-19) -- confirm against actual wiring before using them.
const uint8_t STEP_PINS[NUM_MOTORS] = {14, 17, 20, 23};
const uint8_t DIR_PINS[NUM_MOTORS] = {15, 18, 21, 24};
const uint8_t ENABLE_PINS[NUM_MOTORS] = {16, 19, 22, 25};

AccelStepper steppers[NUM_MOTORS] = {
    AccelStepper(AccelStepper::DRIVER, STEP_PINS[0], DIR_PINS[0]),
    AccelStepper(AccelStepper::DRIVER, STEP_PINS[1], DIR_PINS[1]),
    AccelStepper(AccelStepper::DRIVER, STEP_PINS[2], DIR_PINS[2]),
    AccelStepper(AccelStepper::DRIVER, STEP_PINS[3], DIR_PINS[3]),
};

// AccelStepper's run() recomputes speed (via a sqrt) on every single step, which
// on a 16MHz AVR reliably tops out around ~4000 steps/sec combined across both
// motors -- regardless of maxSpeed/acceleration -- per its own header ("The
// fastest motor speed that can be reliably supported is about 4000 steps per
// second at a clock frequency of 16 MHz"). That's the actual ceiling we were
// hitting, not these constants. So moves now run at constant speed via
// runSpeedToPosition() (no per-step sqrt, no ramp) instead of run(); this
// ceiling is now a real per-motor speed cap, no longer a before-ramp-kicks-in one.
// Caution: with no ramp, a move now jumps straight to this speed instead of
// accelerating into it -- too high and the motor can stall/skip on the first
// step rather than mid-move. Starting conservative; raise it only after
// confirming moves still track prev_actual_ms closely at the current value.
const float MAX_POSSIBLE_SPEED = 3000.0f; // steps/sec ceiling per motor, tune to your hardware

// Each motor's keyframe positions are in its own physical unit (degrees for
// a rotary axis, cm for a linear one); this is how many steps make up one
// unit, per motor. M3 (cm, linear) isn't wired yet -- when it is, extend
// this array to 3 entries with its real steps/cm figure.
const float STEPS_PER_UNIT[NUM_MOTORS] = {
    92.027f, // M1, degrees
    92.027f, // M2, degrees
    92.027f, // M3, degrees -- TODO: placeholder, re-measure for the real motor/gearing
    92.027f, // M4, degrees -- TODO: placeholder, re-measure for the real motor/gearing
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
    // No endstops yet: assume motors start at position 0.
    steppers[i].setCurrentPosition(0);
  }
}

void releaseMotors() {
  for (uint8_t i = 0; i < NUM_MOTORS; i++) {
    digitalWrite(ENABLE_PINS[i], HIGH); // active LOW: disables the driver
  }
}

void enableMotors() {
  for (uint8_t i = 0; i < NUM_MOTORS; i++) {
    digitalWrite(ENABLE_PINS[i], LOW); // active LOW: re-enables the driver
  }
}

void resetMotors() {
  enableMotors(); // re-enable in case releaseMotors() disabled it
  for (uint8_t i = 0; i < NUM_MOTORS; i++) {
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
    steppers[i].moveTo(targetSteps); // sets the target runSpeedToPosition() steps towards
    steppers[i].setSpeed(speed);     // constant speed, no accel ramp -- see MAX_POSSIBLE_SPEED note
    anyMoving = true;
  }
  return anyMoving;
}

bool stepMotors() {
  bool moving = false;
  for (uint8_t i = 0; i < NUM_MOTORS; i++) {
    if (steppers[i].distanceToGo() != 0) {
      steppers[i].runSpeedToPosition();
      moving = true;
    }
  }
  return moving;
}
