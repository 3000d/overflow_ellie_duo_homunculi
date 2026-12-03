#include <Arduino.h>
#include "motors.h"
#include "animations.h"

void playAnimation(const Animation &anim) {
  for (uint8_t i = 0; i < anim.count; i++) {
    playKeyframe(anim.keyframes[i]);
  }
}

void setup() {
  setupMotors();
}

void loop() {
  for (uint8_t a = 0; a < ANIMATION_COUNT; a++) {
    playAnimation(ANIMATIONS[a]);
    delay(300);
  }
}
