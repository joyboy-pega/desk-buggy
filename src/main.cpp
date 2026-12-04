// ESP32 ST7735 TFT Wi-Fi AP Live Brightness Controller
// Connect to Wi-Fi "ESP32-TFT" and open http://192.168.4.1
#include <Arduino.h>
#include <SPI.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>

// ---------- TFT DISPLAY PINS (ST7735 1.8" 160x128) ----------
#define TFT_CS         5
#define TFT_DC         2     // Shared with onboard blue LED
#define TFT_RST        4
#define TFT_BL        32     // Backlight PWM pin

// ---------- PWM SETTINGS (ESP32 Core 3.x) ----------
#define BL_PWM_FREQ   5000
#define BL_PWM_RES    8      // 8-bit: 0 - 255

// ---------- WIFI AP SETTINGS ----------
const char* AP_SSID = "ESP32-TFT";
const char* AP_PASS = "";    // Open network for instant connection

// ---------- COLORS (RGB565) ----------
#define C_BG          0x0000
#define C_WHITE       0xFFFF
#define C_RED         0xF904
#define C_GREEN       0x07E0
#define C_MUTED       0x7BEF
#define C_CARD        0x10A2
#define C_BORDER      0x2965

Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);
WebServer server(80);
Preferences prefs;

uint8_t currentBrightness = 200; // 0..255 (default ~78%)
int lastClientCount = -1;
bool needsRedraw = true;
unsigned long lastSaveTime = 0;
bool pendingSave = false;

// ---------- WEB UI HTML ----------
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0, user-scalable=no">
  <title>ESP32 TFT Brightness</title>
  <style>
    :root {
      --bg: #000000;
      --card: #111317;
      --border: #262930;
      --text: #ffffff;
      --muted: #8a8f99;
      --accent: #e01a22;
    }
    * { box-sizing: border-box; margin: 0; padding: 0; }
    body {
      background: var(--bg);
      color: var(--text);
      font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, monospace;
      display: flex;
      justify-content: center;
      align-items: center;
      min-height: 100vh;
      padding: 20px;
    }
    .panel {
      width: 100%;
      max-width: 380px;
      background: var(--card);
      border: 1px solid var(--border);
      border-radius: 20px;
      padding: 28px 24px;
      text-align: center;
    }
    .badge {
      display: inline-flex;
      align-items: center;
      gap: 8px;
      font-size: 12px;
      letter-spacing: 2px;
      color: var(--muted);
      text-transform: uppercase;
      margin-bottom: 18px;
    }
    .dot {
      width: 8px;
      height: 8px;
      border-radius: 50%;
      background: var(--accent);
      box-shadow: 0 0 8px var(--accent);
    }
    .val {
      font-size: 56px;
      font-weight: 700;
      letter-spacing: -2px;
      margin-bottom: 6px;
    }
    .sub {
      font-size: 12px;
      color: var(--muted);
      margin-bottom: 26px;
    }
    input[type="range"] {
      -webkit-appearance: none;
      width: 100%;
      height: 12px;
      border-radius: 999px;
      background: #22262e;
      outline: none;
      margin-bottom: 24px;
    }
    input[type="range"]::-webkit-slider-thumb {
      -webkit-appearance: none;
      width: 28px;
      height: 28px;
      border-radius: 50%;
      background: var(--text);
      border: 3px solid var(--accent);
      cursor: pointer;
    }
    .presets {
      display: grid;
      grid-template-columns: repeat(3, 1fr);
      gap: 10px;
    }
    button {
      background: #1a1d24;
      color: var(--text);
      border: 1px solid var(--border);
      border-radius: 12px;
      padding: 12px 0;
      font-size: 14px;
      font-weight: 600;
      cursor: pointer;
      transition: background 0.15s, border-color 0.15s;
    }
    button:active {
      background: var(--accent);
      border-color: var(--accent);
    }
  </style>
</head>
<body>
  <div class="panel">
    <div class="badge"><span class="dot"></span> ESP32 TFT DISPLAY</div>
    <div class="val" id="pct">78%</div>
    <div class="sub">LIVE BRIGHTNESS CONTROL</div>
    <input type="range" id="slider" min="0" max="255" value="200">
    <div class="presets">
      <button onclick="setVal(0)">OFF</button>
      <button onclick="setVal(26)">10%</button>
      <button onclick="setVal(64)">25%</button>
      <button onclick="setVal(128)">50%</button>
      <button onclick="setVal(191)">75%</button>
      <button onclick="setVal(255)">100%</button>
    </div>
  </div>
  <script>
    const slider = document.getElementById('slider');
    const pct = document.getElementById('pct');
    let inflight = false;
    let queued = null;

    function updateLabel(v) {
      pct.textContent = Math.round((v / 255) * 100) + '%';
    }

    async function sendVal(v) {
      if (inflight) { queued = v; return; }
      inflight = true;
      try {
        await fetch('/set?b=' + v);
      } catch (e) {}
      inflight = false;
      if (queued !== null) {
        const next = queued;
        queued = null;
        sendVal(next);
      }
    }

    function setVal(v) {
      slider.value = v;
      updateLabel(v);
      sendVal(v);
    }

    slider.addEventListener('input', () => {
      updateLabel(slider.value);
      sendVal(slider.value);
    });

    fetch('/status')
      .then(r => r.json())
      .then(d => {
        slider.value = d.brightness;
        updateLabel(d.brightness);
      })
      .catch(() => {});
  </script>
