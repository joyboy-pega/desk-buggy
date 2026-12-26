// ============================================================================
// Arduino Nano (ATmega328P) — Analog Joystick & Button Telemetry
// VRx: A0, VRy: A1, SW: D2 (INPUT_PULLUP), PWM LED: D3
// Outputs CSV at 50 Hz over Serial (115200 baud)
// ============================================================================
#define PIN_VRX A0
#define PIN_VRY A1
#define PIN_SW  2
#define PIN_LED 3

void setup() {
  pinMode(PIN_SW, INPUT_PULLUP);
  pinMode(PIN_LED, OUTPUT);
  Serial.begin(115200);
  Serial.println(F("x,y,sw"));
}

void loop() {
  int rawX = analogRead(PIN_VRX);
  int rawY = analogRead(PIN_VRY);
  bool pressed = (digitalRead(PIN_SW) == LOW);

  int normX = map(rawX, 0, 1023, -100, 100);
  int normY = map(rawY, 0, 1023, -100, 100);

  uint8_t pwm = (uint8_t)constrain(abs(normX) + abs(normY), 0, 255);
  analogWrite(PIN_LED, pressed ? 255 : pwm);

  Serial.print(normX);
  Serial.print(',');
  Serial.print(normY);
  Serial.print(',');
  Serial.println(pressed ? 1 : 0);

  delay(20); // 50 Hz
}
