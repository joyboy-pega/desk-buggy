// ============================================================================
// Offline Google Maps Navigation Display (1.8" ST7735 TFT, 128x160 Portrait)
// Route: Shivajinagar -> JM Road -> FC Road -> Deccan Gymkhana, Pune
// Double-buffered GFXcanvas16 @ 40 MHz SPI, 100% Offline Standalone
//
// Controls (BOOT button GPIO 0):
//   - Short press: Cycle Mode (Day Follow -> Night Follow -> Route Overview)
//   - Long press (0.6s): Pause / Resume navigation
// ============================================================================
#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <math.h>
#include "pune_map_data.h"

// ---------- TFT DISPLAY PINS (ST7735 1.8" 128x160) ----------
#define TFT_CS   5
#define TFT_DC   2
#define TFT_RST  4
#define TFT_BL   32
#define BTN_BOOT 0

#define SCREEN_W 128
#define SCREEN_H 160
#define TARGET_FRAME_MS 20  // 50 FPS smooth animation

// Layout zones (Portrait 128x160)
#define BANNER_H   28       // Top green turn-by-turn banner (0..27)
#define CARD_Y     128      // Bottom white/dark ETA card (128..159)
#define MAP_TOP    BANNER_H
#define MAP_BOT    CARD_Y

// ---------- THEME PALETTE (RGB565) ----------
struct MapPalette {
  uint16_t land;
  uint16_t park;
  uint16_t water;
  uint16_t building;
  uint16_t roadCasing;
  uint16_t roadFill;
  uint16_t arterialCasing;
  uint16_t arterialFill;
  uint16_t routeCasing;
  uint16_t routeFill;
  uint16_t routeDone;
  uint16_t trafficAmber;
  uint16_t trafficRed;
  uint16_t labelText;
  uint16_t labelHalo;
  uint16_t bannerBg;
  uint16_t bannerDark;
  uint16_t bannerText;
  uint16_t cardBg;
  uint16_t cardBorder;
  uint16_t cardText;
  uint16_t cardMuted;
  uint16_t etaGreen;
  uint16_t pinRed;
  uint16_t pinDarkRed;
  uint16_t puckBlue;
};

static const MapPalette THEME_DAY = {
  0xF79E, // land (#F1F3F4)
  0xC776, // park (#C3ECB2)
  0xAEDF, // water (#AADAFF)
  0xE73D, // building (#E3E6E8)
  0xDEF7, // roadCasing (#DADCE0)
  0xFFFF, // roadFill (#FFFFFF)
  0xEE4E, // arterialCasing (#E8C872)
  0xFF12, // arterialFill (#FDE293)
  0x1B3A, // routeCasing (#1967D2)
  0x443F, // routeFill (#4285F4)
  0x9DFD, // routeDone (#9BBDF9)
  0xFD20, // trafficAmber (#FFA500)
  0xE8E4, // trafficRed (#EA4335)
  0x5AEB, // labelText (#5F6368)
  0xFFFF, // labelHalo (#FFFFFF)
  0x0CEB, // bannerBg (#0F9D58)
  0x0C08, // bannerDark (#0B8043)
  0xFFFF, // bannerText (#FFFFFF)
  0xFFFF, // cardBg (#FFFFFF)
  0xD6BA, // cardBorder (#D5D7DB)
  0x2104, // cardText (#202124)
  0x5AEB, // cardMuted (#5F6368)
  0x1C07, // etaGreen (#188038)
  0xE8E4, // pinRed (#EA4335)
  0xA082, // pinDarkRed (#A50E0E)
  0x1B3A  // puckBlue (#1967D2)
};

