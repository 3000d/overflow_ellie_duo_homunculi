#include <Arduino.h>
#include "motors.h"

// Dev mode: receive one keyframe per line over serial as CSV
//   duration_ms,pos0,pos1
// where pos0/pos1 are in each motor's own unit (degrees for M1/M2), and
// play it immediately, acking with OK or ERR:<reason> so a sending tool
// knows when it's safe to send the next line.

bool parseLine(const String &line, Keyframe &kf) {
  int idx1 = line.indexOf(',');
  if (idx1 < 0) return false;
  int idx2 = line.indexOf(',', idx1 + 1);
  if (idx2 < 0) return false;
  if (line.indexOf(',', idx2 + 1) >= 0) return false; // too many fields

  kf.duration_ms = (uint32_t)line.substring(0, idx1).toInt();
  kf.positions[0] = line.substring(idx1 + 1, idx2).toFloat();
  kf.positions[1] = line.substring(idx2 + 1).toFloat();
  return true;
}

void setup() {
  setupMotors();
  Serial.begin(115200);
  Serial.println("READY");
}

void loop() {
  if (!Serial.available()) return;

  String line = Serial.readStringUntil('\n');
  line.trim();
  if (line.length() == 0) return;

  Keyframe kf;
  if (!parseLine(line, kf)) {
    Serial.println("ERR:format, expected duration_ms,pos0,pos1");
    return;
  }

  playKeyframe(kf);
  Serial.println("OK");
}