</body>
</html>
)rawliteral";

void applyBrightness(uint8_t val) {
    currentBrightness = val;
    ledcWrite(TFT_BL, currentBrightness);
    needsRedraw = true;
    pendingSave = true;
    lastSaveTime = millis();
}

void drawDisplay() {
    int clients = WiFi.softAPgetStationNum();
    int pct = (currentBrightness * 100 + 127) / 255;

    digitalWrite(TFT_CS, LOW);
    tft.fillScreen(C_BG);

    // Outer frame
    tft.drawRoundRect(3, 3, 154, 122, 8, C_BORDER);

    // Header
    tft.setTextSize(1);
    tft.setTextColor(C_MUTED);
    tft.setCursor(12, 12);
    tft.print("WIFI BRIGHTNESS");

    // Connection status dot
    tft.fillCircle(142, 15, 3, clients > 0 ? C_GREEN : C_RED);

    // Divider
    tft.drawFastHLine(12, 26, 136, C_BORDER);

    // Big percentage
    String pctStr = String(pct) + "%";
    tft.setTextSize(3);
    tft.setTextColor(C_WHITE);
    int16_t x1, y1;
    uint16_t tw, th;
    tft.getTextBounds(pctStr, 0, 0, &x1, &y1, &tw, &th);
    tft.setCursor((160 - tw) / 2, 40);
    tft.print(pctStr);

    // Brightness bar
    tft.drawRoundRect(14, 74, 132, 12, 4, C_BORDER);
    int fillW = map(currentBrightness, 0, 255, 0, 128);
    if (fillW > 0) {
        tft.fillRoundRect(16, 76, fillW, 8, 2, currentBrightness == 0 ? C_RED : C_WHITE);
    }

    // WiFi AP info at bottom
    tft.setTextSize(1);
    tft.setTextColor(C_MUTED);
    tft.setCursor(12, 96);
    tft.print("WIFI: ");
    tft.setTextColor(C_WHITE);
    tft.print(AP_SSID);

    tft.setTextColor(C_MUTED);
    tft.setCursor(12, 108);
    tft.print("URL:  ");
    tft.setTextColor(C_RED);
    tft.print(WiFi.softAPIP().toString());

    digitalWrite(TFT_CS, HIGH);
    digitalWrite(TFT_DC, LOW); // Keep onboard blue LED OFF
}

void handleRoot() {
    server.send_P(200, "text/html", INDEX_HTML);
}

void handleSet() {
    if (server.hasArg("b")) {
        int val = constrain(server.arg("b").toInt(), 0, 255);
        applyBrightness((uint8_t)val);
        server.send(200, "application/json", "{\"ok\":true,\"brightness\":" + String(currentBrightness) + "}");
    } else {
        server.send(400, "application/json", "{\"ok\":false}");
    }
}

void handleStatus() {
    server.send(200, "application/json", "{\"brightness\":" + String(currentBrightness) + "}");
}

void setup() {
    Serial.begin(115200);

    // Restore saved brightness (default 200)
    prefs.begin("tft_cfg", false);
    currentBrightness = prefs.getUChar("bright", 200);

    // Setup PWM backlight on GPIO 32
    ledcAttach(TFT_BL, BL_PWM_FREQ, BL_PWM_RES);
    ledcWrite(TFT_BL, currentBrightness);

    // Setup SPI & TFT
    pinMode(TFT_CS, OUTPUT);
    digitalWrite(TFT_CS, HIGH);
    SPI.begin(18, 19, 23);

    digitalWrite(TFT_CS, LOW);
    tft.initR(INITR_BLACKTAB);
    tft.setRotation(3);
    digitalWrite(TFT_CS, HIGH);

    // Start WiFi Access Point
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASS);

    // Setup Web Server routes
    server.on("/", HTTP_GET, handleRoot);
    server.on("/set", HTTP_GET, handleSet);
    server.on("/status", HTTP_GET, handleStatus);
    server.onNotFound(handleRoot);
    server.begin();

    drawDisplay();

    Serial.println("\n========================================");
    Serial.println("  ESP32 TFT WiFi Brightness Control");
    Serial.print("  WiFi SSID: ");
    Serial.println(AP_SSID);
    Serial.print("  Open URL:  http://");
    Serial.println(WiFi.softAPIP());
    Serial.println("========================================");
}

void loop() {
    server.handleClient();

    int clients = WiFi.softAPgetStationNum();
    if (clients != lastClientCount) {
        lastClientCount = clients;
        needsRedraw = true;
    }

    if (needsRedraw) {
        needsRedraw = false;
        drawDisplay();
    }

    // Save brightness to flash 1s after last slider change
    if (pendingSave && millis() - lastSaveTime > 1000) {
        pendingSave = false;
        prefs.putUChar("bright", currentBrightness);
    }

    delay(5);
}