static const MapPalette THEME_NIGHT = {
  0x2125, // land (#1F242D)
  0x19A5, // park (#1E352B)
  0x1168, // water (#172B44)
  0x2967, // building (#282E38)
  0x2987, // roadCasing (#2B313B)
  0x39E9, // roadFill (#373E4A)
  0x3A09, // arterialCasing (#3A414E)
  0x4AA8, // arterialFill (#4D5566)
  0x1B3A, // routeCasing (#1967D2)
  0x5CBF, // routeFill (#5E97F6)
  0x3A6D, // routeDone (#3B4D70)
  0xFD20, // trafficAmber
  0xE8E4, // trafficRed
  0x9CD3, // labelText (#9AA0A6)
  0x2125, // labelHalo
  0x0C08, // bannerBg (#0B8043)
  0x0325, // bannerDark (#066634)
  0xFFFF, // bannerText
  0x2104, // cardBg (#202124)
  0x39E7, // cardBorder (#3C4043)
  0xE73C, // cardText (#E8EAED)
  0x9CD3, // cardMuted (#9AA0A6)
  0x8652, // etaGreen (#81C995)
  0xE8E4, // pinRed
  0xA082, // pinDarkRed
  0x859F  // puckBlue (#8AB4F8)
};

enum ViewMode : uint8_t {
  MODE_DAY_FOLLOW = 0,
  MODE_NIGHT_FOLLOW,
  MODE_OVERVIEW
};

Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);
GFXcanvas16 canvas(SCREEN_W, SCREEN_H);

// ---------- NAVIGATION STATE ----------
float segLengths[ROUTE_COUNT - 1];
float cumLengths[ROUTE_COUNT];
float totalRouteMeters = 0.0f;

float currentDistMeters = 0.0f;
float simSpeedScale = 4.2f;       // ~4.2x real-time so full 2.45 km trip takes ~55s
bool paused = false;
bool arrived = false;
unsigned long arrivedAtMs = 0;
const unsigned long ARRIVE_HOLD_MS = 4500;

ViewMode viewMode = MODE_DAY_FOLLOW;
float camX = 0.0f;
float camY = 0.0f;
float camScale = 0.24f;           // pixels per meter (0.24 => ~530m across 128px)

// Button debounce
bool lastBtnState = HIGH;
unsigned long btnDownMs = 0;
bool btnHandledHold = false;
unsigned long lastFrameMs = 0;

// ---------- GEOMETRY & RENDERING HELPERS ----------
void precomputeRoute() {
  cumLengths[0] = 0.0f;
  for (uint8_t i = 0; i < ROUTE_COUNT - 1; i++) {
    float dx = ROUTE_PTS[i + 1].x - ROUTE_PTS[i].x;
    float dy = ROUTE_PTS[i + 1].y - ROUTE_PTS[i].y;
    segLengths[i] = sqrtf(dx * dx + dy * dy);
    cumLengths[i + 1] = cumLengths[i] + segLengths[i];
  }
  totalRouteMeters = cumLengths[ROUTE_COUNT - 1];
}

// Convert world meters -> screen pixels
inline void worldToScreen(float wx, float wy, int16_t& sx, int16_t& sy, float anchorY) {
  sx = (int16_t)lroundf((wx - camX) * camScale + (SCREEN_W * 0.5f));
  sy = (int16_t)lroundf((wy - camY) * camScale + anchorY);
}

// Fast viewport culling for segments
inline bool segVisible(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t pad) {
  int16_t minX = min(x0, x1) - pad;
  int16_t maxX = max(x0, x1) + pad;
  int16_t minY = min(y0, y1) - pad;
  int16_t maxY = max(y0, y1) + pad;
  return !(maxX < 0 || minX >= SCREEN_W || maxY < MAP_TOP || minY >= MAP_BOT);
}

