# Spotify Wrapped — 1.8" ST7735 TFT Display (ESP32)

A responsive **Spotify Wrapped Stories** experience for **ESP32-WROOM-32 + 1.8" ST7735 (`128×160`)**, featuring double-buffered `GFXcanvas16` rendering, Spotify Wrapped visual cards, auto-scrolling marquee text, flash persistence (`Preferences`), and live **Mac Spotify** sync.

## Wiring (ST7735 1.8" → ESP32)
| TFT Pin | ESP32 GPIO |
|---|---|
| `CS` | `5` |
| `DC` | `2` |
| `RST` | `4` |
| `BL` | `32` |
| `MOSI` / `SDA` | `23` |
| `SCK` / `SCL` | `18` |

- **BOOT button (`GPIO 0`)**: Short press = Next slide, Long press (0.6s) = Pause / Resume story.

## Build & Flash Firmware
```bash
cd tft-spotify-wrapped
pio run -t upload
```

## Sync Your Mac Spotify
1. **Live Now Playing (Zero Config)** — reads directly from `/Applications/Spotify.app` via AppleScript:
   ```bash
   python3 tft-spotify-wrapped/mac_spotify_sync.py
   ```
2. **Pull Real Top Artists / Tracks / Genres via Spotify Web API**:
   Create a free app at [developer.spotify.com](https://developer.spotify.com/dashboard) with redirect URI `http://127.0.0.1:8888/callback`, then run:
   ```bash
   python3 tft-spotify-wrapped/mac_spotify_sync.py --client-id YOUR_CLIENT_ID
   ```
3. **Import Spotify Data Export (`YourData`)** for exact minutes listened:
   ```bash
   python3 tft-spotify-wrapped/mac_spotify_sync.py --import-history ~/Downloads/Spotify\ Extended\ Streaming\ History
   ```
4. **Manual Edit**: Edit `tft-spotify-wrapped/wrapped_data.json` and run `mac_spotify_sync.py` to flash-save your Wrapped stats onto the ESP32.
