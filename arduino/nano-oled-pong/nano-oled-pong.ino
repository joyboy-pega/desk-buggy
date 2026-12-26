// ============================================================================
// Arduino Nano (ATmega328P) — Retro Pong on 0.96" SSD1306 OLED
// Display: I2C SSD1306 (A4 SDA, A5 SCL)
// Input: Potentiometer on A0 (or Up/Down buttons on D2/D3)
// ============================================================================
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_W 128
#define SCREEN_H 64
#define PIN_POT  A0
#define PIN_UP   2
#define PIN_DN   3

Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);

float ballX = 64, ballY = 32;
float ballVX = 2.0f, ballVY = 1.4f;
int16_t playerY = 24;
int16_t aiY = 24;
uint8_t playerScore = 0, aiScore = 0;
const uint8_t PADDLE_H = 14;
unsigned long lastFrame = 0;

void resetBall(int8_t dir) {
  ballX = 64;
  ballY = random(16, 48);
  ballVX = 2.0f * dir;
  ballVY = (random(0, 2) ? 1.3f : -1.3f);
}

void setup() {
  pinMode(PIN_UP, INPUT_PULLUP);
  pinMode(PIN_DN, INPUT_PULLUP);
  Serial.begin(115200);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    for (;;) delay(100);
  }
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
}

void loop() {
  unsigned long now = millis();
  if (now - lastFrame < 25) return;
  lastFrame = now;

  // Controls: buttons override pot if pressed
  if (digitalRead(PIN_UP) == LOW) playerY -= 3;
  else if (digitalRead(PIN_DN) == LOW) playerY += 3;
  else playerY = map(analogRead(PIN_POT), 0, 1023, 0, SCREEN_H - PADDLE_H);
  playerY = constrain(playerY, 0, SCREEN_H - PADDLE_H);

  // Simple AI
  int16_t aiCenter = aiY + PADDLE_H / 2;
  if (aiCenter < (int16_t)ballY - 2) aiY += 2;
  else if (aiCenter > (int16_t)ballY + 2) aiY -= 2;
  aiY = constrain(aiY, 0, SCREEN_H - PADDLE_H);

  // Ball physics
  ballX += ballVX;
  ballY += ballVY;
  if (ballY <= 1 || ballY >= SCREEN_H - 2) ballVY = -ballVY;

  if (ballX <= 6 && ballY >= playerY && ballY <= playerY + PADDLE_H) {
    ballVX = fabsf(ballVX) * 1.05f;
    ballX = 7;
  } else if (ballX >= SCREEN_W - 7 && ballY >= aiY && ballY <= aiY + PADDLE_H) {
    ballVX = -fabsf(ballVX) * 1.05f;
    ballX = SCREEN_W - 8;
  }

  if (ballX < 0) { aiScore++; resetBall(1); }
  if (ballX > SCREEN_W) { playerScore++; resetBall(-1); }

  display.clearDisplay();
  for (uint8_t y = 0; y < SCREEN_H; y += 6) display.drawFastVLine(64, y, 3, SSD1306_WHITE);
  display.fillRect(3, playerY, 3, PADDLE_H, SSD1306_WHITE);
  display.fillRect(SCREEN_W - 6, aiY, 3, PADDLE_H, SSD1306_WHITE);
  display.fillRect((int16_t)ballX - 1, (int16_t)ballY - 1, 3, 3, SSD1306_WHITE);

  display.setCursor(46, 2); display.print(playerScore);
  display.setCursor(76, 2); display.print(aiScore);
  display.display();
}