// Smooth, gap-free capsule line segment using 2 triangles + round caps
void drawCapsule(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t r, uint16_t color) {
  if (!segVisible(x0, y0, x1, y1, r + 2)) return;
  if (r <= 0) {
    canvas.drawLine(x0, y0, x1, y1, color);
    return;
  }
  float dx = (float)(x1 - x0);
  float dy = (float)(y1 - y0);
  float len = sqrtf(dx * dx + dy * dy);
  if (len < 0.5f) {
    canvas.fillCircle(x0, y0, r, color);
    return;
  }
  float nx = -dy / len * r;
  float ny =  dx / len * r;

  int16_t ax = (int16_t)lroundf(x0 + nx), ay = (int16_t)lroundf(y0 + ny);
  int16_t bx = (int16_t)lroundf(x0 - nx), by = (int16_t)lroundf(y0 - ny);
  int16_t cx = (int16_t)lroundf(x1 - nx), cy = (int16_t)lroundf(y1 - ny);
  int16_t ex = (int16_t)lroundf(x1 + nx), ey = (int16_t)lroundf(y1 + ny);

  canvas.fillTriangle(ax, ay, bx, by, cx, cy, color);
  canvas.fillTriangle(ax, ay, cx, cy, ex, ey, color);
  if (r >= 2) {
    canvas.fillCircle(x0, y0, r, color);
    canvas.fillCircle(x1, y1, r, color);
  }
}

void drawOutlinedLabel(int16_t x, int16_t y, const char* txt, uint16_t fg, uint16_t halo) {
  int16_t len = strlen(txt);
  int16_t w = len * 6;
  int16_t lx = x - w / 2;
  int16_t ly = y - 4;
  if (lx + w < 0 || lx >= SCREEN_W || ly + 8 < MAP_TOP || ly >= MAP_BOT) return;

  canvas.setTextSize(1);
  canvas.setTextWrap(false);
  canvas.setTextColor(halo);
  canvas.setCursor(lx - 1, ly); canvas.print(txt);
  canvas.setCursor(lx + 1, ly); canvas.print(txt);
  canvas.setCursor(lx, ly - 1); canvas.print(txt);
  canvas.setCursor(lx, ly + 1); canvas.print(txt);
  canvas.setTextColor(fg);
  canvas.setCursor(lx, ly); canvas.print(txt);
}

// Sample current position, heading, speed, and next maneuver along route
struct NavSample {
  float x, y;
  float headingRad;
  float speedKmh;
  uint8_t segIdx;
  float distToNextTurnM;
  ManeuverType nextManeuver;
  const char* streetName;
};

NavSample sampleRoute(float distM) {
  NavSample s;
  if (distM <= 0.0f) distM = 0.0f;
  if (distM >= totalRouteMeters) distM = totalRouteMeters;

  uint8_t idx = 0;
  for (uint8_t i = 0; i < ROUTE_COUNT - 1; i++) {
    if (distM <= cumLengths[i + 1] || i == ROUTE_COUNT - 2) {
      idx = i;
      break;
    }
  }

  float segLen = segLengths[idx];
  float t = (segLen > 0.01f) ? (distM - cumLengths[idx]) / segLen : 0.0f;
  t = constrain(t, 0.0f, 1.0f);

  const RoutePoint& p0 = ROUTE_PTS[idx];
  const RoutePoint& p1 = ROUTE_PTS[idx + 1];

  s.x = p0.x + (p1.x - p0.x) * t;
  s.y = p0.y + (p1.y - p0.y) * t;
  s.headingRad = atan2f(p1.y - p0.y, p1.x - p0.x);
  s.speedKmh = p0.speedKmh + (p1.speedKmh - p0.speedKmh) * t;
  s.segIdx = idx;

  // Find next upcoming non-straight maneuver (or destination)
  uint8_t targetIdx = ROUTE_COUNT - 1;
  for (uint8_t j = idx + 1; j < ROUTE_COUNT; j++) {
    if (ROUTE_PTS[j].maneuver != MANEUVER_STRAIGHT) {
      targetIdx = j;
      break;
    }
  }
  s.distToNextTurnM = max(0.0f, cumLengths[targetIdx] - distM);
  s.nextManeuver = ROUTE_PTS[targetIdx].maneuver;
  s.streetName = ROUTE_PTS[idx + 1].street;
  return s;
}

