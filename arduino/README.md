# Arduino Nano Sketches (`arduino/`)

Standalone **Arduino Nano (ATmega328P)** `.ino` sketches designed for Arduino IDE (16 MHz AVR, 32 KB Flash, 2 KB SRAM).

| Sketch | Hardware | Pins |
|---|---|---|
| [`nano-oled-desk-buddy`](nano-oled-desk-buddy/nano-oled-desk-buddy.ino) | 0.96" SSD1306 I2C OLED | `SDA=A4`, `SCL=A5` |
| [`nano-oled-pong`](nano-oled-pong/nano-oled-pong.ino) | 0.96" SSD1306 OLED + Pot / Buttons | `SDA=A4`, `SCL=A5`, `POT=A0`, `UP=D2`, `DN=D3` |
| [`nano-tft-radar-hud`](nano-tft-radar-hud/nano-tft-radar-hud.ino) | 1.8" ST7735 TFT + HC-SR04 + Servo | `CS=D10`, `DC=D9`, `RST=D8`, `TRIG=D6`, `ECHO=D7`, `SERVO=D5` |
| [`nano-joystick-tester`](nano-joystick-tester/nano-joystick-tester.ino) | Analog Joystick + PWM LED | `VRx=A0`, `VRy=A1`, `SW=D2`, `LED=D3` |
| [`nano-servo-sweep-tester`](nano-servo-sweep-tester/nano-servo-sweep-tester.ino) | SG90 Servo + Passive Buzzer | `SERVO=D9`, `BUZZER=D8` |

> **Libraries**: `Adafruit GFX Library`, `Adafruit SSD1306`, `Adafruit ST7735 and ST7789 Library`, `Servo`.
