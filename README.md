# 🤖 Desk Buggy — Smart Desktop Companion & Retro Display Suite

[![Platform: ESP32](https://img.shields.io/badge/Platform-ESP32%20%7C%20ESP32--C3-blue.svg?logo=espressif)](https://www.espressif.com/)
[![Framework: Arduino](https://img.shields.io/badge/Framework-Arduino%2FC%2B%2B-00979D.svg?logo=arduino)](https://www.arduino.cc/)
[![Build Tool: PlatformIO](https://img.shields.io/badge/Build-PlatformIO-orange.svg?logo=platformio)](https://platformio.org/)
[![FPS: 60 FPS](https://img.shields.io/badge/Performance-Up%20to%2060%20FPS-brightgreen.svg)]()
[![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)

An open-source embedded graphics ecosystem featuring **17+ firmware projects** designed for the **ESP32** and **ESP32-C3 SuperMini** microcontrollers, driving color TFT and monochrome OLED displays with custom rendering engines.

---

## 🗂️ Project Portfolio

### 🌈 1.8" ST7735 Color TFT Firmware (ESP32-WROOM-32 @ 240MHz, SPI)
| Project | Frame Rate | Key Highlights | Location |
|---|---|---|---|
| **🗺️ Offline Google Maps (Pune)** | **50 FPS** | 100% offline Shivajinagar → Deccan turn-by-turn nav, Day/Night/Overview modes, live ETA & traffic | [`esp32/tft-google-maps/`](esp32/tft-google-maps/) |
| **🎧 Spotify Wrapped Stories** | **60 FPS** | Offline 60 FPS Stories UI, NVS persistence & Mac sync helper (`mac_spotify_sync.py`) | [`esp32/tft-spotify-wrapped/`](esp32/tft-spotify-wrapped/) |
| **📷 MacBook FaceTime Streamer** | **30 FPS** | Live USB/Wi-Fi MacBook camera stream to ST7735 TFT via Swift/Python cable bridge | [`esp32/tft-macbook-cam/`](esp32/tft-macbook-cam/) |
| **🪪 Biometric Attendance Terminal** | **50 FPS** | Arigatoo & Infranex Dev boot, instant touch marked, NVS employee DB, non-blocking buzzer & Serial CLI | [`esp32/tft-nothing-attendance/`](esp32/tft-nothing-attendance/) |
| **🕹️ Dual-Axis Joystick & Mouse** | **50 FPS / 125 Hz** | Standalone BLE wireless mouse for macOS, real-time radar HUD, 50Hz serial visualizer & Web Serial studio | [`esp32/esp32-joystick/`](esp32/esp32-joystick/) |
| **🐙 Dev GitHub Telemetry Watch** | 30 FPS | Full-width developer HUD: NTP clock, Pune location, core temp, @joyboy-pega contributions & web control | [`esp32/tft-github-telemetry-watch/`](esp32/tft-github-telemetry-watch/) (and default [`src/`](src/)) |
| **🌸 Anime Telemetry Watch HUD**  | 30 FPS | 16-bit pixel art anime companion (blinking & breathing), NTP clock, Pune location, GitHub stats | [`esp32/tft-anime-telemetry-watch/`](esp32/tft-anime-telemetry-watch/) |
| **📟 Hangry Mood Scroll Badge**   | **50 FPS** | Double-buffered marquee ticker, iconic pastel pink `:( hangry`, web control portal & live text | [`esp32/tft-scroll-badge/`](esp32/tft-scroll-badge/) |
| **🌦️ Color TFT Weather Station**   | 30 FPS | Full 16-bit RGB565 color dashboard, Pune weather, NTP clock (ESP32-C3) | [`c3/tft-weather-station/`](c3/tft-weather-station/) |

### 📟 0.96" SSD1306 OLED Firmware (ESP32-C3 SuperMini @ 160MHz, I2C Fast Mode+)
| Project | Frame Rate | Key Highlights | Location |
|---|---|---|---|
| **🤖 Desk Buggy (Baymax)**        | 30 FPS | Baymax animated blinking eyes, I2C scanner & smooth interpolation | [`c3/oled-desk-buggy/`](c3/oled-desk-buggy/) |
| **🖥️ Macintosh Desk Buddy**        | **60 FPS** | 7 retro 1984 Mac moods, animated cursive `"hello."`, System 1.0 desktop | [`c3/oled-macintosh-buddy/`](c3/oled-macintosh-buddy/) |
| **🌡️ Macintosh Clock & Temp HUD**  | 30 FPS | Live clock, on-chip silicon core temp (°C/°F), 64-pt scrolling graph, NTP sync | [`c3/oled-macintosh-clock/`](c3/oled-macintosh-clock/) |
| **🔥 DOOM 60 FPS Engine**         | **60 FPS** | 128-ray 3D DDA raycaster, depth dithering, animated shotgun, 3D imps, PSX fire | [`c3/oled-doom/`](c3/oled-doom/) |
| **🐱 Chibi Cute Face Motion**      | **60 FPS** | Sparkly anime eyes, ear twitches, sub-pixel breathing, blinks, blush, floating hearts | [`c3/oled-chibi-face/`](c3/oled-chibi-face/) |
| **⚡ Sleeping Pikachu Companion**   | 33 FPS | Laying Pikachu snoozing, deep breathing, tail wags, cheek sparks, floating Zzz | [`c3/oled-pikachu/`](c3/oled-pikachu/) |
| **☀️ Weather & Clock Station**     | 33 FPS | Live Open-Meteo weather API, location badge, temp/humidity/wind, NTP clock, sky arc | [`c3/oled-weather-station/`](c3/oled-weather-station/) |

---

## 📚 Technical Design Specifications

Complete architectural, electrical, and mathematical design documents are available in the [`docs/`](docs/) directory:

- 🏛️ **[System Architecture (`docs/ARCHITECTURE.md`)](docs/ARCHITECTURE.md)** — Dual-MCU comparison, bus bandwidths (SPI vs 1.0 MHz I2C Fast Mode+), and memory layouts.
- 🔌 **[Hardware Design & Pinouts (`docs/HARDWARE_DESIGN.md`)](docs/HARDWARE_DESIGN.md)** — Complete wiring matrices, schematics, electrical power budgets, and pull-up resistor guides.
- 🎮 **[Engines Design Specification (`docs/ENGINES_DESIGN.md`)](docs/ENGINES_DESIGN.md)** — Breathing physics equations, DDA raycaster formulas, EMA temp filtering, and PSX fire cellular automata.

---

## ⚡ Master Hardware Pinouts

### 1. ESP32-WROOM-32 + 1.8" ST7735 TFT (Desk Buggy)
| ST7735 Pin | ESP32 GPIO | Function |
|---|---|---|
| **CS** | **GPIO 5** | SPI Chip Select |
| **A0 / DC** | **GPIO 2** | Data / Command |
| **RESET** | **GPIO 4** | Hardware Reset |
| **SDA / MOSI** | **GPIO 23** | SPI Master Out |
| **SCK / SCLK** | **GPIO 18** | SPI Clock |
| **AS608 TX / RX**| **GPIO 16 / 17** | Optical Fingerprint UART2 |
| **Buzzer (+)** | **GPIO 13** | PWM Audio Output |
| **VCC / GND** | **3.3V / GND** | Power Rails |

### 2. ESP32-C3 SuperMini + 0.96" SSD1306 OLED (Mac Desk Buddy / Clock / DOOM)
| SSD1306 OLED Pin | ESP32-C3 SuperMini Pin | Function |
|---|---|---|
| **SDA** | **GPIO 8** | I2C Data (Fast Mode+ 1.0 MHz) |
| **SCL** | **GPIO 9** | I2C Clock (Fast Mode+ 1.0 MHz) |
| **VCC** | **3.3V** | System Power |
| **GND** | **GND** | Ground |

---

## ⌨️ Serial Interactive Commands (115200 baud)

### Desk Buggy (BMO & Baymax)
- `c` or `m` — Toggle between **BMO** and **Baymax**
- `0` to `8` — Jump to specific facial expression
- `a` — Toggle autonomous idle breathing & blinking
- `s` — Trigger medical scan laser (Baymax) or chirp (BMO)
- `b` — Trigger natural multi-stage blink

### DOOM 60 FPS Engine
- `w` / `s` — Move forward / backward
- `a` / `d` — Rotate left / right
- `SPACE` or `f` — **Fire Double-Barrel Shotgun!**
- `m` — Toggle 2D radar mini-map overlay
- `auto` — Toggle autonomous marine bot patrol AI
- `1` / `2` / `3` — Switch between 3D Raycaster, PSX DOOM Fire, and Doomguy Showcase

### Macintosh Clock & Temp HUD
- `mode` — Cycle display modes (Window HUD, Giant Clock, Temp Graph)
- `time HH:MM:SS` — Set digital clock time manually
- `date YYYY-MM-DD` — Set date manually
- `wifi <SSID> <PASSWORD>` — Connect to Wi-Fi and sync via NTP internet time
- `temp` — Print live raw & filtered core temperatures

### Smart Weather & Clock Station
- `wifi <SSID> <PASSWORD>` — Connect to local Wi-Fi and auto-sync NTP & Open-Meteo
- `city <tokyo|london|ny|sf|blr|paris>` — Select city preset
- `loc <LAT> <LON> <CITY>` — Set custom GPS coordinates and city name
- `unit <C|F>` — Toggle Celsius / Fahrenheit
- `mode` — Cycle dashboard views (Main Station, Atmosphere Vitals, Celestial Sky Arc)
- `auto` — Toggle 8-second auto-cycling cards ON / OFF

---

## 🚀 Building & Flashing

This project uses [PlatformIO](https://platformio.org/).

### Flash Desk Buggy (ESP32-WROOM-32)
```bash
# Build & upload to ESP32
pio run -t upload
pio device monitor -b 115200
```

### Flash Offline Google Maps / TFT Firmware (ESP32-WROOM-32)
```bash
cd esp32/tft-google-maps
pio run -t upload
pio device monitor -b 115200
```

### Flash DOOM 60 FPS (ESP32-C3 SuperMini)
```bash
cd c3/oled-doom
pio run -t upload
pio device monitor -b 115200
```

### Flash Macintosh Desk Buddy (ESP32-C3 SuperMini)
```bash
cd c3/oled-macintosh-buddy
pio run -t upload
pio device monitor -b 115200
```

### Flash Macintosh Clock & Temp HUD (ESP32-C3 SuperMini)
```bash
cd c3/oled-macintosh-clock
pio run -t upload
pio device monitor -b 115200
```

### Flash Weather & Clock Station (ESP32-C3 SuperMini)
```bash
cd c3/oled-weather-station
pio run -t upload
pio device monitor -b 115200
```

---

## 🛠️ Repository Organization

```text
desk-buggy/
├── esp32/                              # ESP32-WROOM-32 Projects (esp32dev)
│   ├── esp32-joystick/                 # Dual-Axis BLE Mouse & Radar HUD (1.8" TFT)
│   ├── tft-anime-telemetry-watch/      # Anime Telemetry Watch HUD (1.8" TFT)
│   ├── tft-github-telemetry-watch/     # Dev GitHub Telemetry Watch HUD (1.8" TFT)
│   ├── tft-google-maps/                # Offline Pune Google Maps Nav 50 FPS (1.8" TFT)
│   ├── tft-macbook-cam/                # MacBook Camera Cable Streamer (1.8" TFT)
│   ├── tft-nothing-attendance/         # Biometric Attendance Terminal (1.8" TFT)
│   ├── tft-scroll-badge/               # Hangry Mood Scroll Badge (1.8" TFT)
│   └── tft-spotify-wrapped/            # Spotify Wrapped Stories UI 60 FPS (1.8" TFT)
├── c3/                                 # ESP32-C3 SuperMini Projects (esp32-c3-devkitm-1)
│   ├── macintosh-clock-temp/           # Legacy Macintosh Clock prototype
│   ├── macintosh-desk-buddy/           # Legacy Macintosh Desk Buddy prototype
│   ├── oled-chibi-face/                # Chibi Cute Face Motion 60 FPS (0.96" OLED)
│   ├── oled-desk-buggy/                # Desk Buggy (Baymax 0.96" OLED)
│   ├── oled-doom/                      # DOOM 60 FPS 3D Raycaster (0.96" OLED)
│   ├── oled-macintosh-buddy/           # Macintosh Desk Buddy 60 FPS (0.96" OLED)
│   ├── oled-macintosh-clock/           # Macintosh Clock & Temp HUD (0.96" OLED)
│   ├── oled-pikachu/                   # Sleeping Pikachu Companion (0.96" OLED)
│   ├── oled-weather-station/           # Smart Weather & Clock Station (0.96" OLED)
│   └── tft-weather-station/            # Color TFT Weather Station (1.8" TFT)
├── arduino/                            # Standalone Arduino IDE (.ino) sketches
├── docs/                               # Architectural & Hardware Design Specs
│   ├── ARCHITECTURE.md                 # System architecture, bus bandwidth, dual-MCU specs
│   ├── HARDWARE_DESIGN.md              # Wiring matrices, pinouts, and electrical budgets
│   └── ENGINES_DESIGN.md               # Rendering formulas, DDA raycaster, and state machines
├── src/                                # Default root PlatformIO target (ESP32 + ST7735)
├── web/                                # Next.js Web Serial Flasher & Studio
├── joystick.html                       # Standalone Cyberpunk Joystick Telemetry Studio
├── tools/                              # Helper flashing and port diagnosis utilities
├── rnd/                                # R&D / hackathon scratch experiments
├── platformio.ini                      # Root PlatformIO configuration
├── CHANGELOG.md                        # Release notes and project history
└── README.md                           # Project landing page
```

---

## 📜 License
Distributed under the **MIT License**. Created with passion for retro computing and embedded systems.