// ---------- UI COMPONENTS ----------
void drawManeuverIcon(int16_t cx, int16_t cy, ManeuverType m, uint16_t col) {
  switch (m) {
    case MANEUVER_STRAIGHT:
      canvas.fillRect(cx - 1, cy - 6, 3, 13, col);
      canvas.fillTriangle(cx, cy - 9, cx - 5, cy - 3, cx + 5, cy - 3, col);
      break;
    case MANEUVER_RIGHT:
      canvas.fillRect(cx - 5, cy + 1, 3, 7, col);
      canvas.fillRect(cx - 5, cy - 3, 9, 4, col);
      canvas.fillTriangle(cx + 8, cy - 1, cx + 2, cy - 6, cx + 2, cy + 4, col);
      break;
    case MANEUVER_SLIGHT_RIGHT:
      canvas.fillRect(cx - 3, cy + 1, 3, 7, col);
      canvas.drawLine(cx - 2, cy + 2, cx + 4, cy - 5, col);
      canvas.drawLine(cx - 1, cy + 2, cx + 5, cy - 5, col);
      canvas.fillTriangle(cx + 6, cy - 7, cx, cy - 6, cx + 5, cy - 1, col);
      break;
    case MANEUVER_LEFT:
      canvas.fillRect(cx + 2, cy + 1, 3, 7, col);
      canvas.fillRect(cx - 4, cy - 3, 9, 4, col);
      canvas.fillTriangle(cx - 8, cy - 1, cx - 2, cy - 6, cx - 2, cy + 4, col);
      break;
    case MANEUVER_SLIGHT_LEFT:
      canvas.fillRect(cx, cy + 1, 3, 7, col);
      canvas.drawLine(cx + 1, cy + 2, cx - 5, cy - 5, col);
      canvas.drawLine(cx, cy + 2, cx - 6, cy - 5, col);
      canvas.fillTriangle(cx - 7, cy - 7, cx - 1, cy - 6, cx - 6, cy - 1, col);
      break;
    case MANEUVER_ARRIVE:
      // Checkered / destination pin icon
      canvas.fillCircle(cx, cy - 3, 5, col);
      canvas.fillTriangle(cx - 4, cy - 1, cx + 4, cy - 1, cx, cy + 7, col);
      canvas.fillCircle(cx, cy - 3, 2, 0x0CEB);
      break;
  }
}

void drawTopBanner(const NavSample& nav, const MapPalette& pal) {
  canvas.fillRect(0, 0, SCREEN_W, BANNER_H, pal.bannerBg);
  canvas.fillRect(0, BANNER_H - 2, SCREEN_W, 2, pal.bannerDark);

  // Maneuver box on left
  drawManeuverIcon(14, 13, arrived ? MANEUVER_ARRIVE : nav.nextManeuver, pal.bannerText);

  canvas.setTextWrap(false);
  canvas.setTextColor(pal.bannerText);

  if (arrived) {
    canvas.setTextSize(1);
    canvas.setCursor(30, 5);
    canvas.print("ARRIVED");
    canvas.setCursor(30, 15);
    canvas.print("Deccan Gymkhana");
    return;
  }

  // Distance to next maneuver
  char distBuf[16];
  if (nav.distToNextTurnM >= 1000.0f) {
    snprintf(distBuf, sizeof(distBuf), "%.1f km", nav.distToNextTurnM / 1000.0f);
  } else {
    int m = ((int)nav.distToNextTurnM / 10) * 10;
    if (m < 10) m = 10;
    snprintf(distBuf, sizeof(distBuf), "%d m", m);
  }

  canvas.setTextSize(1);
  canvas.setCursor(30, 5);
  canvas.print(distBuf);

  // Street name
  canvas.setCursor(30, 15);
  canvas.print(nav.streetName);

  // Subtle "LIVE" / Pause dot on top right
  if (paused) {
    canvas.fillRect(SCREEN_W - 11, 6, 2, 7, pal.bannerText);
    canvas.fillRect(SCREEN_W - 7, 6, 2, 7, pal.bannerText);
  } else {
    uint16_t pulse = ((millis() / 500) % 2 == 0) ? 0xFFFF : pal.bannerDark;
    canvas.fillCircle(SCREEN_W - 7, 9, 2, pulse);
  }
}

