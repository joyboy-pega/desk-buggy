// ============================================================================
// Arduino Nano (ATmega328P) — Baymax / Desk Buggy Animated Eyes
// Display: 0.96" SSD1306 I2C OLED (128x64) -> SDA: A4, SCL: A5
// Libraries: Adafruit_GFX, Adafruit_SSD1306
// Serial (115200): '0'=Normal, '1'=Happy, '2'=Sleepy, '3'=Angry, 'b'=Blink
// ============================================================================
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_W 128
#define SCREEN_H 64
#define OLED_ADDR 0x3C

Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);

enum Mood : uint8_t { MOOD_NORMAL = 0, MOOD_HAPPY, MOOD_SLEEPY, MOOD_ANGRY };
Mood currentMood = MOOD_NORMAL;

int8_t lookX = 0;
int8_t targetLookX = 0;
bool blinking = false;
uint8_t blinkPhase = 0;
unsigned long lastBlinkMs = 0;
unsigned long lastLookMs = 0;
unsigned long lastFrameMs = 0;

void drawBaymaxEyes(int8_t ox, uint8_t eyeH) {
  int16_t lx = 36 + ox;
  int16_t rx = 92 + ox;
  int16_t cy = 32;

  // Connecting Baymax bridge line
  display.drawFastHLine(lx + 10, cy, (rx - 10) - (lx + 10), SSD1306_WHITE);
  display.drawFastHLine(lx + 10, cy + 1, (rx - 10) - (lx + 10), SSD1306_WHITE);

  if (eyeH <= 2) {
    display.fillRect(lx - 9, cy - 1, 18, 3, SSD1306_WHITE);
    display.fillRect(rx - 9, cy - 1, 18, 3, SSD1306_WHITE);
    return;
  }

  display.fillRoundRect(lx - 9, cy - eyeH / 2, 18, eyeH, 7, SSD1306_WHITE);
  display.fillRoundRect(rx - 9, cy - eyeH / 2, 18, eyeH, 7, SSD1306_WHITE);

  if (currentMood == MOOD_HAPPY) {
    display.fillRect(lx - 10, cy + 1, 20, eyeH / 2 + 2, SSD1306_BLACK);
    display.fillRect(rx - 10, cy + 1, 20, eyeH / 2 + 2, SSD1306_BLACK);
  } else if (currentMood == MOOD_ANGRY) {
    display.fillTriangle(lx - 10, cy - 10, lx + 10, cy - 10, lx + 10, cy - 2, SSD1306_BLACK);
    display.fillTriangle(rx - 10, cy - 10, rx + 10, cy - 10, rx - 10, cy - 2, SSD1306_BLACK);
  }
}

void setup() {
  Serial.begin(115200);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println(F("SSD1306 init failed"));
    for (;;) delay(100);
  }
  display.clearDisplay();
  display.display();
  Serial.println(F("Nano Desk Buddy Ready (0-3 mood, b=blink)"));
}

void loop() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c >= '0' && c <= '3') currentMood = (Mood)(c - '0');
    else if (c == 'b') { blinking = true; blinkPhase = 0; }
  }

  unsigned long now = millis();
  if (now - lastLookMs > 2400) {
    lastLookMs = now;
    targetLookX = random(-10, 11);
  }
  if (!blinking && now - lastBlinkMs > 3800) {
    lastBlinkMs = now;
    blinking = true;
    blinkPhase = 0;
  }

  if (now - lastFrameMs >= 33) {
    lastFrameMs = now;
    if (lookX < targetLookX) lookX++;
    else if (lookX > targetLookX) lookX--;

    uint8_t eyeH = (currentMood == MOOD_SLEEPY) ? 6 : 18;
    if (blinking) {
      if (blinkPhase < 3) eyeH = 2;
      else if (blinkPhase < 5) eyeH = 10;
      else blinking = false;
      blinkPhase++;
    }

    display.clearDisplay();
    drawBaymaxEyes(lookX, eyeH);
    display.display();
  }
}
