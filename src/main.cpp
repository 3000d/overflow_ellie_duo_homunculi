#include <Arduino.h>
#include "motors.h"
#include "animations.h"
#include "switch.h"

enum Mode { HOMING, STOPPED, PLAYING, INTERACTIVE };

Mode mode = STOPPED;
bool hasHomed = false; // true once the reset switch has been engaged at least once since boot
bool haveActiveMove = false;
Keyframe activeTarget = {0, {0.0f, 0.0f}};

uint8_t animIndex = 0;
uint8_t kfIndex = 0;

bool interactivePendingAck = false;

Mode lastPrintedMode = STOPPED;

unsigned long moveStartMs = 0;
unsigned long lastActualDurationMs = 0;
bool haveMoveStart = false; // false until the first move has actually started

void printStatus();

const char *modeName(Mode m) {
  switch (m) {
    case HOMING: return "HOMING";
    case STOPPED: return "STOPPED";
    case PLAYING: return "PLAYING";
    case INTERACTIVE: return "INTERACTIVE";
  }
  return "?";
}

// Parses a frame out of either:
//   "1000,55,103"                  (CSV: duration_ms,pos0,pos1)
//   "{1000, {-67.26,83.75}},"      (pasted straight from animations_library.cpp)
// by pulling out numeric tokens in order and ignoring everything else
// (braces, commas, spaces) -- both formats are just 3 numbers in sequence.
bool parseFrame(const String &line, Keyframe &kf) {
  float values[3];
  uint8_t count = 0;
  int i = 0;
  int n = line.length();
  while (i < n && count < 3) {
    char c = line[i];
    bool signStart = (c == '-' && i + 1 < n && isDigit(line[i + 1]));
    if (isDigit(c) || signStart) {
      int start = i;
      if (c == '-') i++;
      while (i < n && (isDigit(line[i]) || line[i] == '.')) i++;
      values[count++] = line.substring(start, i).toFloat();
    } else {
      i++;
    }
  }
  if (count != 3) return false;

  kf.duration_ms = (uint32_t)values[0];
  kf.positions[0] = values[1];
  kf.positions[1] = values[2];
  return true;
}

void startKeyframeAt(uint8_t anim, uint8_t kf) {
  if (haveMoveStart) {
    lastActualDurationMs = millis() - moveStartMs; // actual time the previous frame took
  }
  animIndex = anim;
  kfIndex = kf;
  activeTarget = ANIMATIONS[animIndex].keyframes[kfIndex];
  haveActiveMove = startMove(activeTarget);
  moveStartMs = millis();
  haveMoveStart = true;
  printStatus();
}

void printStatus() {
  Serial.print(modeName(mode));
  if (!hasHomed) {
    Serial.print(" (needs homing)");
  }
  if (mode == PLAYING) {
    Serial.print(" anim=");
    Serial.print(ANIMATIONS[animIndex].name);
    Serial.print(" kf=");
    Serial.print(kfIndex);
  }
  Serial.print(" duration_ms=");
  Serial.print(activeTarget.duration_ms);
  Serial.print(" prev_actual_ms=");
  Serial.print(lastActualDurationMs);
  Serial.print(" target=");
  Serial.print(activeTarget.positions[0], 2);
  Serial.print(",");
  Serial.print(activeTarget.positions[1], 2);
  Serial.print(" current=");
  Serial.print(toUnits(0, steppers[0].currentPosition()), 2);
  Serial.print(",");
  Serial.println(toUnits(1, steppers[1].currentPosition()), 2);
  lastPrintedMode = mode;
}

void setup() {
  setupMotors();
  setupSwitch();
  Serial.begin(115200);
  Serial.println("READY");
}

void loop() {
  bool resetPressed, playPressed;
  readSwitch(resetPressed, playPressed);

  if (resetPressed) {
    if (mode != HOMING) {
      releaseMotors();
      haveActiveMove = false;
      mode = HOMING;
    }
    hasHomed = true;
  } else if (!playPressed) {
    mode = STOPPED;
  } else if (hasHomed && (mode == HOMING || mode == STOPPED)) {
    // fresh transition into play: reset state and start the first animation
    resetMotors();
    if (ANIMATION_COUNT > 0) {
      mode = PLAYING;
      startKeyframeAt(0, 0); // also prints status for the new frame
    }
  }
  // else: play engaged but never homed since boot -- stay put, ignore it,
  // so the arm never lurches from an unknown boot position toward a keyframe

  // report every state change or new frame, instead of polling at a fixed interval
  if (mode != lastPrintedMode) {
    printStatus();
  }

  // serial commands / frames, only while the play switch is engaged and
  // we're not mid-way through acking a previous interactive frame
  if ((mode == PLAYING || mode == INTERACTIVE) && !interactivePendingAck && Serial.available()) {
    String line = Serial.readStringUntil('\n');
    line.trim();
    if (line == "DEV" && mode == PLAYING) {
      mode = INTERACTIVE;
      Serial.println("INTERACTIVE");
      printStatus();
    } else if (line == "RUN" && mode == INTERACTIVE) {
      mode = PLAYING;
      Serial.println("PLAYING");
      startKeyframeAt(animIndex, kfIndex); // re-issue the move we paused on, to resume ticking
    } else if (mode == INTERACTIVE && line.length() > 0) {
      Keyframe kf;
      if (parseFrame(line, kf)) {
        if (haveMoveStart) {
          lastActualDurationMs = millis() - moveStartMs; // actual time the previous frame took
        }
        activeTarget = kf;
        haveActiveMove = startMove(kf);
        moveStartMs = millis();
        haveMoveStart = true;
        interactivePendingAck = true;
        printStatus(); // new frame
      } else {
        Serial.println("ERR:format, expected duration_ms,pos0,pos1");
      }
    }
  }

  bool moving = stepMotors();

  if (haveActiveMove && !moving) {
    haveActiveMove = false;
    if (mode == INTERACTIVE) {
      if (interactivePendingAck) {
        Serial.println("OK");
        interactivePendingAck = false;
      }
    } else if (mode == PLAYING) {
      uint8_t nextKf = kfIndex + 1;
      uint8_t nextAnim = animIndex;
      if (nextKf >= ANIMATIONS[animIndex].count) {
        nextKf = 0;
        nextAnim = (animIndex + 1) % ANIMATION_COUNT;
      }
      startKeyframeAt(nextAnim, nextKf); // also prints status for the new frame
    }
  }
}
