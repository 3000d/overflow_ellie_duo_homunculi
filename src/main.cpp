#include <Arduino.h>
#include "motors.h"
#include "animations.h"
#include "switch.h"

void playAnimation(const Animation &anim, bool &playPressed) {
  for (uint8_t i = 0; i < anim.count && playPressed; i++) {
    playKeyframe(anim.keyframes[i]);
  }
}

void setup() {
  setupMotors();
  setupSwitch();
}

void loop() {
  bool resetPressed, playPressed;
  readSwitch(resetPressed, playPressed);
  if (playPressed) {
    resetMotors();
    for (uint8_t a = 0; a < ANIMATION_COUNT; a++) {
      playAnimation(ANIMATIONS[a], playPressed);
      delay(300);
      if (!playPressed) {
        break;
      }
    }
  }
  // manual homing process
  if(resetPressed) {
    releaseMotors();
    delay(1000);
  }
}