void drawBottomCard(const NavSample& nav, const MapPalette& pal) {
  canvas.fillRect(0, CARD_Y, SCREEN_W, SCREEN_H - CARD_Y, pal.cardBg);
  canvas.drawFastHLine(0, CARD_Y, SCREEN_W, pal.cardBorder);

  float remMeters = max(0.0f, totalRouteMeters - currentDistMeters);
  float remKm = remMeters / 1000.0f;
  // Estimate remaining minutes (~25 km/h Pune avg => ~2.4 min/km)
  int remMins = (int)ceilf(remKm * 2.4f);
  if (arrived || remMeters < 15.0f) remMins = 0;

  canvas.setTextWrap(false);
  if (arrived) {
    canvas.setTextColor(pal.etaGreen);
    canvas.setTextSize(1);
    canvas.setCursor(8, CARD_Y + 6);
    canvas.print("You have arrived!");

    canvas.setTextColor(pal.cardMuted);
    canvas.setCursor(8, CARD_Y + 18);
    canvas.print("Shivajinagar->Deccan");
  } else {
    // Big ETA in Google Green
    canvas.setTextColor(pal.etaGreen);
    canvas.setTextSize(1);
    canvas.setCursor(8, CARD_Y + 6);
    char etaBuf[16];
    snprintf(etaBuf, sizeof(etaBuf), "%d min", max(1, remMins));
    canvas.print(etaBuf);

    // Remaining distance
    canvas.setTextColor(pal.cardMuted);
    char kmBuf[20];
    snprintf(kmBuf, sizeof(kmBuf), " (%.1f km)", remKm);
    canvas.print(kmBuf);

    // Sub-row: Route description
    canvas.setCursor(8, CARD_Y + 18);
    canvas.print("via JM Rd & FC Rd");

    // Speed badge on right
    int spd = (int)lroundf(nav.speedKmh);
    char spdBuf[12];
    snprintf(spdBuf, sizeof(spdBuf), "%d", spd);
    int16_t bx = SCREEN_W - 30;
    int16_t by = CARD_Y + 5;
    canvas.drawRoundRect(bx, by, 25, 20, 4, pal.cardBorder);
    canvas.setTextColor(pal.cardText);
    canvas.setCursor(bx + (spd >= 10 ? 7 : 10), by + 3);
    canvas.print(spdBuf);
    canvas.setTextColor(pal.cardMuted);
    canvas.setCursor(bx + 2, by + 11);
    canvas.print("kmh");
  }

  // Bottom Google Blue progress bar
  float prog = constrain(currentDistMeters / totalRouteMeters, 0.0f, 1.0f);
  int16_t barW = (int16_t)(SCREEN_W * prog);
  canvas.fillRect(0, SCREEN_H - 3, SCREEN_W, 3, pal.cardBorder);
  if (barW > 0) {
    canvas.fillRect(0, SCREEN_H - 3, barW, 3, pal.routeFill);
  }
}

void drawNavChevron(int16_t cx, int16_t cy, float headingRad, const MapPalette& pal) {
  // Pulsing accuracy halo
  uint8_t pulseR = 10 + ((millis() / 120) % 4);
  canvas.drawCircle(cx, cy, pulseR, pal.routeFill);

  // White circular puck + shadow
  canvas.fillCircle(cx, cy + 1, 7, pal.cardBorder);
  canvas.fillCircle(cx, cy, 7, 0xFFFF);

  // Directional blue navigation arrow inside puck
  float ca = cosf(headingRad);
  float sa = sinf(headingRad);
  int16_t tipX = cx + (int16_t)lroundf(ca * 5.0f);
  int16_t tipY = cy + (int16_t)lroundf(sa * 5.0f);
  int16_t lX   = cx + (int16_t)lroundf(-ca * 3.5f - sa * 3.5f);
  int16_t lY   = cy + (int16_t)lroundf(-sa * 3.5f + ca * 3.5f);
  int16_t rX   = cx + (int16_t)lroundf(-ca * 3.5f + sa * 3.5f);
  int16_t rY   = cy + (int16_t)lroundf(-sa * 3.5f - ca * 3.5f);

  canvas.fillTriangle(tipX, tipY, lX, lY, rX, rY, pal.puckBlue);
}

