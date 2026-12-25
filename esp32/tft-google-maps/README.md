# TFT Offline Google Maps — Shivajinagar → Deccan, Pune

100% offline, standalone Google Maps-style turn-by-turn navigation display for **ESP32 + 1.8" ST7735 Color TFT (128×160 Portrait)**, double-buffered at 50 FPS over 40 MHz SPI.

## Route & Offline Map Features
- **Live Route**: **Shivajinagar (Simla Office Chowk)** → **JM Road** (Sancheti, Bal Gandharva) → **Jhansi Rani Chowk** → **Ghole Road** → **FC Road** (Fergusson College, Goodluck Chowk) → **Deccan Gymkhana**.
- **Google Maps UI**:
  - Top green **Turn-by-Turn Navigation Banner** with live distance countdown, maneuver arrows, and street name.
  - Vector map with **Mutha River**, parks (**Sambhaji Park**, **Fergusson Hill**, **Kamala Nehru Park**), arterial & local roads, and **live traffic color hints** (blue/amber/red).
  - Smooth **animated blue navigation chevron** with pulsing accuracy ring and destination **Red Google Maps Pin**.
  - Bottom **ETA, remaining distance, speed (`km/h`), and progress bar** card.

## Wiring (Same as `tft-*` projects)
| ST7735 Pin | ESP32 GPIO |
|---|---|
| `CS` | `GPIO 5` |
| `DC` | `GPIO 2` |
| `RST` | `GPIO 4` |
| `BL` | `GPIO 32` |
| `MOSI` (SDA) | `GPIO 23` |
| `SCK` (SCL) | `GPIO 18` |
| `BOOT` Button | `GPIO 0` |

## Controls (`BOOT` / GPIO 0)
- **Short press**: Cycle view mode (`DAY` Follow → `NIGHT` Dark Nav → `ALL` Route Overview)
- **Long press (0.6s)**: Pause / Resume navigation

## Build & Upload (PlatformIO)
```bash
cd tft-google-maps
pio run -t upload
```
