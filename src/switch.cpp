#include <Arduino.h>
#include "switch.h"

const uint8_t SWITCH_PIN_A = 4; // reset
const uint8_t SWITCH_PIN_B = 5; // play

void setupSwitch() {
  pinMode(SWITCH_PIN_A, INPUT_PULLUP); // assuming active LOW switch  
  digitalWrite(SWITCH_PIN_A, HIGH); // enable pull-up resistor
  pinMode(SWITCH_PIN_B, INPUT_PULLUP); // assuming active LOW switch  
  digitalWrite(SWITCH_PIN_B, HIGH); // enable pull-up resistor
}

void readSwitch(bool &resetPressed, bool &playPressed) {
  resetPressed = digitalRead(SWITCH_PIN_A) == LOW;
  playPressed = digitalRead(SWITCH_PIN_B) == LOW;
}