void drawDestinationPin(int16_t px, int16_t py, const MapPalette& pal) {
  if (px < -10 || px > SCREEN_W + 10 || py < MAP_TOP - 10 || py > MAP_BOT + 12) return;
  int16_t bounce = arrived ? (int16_t)(sinf(millis() * 0.01f) * 2.0f) : 0;
  int16_t y = py - 8 + bounce;
  canvas.fillTriangle(px - 4, y + 2, px + 4, y + 2, px, py + bounce, pal.pinDarkRed);
  canvas.fillCircle(px, y, 5, pal.pinRed);
  canvas.fillCircle(px, y, 2, pal.pinDarkRed);
}

void drawCompassAndMode(const MapPalette& pal) {
  // Mini compass on top-right of map viewport
  int16_t cx = SCREEN_W - 12;
  int16_t cy = MAP_TOP + 12;
  canvas.fillCircle(cx, cy, 8, pal.cardBg);
  canvas.drawCircle(cx, cy, 8, pal.cardBorder);
  canvas.fillTriangle(cx, cy - 5, cx - 2, cy, cx + 2, cy, pal.pinRed);
  canvas.fillTriangle(cx, cy + 5, cx - 2, cy, cx + 2, cy, pal.cardMuted);

  // Mode tag on top-left of map viewport
  const char* tag = (viewMode == MODE_DAY_FOLLOW) ? "DAY" :
                    (viewMode == MODE_NIGHT_FOLLOW) ? "NIGHT" : "ALL";
  canvas.fillRoundRect(4, MAP_TOP + 4, 34, 11, 3, pal.cardBg);
  canvas.drawRoundRect(4, MAP_TOP + 4, 34, 11, 3, pal.cardBorder);
  canvas.setTextSize(1);
  canvas.setTextColor(pal.cardMuted);
  canvas.setCursor(7, MAP_TOP + 6);
  canvas.print(tag);
}

