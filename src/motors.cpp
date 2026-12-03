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

void playKeyframe(const Keyframe &kf) {
  for (uint8_t i = 0; i < NUM_MOTORS; i++) {
    long distance = kf.positions[i] - steppers[i].currentPosition();
    if (kf.duration_ms == 0 || distance == 0) {
      steppers[i].setCurrentPosition(kf.positions[i]);
      continue;
    }
    float speed = fabs((float)distance) / (kf.duration_ms / 1000.0f);
    if (speed > MAX_POSSIBLE_SPEED) speed = MAX_POSSIBLE_SPEED;
    steppers[i].setMaxSpeed(speed);
    steppers[i].setAcceleration(ACCELERATION);
    steppers[i].moveTo(kf.positions[i]);
  }

  bool moving = true;
  while (moving) {
    moving = false;
    for (uint8_t i = 0; i < NUM_MOTORS; i++) {
      if (steppers[i].distanceToGo() != 0) {
        steppers[i].run();
        moving = true;
      }
    }
  }
}
