// ============================================================================
// Arduino Nano (ATmega328P) — Desk Buggy Servo & Buzzer Calibration
// Servo: D9 | Passive Buzzer: D8
// Serial (115200): send angle 0..180 or 's' to sweep
// ============================================================================
#include <Servo.h>

#define PIN_SERVO  9
#define PIN_BUZZER 8

Servo headServo;
bool autoSweep = true;
int pos = 90;
int dir = 2;

void chirp(uint16_t freq, uint16_t ms) {
  tone(PIN_BUZZER, freq, ms);
}

void setup() {
  Serial.begin(115200);
  headServo.attach(PIN_SERVO);
  headServo.write(pos);
  chirp(1200, 80);
  Serial.println(F("Nano Servo Tester: send 0..180 or 's' for sweep"));
}

void loop() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd == "s") {
      autoSweep = !autoSweep;
      chirp(autoSweep ? 1400 : 800, 60);
    } else if (cmd.length() > 0) {
      int a = constrain(cmd.toInt(), 0, 180);
      autoSweep = false;
      pos = a;
      headServo.write(pos);
      chirp(1000, 40);
      Serial.print(F("Angle: "));
      Serial.println(pos);
    }
  }

  if (autoSweep) {
    pos += dir;
    if (pos >= 150 || pos <= 30) {
      dir = -dir;
      chirp(950, 30);
    }
    headServo.write(pos);
    delay(20);
  }
}