// ---------- MAIN FRAME RENDERER ----------
void renderFrame() {
  const MapPalette& pal = (viewMode == MODE_NIGHT_FOLLOW) ? THEME_NIGHT : THEME_DAY;
  NavSample nav = sampleRoute(currentDistMeters);

  // Update camera target
  float anchorY = (MAP_TOP + MAP_BOT) * 0.5f;
  if (viewMode == MODE_OVERVIEW) {
    // Fit entire Shivajinagar -> Deccan corridor (-830..260, -140..1500)
    camScale = 0.058f;
    camX = -260.0f;
    camY = 690.0f;
  } else {
    camScale = 0.25f;  // ~512m across screen width
    anchorY = MAP_TOP + (MAP_BOT - MAP_TOP) * 0.62f; // Car slightly lower for look-ahead
    // Smooth follow with slight forward look-ahead
    float targetX = nav.x + cosf(nav.headingRad) * 35.0f;
    float targetY = nav.y + sinf(nav.headingRad) * 35.0f;
    camX += (targetX - camX) * 0.25f;
    camY += (targetY - camY) * 0.25f;
  }

  // 1. Background land fill
  canvas.fillScreen(pal.land);

  // 2. Parks & Buildings (4-vertex quads) + Mutha River (centerline ribbon)
  for (uint8_t i = 0; i < AREA_COUNT; i++) {
    const PolyArea& a = AREAS[i];
    if (a.type == 1) {
      // Mutha River ribbon: draw as thick capsule along midpoints of banks
      int16_t rW = max((int16_t)4, (int16_t)lroundf(42.0f * camScale));
      for (uint8_t k = 0; k < 4; k++) {
        // Pair right bank (k) with left bank (9 - k)
        float mx0 = (a.pts[k].x + a.pts[9 - k].x) * 0.5f;
        float my0 = (a.pts[k].y + a.pts[9 - k].y) * 0.5f;
        float mx1 = (a.pts[k + 1].x + a.pts[8 - k].x) * 0.5f;
        float my1 = (a.pts[k + 1].y + a.pts[8 - k].y) * 0.5f;
        int16_t sx0, sy0, sx1, sy1;
        worldToScreen(mx0, my0, sx0, sy0, anchorY);
        worldToScreen(mx1, my1, sx1, sy1, anchorY);
        drawCapsule(sx0, sy0, sx1, sy1, rW, pal.water);
      }
      continue;
    }

    if (a.count == 4) {
      int16_t sx[4], sy[4];
      for (uint8_t k = 0; k < 4; k++) {
        worldToScreen(a.pts[k].x, a.pts[k].y, sx[k], sy[k], anchorY);
      }
      uint16_t col = (a.type == 0) ? pal.park : pal.building;
      canvas.fillTriangle(sx[0], sy[0], sx[1], sy[1], sx[2], sy[2], col);
      canvas.fillTriangle(sx[0], sy[0], sx[2], sy[2], sx[3], sy[3], col);
    }
  }

  // 3. Background Roads (casing pass then fill pass)
  for (uint8_t pass = 0; pass < 2; pass++) {
    for (uint8_t i = 0; i < ROAD_COUNT; i++) {
      const RoadSegment& rd = ROADS[i];
      int16_t baseR = (rd.width == 3) ? (int16_t)lroundf(11.0f * camScale)
                    : (rd.width == 2) ? (int16_t)lroundf(8.0f * camScale)
                                      : (int16_t)lroundf(5.5f * camScale);
      if (baseR < 1) baseR = 1;
      int16_t r = (pass == 0) ? (baseR + 1) : baseR;
      uint16_t col = (pass == 0)
        ? (rd.isArterial ? pal.arterialCasing : pal.roadCasing)
        : (rd.isArterial ? pal.arterialFill   : pal.roadFill);

      for (uint8_t k = 0; k < rd.count - 1; k++) {
        int16_t x0, y0, x1, y1;
        worldToScreen(rd.pts[k].x, rd.pts[k].y, x0, y0, anchorY);
        worldToScreen(rd.pts[k + 1].x, rd.pts[k + 1].y, x1, y1, anchorY);
        drawCapsule(x0, y0, x1, y1, r, col);
      }
    }
  }

  // 4. Active Google Maps Blue Route (with traversed fade & Pune traffic hints)
  int16_t routeR = (viewMode == MODE_OVERVIEW) ? 2 : 3;
  // Casing
  for (uint8_t i = 0; i < ROUTE_COUNT - 1; i++) {
    int16_t x0, y0, x1, y1;
    worldToScreen(ROUTE_PTS[i].x, ROUTE_PTS[i].y, x0, y0, anchorY);
    worldToScreen(ROUTE_PTS[i + 1].x, ROUTE_PTS[i + 1].y, x1, y1, anchorY);
    drawCapsule(x0, y0, x1, y1, routeR + 1, pal.routeCasing);
  }
  // Inner route fill
  for (uint8_t i = 0; i < ROUTE_COUNT - 1; i++) {
    int16_t x0, y0, x1, y1;
    worldToScreen(ROUTE_PTS[i].x, ROUTE_PTS[i].y, x0, y0, anchorY);
    worldToScreen(ROUTE_PTS[i + 1].x, ROUTE_PTS[i + 1].y, x1, y1, anchorY);

    uint16_t col = pal.routeFill;
    if (i < nav.segIdx) {
      col = pal.routeDone; // Already traversed
    } else if (ROUTE_PTS[i + 1].traffic == 2) {
      col = pal.trafficRed;
    } else if (ROUTE_PTS[i + 1].traffic == 1) {
      col = pal.trafficAmber;
    }
    drawCapsule(x0, y0, x1, y1, routeR, col);
  }

  // 5. Origin Dot (Shivajinagar) & Destination Pin (Deccan)
  int16_t ox, oy, dx, dy;
  worldToScreen(ROUTE_PTS[0].x, ROUTE_PTS[0].y, ox, oy, anchorY);
  worldToScreen(ROUTE_PTS[ROUTE_COUNT - 1].x, ROUTE_PTS[ROUTE_COUNT - 1].y, dx, dy, anchorY);
  if (oy >= MAP_TOP - 6 && oy <= MAP_BOT + 6) {
    canvas.fillCircle(ox, oy, 4, 0xFFFF);
    canvas.drawCircle(ox, oy, 4, pal.routeCasing);
  }
  drawDestinationPin(dx, dy, pal);

  // 6. Map Labels
  for (uint8_t i = 0; i < LABEL_COUNT; i++) {
    if (viewMode == MODE_OVERVIEW && LABELS[i].importance > 1) continue;
    int16_t lx, ly;
    worldToScreen(LABELS[i].x, LABELS[i].y, lx, ly, anchorY);
    drawOutlinedLabel(lx, ly, LABELS[i].text, pal.labelText, pal.labelHalo);
  }

  // 7. Moving Navigation Chevron (Car Puck)
  int16_t carX, carY;
  worldToScreen(nav.x, nav.y, carX, carY, anchorY);
  drawNavChevron(carX, carY, nav.headingRad, pal);

  // 8. Floating Compass & Mode Pill
  drawCompassAndMode(pal);

  // 9. Top Turn-by-Turn Banner & Bottom ETA Card (drawn last to clip map cleanly)
  drawTopBanner(nav, pal);
  drawBottomCard(nav, pal);

  // 10. Push double-buffered frame to ST7735
  tft.drawRGBBitmap(0, 0, canvas.getBuffer(), SCREEN_W, SCREEN_H);
}

