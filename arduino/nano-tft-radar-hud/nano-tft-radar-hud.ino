// ============================================================================
// Arduino Nano (ATmega328P) — Ultrasonic Sonar Radar HUD on 1.8" ST7735 TFT
// TFT SPI: CS=D10, DC=D9, RST=D8, MOSI=D11, SCK=D13
// HC-SR04: TRIG=D6, ECHO=D7 | Servo: D5
// ============================================================================
#include <SPI.h>
#include <Servo.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>

#define TFT_CS   10
#define TFT_DC    9
#define TFT_RST   8
#define PIN_TRIG  6
#define PIN_ECHO  7
#define PIN_SERVO 5

#define C_BG      0x0000
#define C_GREEN   0x07E0
#define C_DKGRN   0x0320
#define C_RED     0xF800

Adafruit_ST7735 tft(TFT_CS, TFT_DC, TFT_RST);
Servo radarServo;

int angle = 15;
int stepDir = 3;
const int CX = 80;
const int CY = 115;
const int MAX_R = 72;

int measureCm() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  long us = pulseIn(PIN_ECHO, HIGH, 12000);
  if (us == 0) return 999;
  return (int)(us * 0.034f / 2.0f);
}

void drawGrid() {
  tft.fillScreen(C_BG);
  tft.drawCircle(CX, CY, 24, C_DKGRN);
  tft.drawCircle(CX, CY, 48, C_DKGRN);
  tft.drawCircle(CX, CY, MAX_R, C_GREEN);
  tft.fillRect(0, CY + 1, 160, 128 - CY, C_BG);
  tft.drawFastHLine(8, CY, 144, C_GREEN);
  tft.setTextColor(C_GREEN, C_BG);
  tft.setTextSize(1);
  tft.setCursor(4, 4);
  tft.print(F("NANO SONAR RADAR"));
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  radarServo.attach(PIN_SERVO);
  tft.initR(INITR_BLACKTAB);
  tft.setRotation(1); // 160x128 Landscape
  drawGrid();
}

void loop() {
  radarServo.write(angle);
  delay(25);
  int distCm = measureCm();

  float rad = radians((float)angle);
  int xEnd = CX - (int)(cosf(rad) * MAX_R);
  int yEnd = CY - (int)(sinf(rad) * MAX_R);

  // Sweep ray
  tft.drawLine(CX, CY, xEnd, yEnd, C_GREEN);
  if (distCm < 80) {
    int r = map(distCm, 0, 80, 4, MAX_R);
    int bx = CX - (int)(cosf(rad) * r);
    int by = CY - (int)(sinf(rad) * r);
    tft.fillCircle(bx, by, 2, C_RED);
  }

  tft.fillRect(4, 14, 110, 10, C_BG);
  tft.setCursor(4, 14);
  tft.setTextColor(C_GREEN, C_BG);
  tft.print(F("ANG:")); tft.print(angle);
  tft.print(F(" DST:")); tft.print(distCm < 200 ? distCm : 0); tft.print(F("cm"));

  delay(20);
  tft.drawLine(CX, CY, xEnd, yEnd, C_DKGRN);

  angle += stepDir;
  if (angle >= 165 || angle <= 15) {
    stepDir = -stepDir;
    drawGrid();
  }
}