// ---------- INPUT & SIMULATION ----------
void handleButton() {
  bool state = digitalRead(BTN_BOOT);
  unsigned long now = millis();
  if (state == LOW && lastBtnState == HIGH) {
    btnDownMs = now;
    btnHandledHold = false;
  } else if (state == LOW && !btnHandledHold && (now - btnDownMs > 600)) {
    paused = !paused;
    btnHandledHold = true;
  } else if (state == HIGH && lastBtnState == LOW) {
    if (!btnHandledHold && (now - btnDownMs > 40)) {
      viewMode = (ViewMode)((viewMode + 1) % 3);
    }
  }
  lastBtnState = state;
}

void updateSimulation(float dtSec) {
  if (paused) return;

  if (arrived) {
    if (millis() - arrivedAtMs >= ARRIVE_HOLD_MS) {
      // Loop back to Shivajinagar
      currentDistMeters = 0.0f;
      arrived = false;
    }
    return;
  }

  NavSample nav = sampleRoute(currentDistMeters);
  float metersPerSec = (nav.speedKmh / 3.6f) * simSpeedScale;
  currentDistMeters += metersPerSec * dtSec;

  if (currentDistMeters >= totalRouteMeters) {
    currentDistMeters = totalRouteMeters;
    arrived = true;
    arrivedAtMs = millis();
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_BOOT, INPUT_PULLUP);

  ledcAttach(TFT_BL, 5000, 8);
  ledcWrite(TFT_BL, 230);

  tft.initR(INITR_BLACKTAB);
  tft.setSPISpeed(40000000);
  tft.setRotation(0); // Portrait 128x160
  tft.fillScreen(0x0000);

  precomputeRoute();
  camX = ROUTE_PTS[0].x;
  camY = ROUTE_PTS[0].y;
  lastFrameMs = millis();

  Serial.println("{\"status\":\"tft_google_maps_pune_ready\",\"route\":\"Shivajinagar->Deccan\"}");
}

void loop() {
  handleButton();

  unsigned long now = millis();
  if (now - lastFrameMs >= TARGET_FRAME_MS) {
    float dtSec = (now - lastFrameMs) * 0.001f;
    if (dtSec > 0.1f) dtSec = 0.1f;
    lastFrameMs = now;

    updateSimulation(dtSec);
    renderFrame();
  }
}
