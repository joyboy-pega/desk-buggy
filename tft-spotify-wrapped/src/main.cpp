// ============================================================================
// Spotify Wrapped 1.8" ST7735 TFT Display (128x160 Portrait, 60 FPS)
// 100% Offline Standalone Stories UI + Pixel-Clipped Responsive Layout
// ============================================================================
#include <Arduino.h>
#include <SPI.h>
#include <Preferences.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <ArduinoJson.h>
#include <math.h>

// ---------- TFT DISPLAY PINS (ST7735 1.8" 128x160) ----------
#define TFT_CS   5
#define TFT_DC   2
#define TFT_RST  4
#define TFT_BL   32
#define BTN_BOOT 0   // Short press = next slide, hold 0.6s = pause/resume

#define SCREEN_W 128
#define SCREEN_H 160
#define TARGET_FRAME_MS 16  // ~60 FPS

// ---------- SPOTIFY WRAPPED RGB565 PALETTE ----------
#define C_BG          0x0841  // #0A0A0C Deep Spotify Charcoal
#define C_CARD        0x18E3  // #18181A Elevated Card
#define C_CARD_ALT    0x2124  // #212124 Subtle Row
#define C_BORDER      0x3186  // #303030
#define C_WHITE       0xFFFF
#define C_MUTED       0x9CD3  // #9B9B9B
#define C_DIM         0x52AA  // #535353
#define C_SPOTIFY     0x1DE8  // #1DB954 Spotify Green
#define C_SPOTIFY_DK  0x0B23  // Dark Spotify Green
#define C_PURPLE      0x781F  // #7B1FA2 Wrapped Purple
#define C_PURPLE_DK   0x280B  // Deep Purple Card
#define C_PINK        0xF970  // #FF2D78 Wrapped Hot Pink
#define C_PINK_DK     0x6008  // Deep Pink
#define C_CYAN        0x07DF  // #00F0FF Electric Cyan
#define C_GOLD        0xFEA0  // #FFD700 Gold

Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);
GFXcanvas16 canvas(SCREEN_W, SCREEN_H);
Preferences prefs;

// ---------- DATA MODEL ----------
struct TrackItem {
  String title;
  String artist;
};

struct GenreItem {
  String name;
  uint8_t pct;
};

struct WrappedData {
  String userName = "JOY";
  uint16_t year = 2026;
  uint32_t minutesListened = 42850;
  uint8_t topPercent = 2;
  String topArtists[5] = {"The Weeknd", "Daft Punk", "Tame Impala", "Fred again..", "Kavinsky"};
  uint16_t artistPlays[5] = {840, 620, 510, 430, 360};
  TrackItem topTracks[5] = {
    {"Blinding Lights", "The Weeknd"},
    {"Instant Crush", "Daft Punk"},
    {"Let It Happen", "Tame Impala"},
    {"Delilah (pull me out)", "Fred again.."},
    {"Nightcall", "Kavinsky"}
  };
  GenreItem topGenres[5] = {
    {"Synthwave", 34},
    {"Indie Pop", 26},
    {"Electronic", 18},
    {"Alt Rock", 13},
    {"Lo-Fi Beats", 9}
  };
  String personality = "TIME TRAVELER";
  String auraMood1 = "EUPHORIC";
  String auraMood2 = "NOCTURNAL";
  String peakHour = "11 PM";
  uint32_t totalSongs = 1482;
};

WrappedData wrapped;

// ---------- STORY NAVIGATION STATE ----------
const uint8_t NUM_SLIDES = 7;
const unsigned long SLIDE_DURATION_MS = 6500;
uint8_t currentSlide = 0;
bool paused = false;
unsigned long slideStartMs = 0;
unsigned long lastFrameMs = 0;
String serialBuf;

// ---------- BUTTON DEBOUNCE ----------
bool lastBtnState = HIGH;
unsigned long btnDownMs = 0;
bool btnHandledHold = false;

// ============================================================================
// PERSISTENCE (NVS)
// ============================================================================
void saveWrappedToNVS() {
  prefs.begin("spotify-wrap", false);
  prefs.putString("user", wrapped.userName);
  prefs.putUShort("year", wrapped.year);
  prefs.putULong("mins", wrapped.minutesListened);
  prefs.putUChar("topPct", wrapped.topPercent);
  prefs.putULong("songs", wrapped.totalSongs);
  prefs.putString("pers", wrapped.personality);
  prefs.putString("mood1", wrapped.auraMood1);
  prefs.putString("mood2", wrapped.auraMood2);
  prefs.putString("peak", wrapped.peakHour);

  for (int i = 0; i < 5; i++) {
    prefs.putString(("a" + String(i)).c_str(), wrapped.topArtists[i]);
    prefs.putUShort(("ap" + String(i)).c_str(), wrapped.artistPlays[i]);
    prefs.putString(("tt" + String(i)).c_str(), wrapped.topTracks[i].title);
    prefs.putString(("ta" + String(i)).c_str(), wrapped.topTracks[i].artist);
    prefs.putString(("gn" + String(i)).c_str(), wrapped.topGenres[i].name);
    prefs.putUChar(("gp" + String(i)).c_str(), wrapped.topGenres[i].pct);
  }
  prefs.end();
}

void loadWrappedFromNVS() {
  prefs.begin("spotify-wrap", true);
  if (!prefs.isKey("mins")) {
    prefs.end();
    return;
  }
  wrapped.userName = prefs.getString("user", wrapped.userName);
  wrapped.year = prefs.getUShort("year", wrapped.year);
  wrapped.minutesListened = prefs.getULong("mins", wrapped.minutesListened);
  wrapped.topPercent = prefs.getUChar("topPct", wrapped.topPercent);
  wrapped.totalSongs = prefs.getULong("songs", wrapped.totalSongs);
  wrapped.personality = prefs.getString("pers", wrapped.personality);
  wrapped.auraMood1 = prefs.getString("mood1", wrapped.auraMood1);
  wrapped.auraMood2 = prefs.getString("mood2", wrapped.auraMood2);
  wrapped.peakHour = prefs.getString("peak", wrapped.peakHour);

  for (int i = 0; i < 5; i++) {
    wrapped.topArtists[i] = prefs.getString(("a" + String(i)).c_str(), wrapped.topArtists[i]);
    wrapped.artistPlays[i] = prefs.getUShort(("ap" + String(i)).c_str(), wrapped.artistPlays[i]);
    wrapped.topTracks[i].title = prefs.getString(("tt" + String(i)).c_str(), wrapped.topTracks[i].title);
    wrapped.topTracks[i].artist = prefs.getString(("ta" + String(i)).c_str(), wrapped.topTracks[i].artist);
    wrapped.topGenres[i].name = prefs.getString(("gn" + String(i)).c_str(), wrapped.topGenres[i].name);
    wrapped.topGenres[i].pct = prefs.getUChar(("gp" + String(i)).c_str(), wrapped.topGenres[i].pct);
  }
  prefs.end();
}

// ============================================================================
// 60 FPS EASING & RESPONSIVE UI HELPERS
// ============================================================================
float easeOutCubic(float t) {
  if (t <= 0.0f) return 0.0f;
  if (t >= 1.0f) return 1.0f;
  float u = 1.0f - t;
  return 1.0f - u * u * u;
}

int slideOffsetY(unsigned long elapsedMs, unsigned long durationMs = 280) {
  float t = easeOutCubic((float)elapsedMs / (float)durationMs);
  return (int)((1.0f - t) * 20.0f);
}

String formatNumber(uint32_t n) {
  String s = String(n);
  int len = s.length();
  if (len <= 3) return s;
  String out = "";
  int cnt = 0;
  for (int i = len - 1; i >= 0; i--) {
    out = s[i] + out;
    cnt++;
    if (cnt % 3 == 0 && i > 0) out = "," + out;
  }
  return out;
}

// Pixel-clipped 60 FPS marquee: never overwrites badges, borders, or margins!
void drawMarqueeText(const String& text, int x, int y, int maxW, uint16_t color, uint8_t size, unsigned long elapsedMs, bool centerIfFits = false) {
  if (size > 2) size = 2;
  int charW = 6 * size;
  int charH = 8 * size;
  int textW = text.length() * charW;

  canvas.setTextSize(size);
  canvas.setTextColor(color);
  canvas.setTextWrap(false);

  if (textW <= maxW) {
    int drawX = centerIfFits ? (x + (maxW - textW) / 2) : x;
    canvas.setCursor(drawX, y);
    canvas.print(text);
    return;
  }

  // Save pixels just outside [x, x + maxW) so partial characters never bleed
  uint16_t* buf = canvas.getBuffer();
  int W = canvas.width();
  int H = canvas.height();
  int guardW = charW;
  uint16_t leftSave[12 * 16];
  uint16_t rightSave[12 * 16];

  int lx0 = max(0, x - guardW);
  int lx1 = max(0, x);
  int rx0 = min(W, x + maxW);
  int rx1 = min(W, x + maxW + guardW);

  for (int row = 0; row < charH; row++) {
    int py = y + row;
    if (py < 0 || py >= H) continue;
    for (int px = lx0; px < lx1; px++) {
      leftSave[row * 12 + (px - lx0)] = buf[py * W + px];
    }
    for (int px = rx0; px < rx1; px++) {
      rightSave[row * 12 + (px - rx0)] = buf[py * W + px];
    }
  }

  String padded = text + "   *   ";
  int loopW = padded.length() * charW;
  int pxOffset = (elapsedMs < 900) ? 0 : (int)(((elapsedMs - 900) * 32) / 1000) % loopW;

  int startChar = pxOffset / charW;
  int subPx = pxOffset % charW;
  int visibleChars = (maxW / charW) + 2;

  for (int i = 0; i < visibleChars; i++) {
    int cx = x + i * charW - subPx;
    if (cx + charW <= x || cx >= x + maxW) continue;
    char ch = padded[(startChar + i) % padded.length()];
    canvas.setCursor(cx, y);
    canvas.print(ch);
  }

  // Restore saved border/margin pixels
  for (int row = 0; row < charH; row++) {
    int py = y + row;
    if (py < 0 || py >= H) continue;
    for (int px = lx0; px < lx1; px++) {
      buf[py * W + px] = leftSave[row * 12 + (px - lx0)];
    }
    for (int px = rx0; px < rx1; px++) {
      buf[py * W + px] = rightSave[row * 12 + (px - rx0)];
    }
  }
}

// Responsive centered text: auto-scales down or scrolls if wider than maxW
void drawResponsiveCentered(const String& text, int y, uint16_t color, uint8_t preferredSize, unsigned long elapsedMs, int marginX = 6) {
  int maxW = canvas.width() - marginX * 2;
  uint8_t sz = preferredSize;
  while (sz > 1 && (int)(text.length() * 6 * sz) > maxW) {
    sz--;
  }
  drawMarqueeText(text, marginX, y, maxW, color, sz, elapsedMs, true);
}

void drawSpotifyBadge(int x, int y, uint16_t color) {
  canvas.fillCircle(x + 4, y + 4, 4, color);
  canvas.drawFastHLine(x + 2, y + 3, 5, C_BG);
  canvas.drawFastHLine(x + 2, y + 5, 4, C_BG);
}

void drawStoryProgress(unsigned long elapsedMs) {
  int W = canvas.width();
  int gap = 2;
  int totalGap = (NUM_SLIDES - 1) * gap;
  int barW = (W - 8 - totalGap) / NUM_SLIDES;
  int startX = 4;

  for (uint8_t i = 0; i < NUM_SLIDES; i++) {
    int bx = startX + i * (barW + gap);
    canvas.fillRoundRect(bx, 4, barW, 3, 1, C_DIM);
    if (i < currentSlide) {
      canvas.fillRoundRect(bx, 4, barW, 3, 1, C_WHITE);
    } else if (i == currentSlide) {
      float frac = paused ? 1.0f : min(1.0f, (float)elapsedMs / (float)SLIDE_DURATION_MS);
      int fillW = max(2, (int)(barW * frac));
      canvas.fillRoundRect(bx, 4, fillW, 3, 1, C_SPOTIFY);
    }
  }
}

void drawHeader(const String& tag, uint16_t accentColor) {
  int W = canvas.width();
  drawSpotifyBadge(6, 11, accentColor);
  canvas.setTextSize(1);
  canvas.setTextColor(accentColor);
  canvas.setCursor(18, 12);
  canvas.print(tag);

  if (paused) {
    canvas.setTextColor(C_GOLD);
    canvas.setCursor(W - 18, 12);
    canvas.print("II");
  }
}

void drawEqualizer(int x, int y, int bars, int maxH, uint16_t color, unsigned long t) {
  for (int i = 0; i < bars; i++) {
    float phase = (t * 0.009f) + i * 1.15f;
    int h = 3 + (int)((sinf(phase) * 0.5f + 0.5f) * (maxH - 3));
    canvas.fillRoundRect(x + i * 5, y + (maxH - h), 3, h, 1, color);
  }
}

// ============================================================================
// 60 FPS OFFLINE WRAPPED SLIDE RENDERERS (RESPONSIVE)
// ============================================================================
void renderSlideIntro(unsigned long elapsedMs) {
  int W = canvas.width();
  int H = canvas.height();
  canvas.fillScreen(C_BG);
  drawStoryProgress(elapsedMs);

  float t = elapsedMs * 0.004f;
  int cx = W / 2;
  int cy = (H * 37) / 100;
  for (int r = 0; r < 4; r++) {
    int rad = 18 + r * 10 + (int)(sinf(t - r * 0.8f) * 3.0f);
    uint16_t col = (r % 2 == 0) ? C_SPOTIFY_DK : C_PURPLE;
    canvas.drawCircle(cx, cy, rad, col);
  }

  canvas.fillCircle(cx, cy, 18, C_SPOTIFY);
  canvas.drawFastHLine(cx - 8, cy - 4, 16, C_BG);
  canvas.drawFastHLine(cx - 8, cy - 3, 16, C_BG);
  canvas.drawFastHLine(cx - 6, cy + 1, 12, C_BG);
  canvas.drawFastHLine(cx - 4, cy + 5, 8, C_BG);

  int dy = slideOffsetY(elapsedMs);
  drawResponsiveCentered(String(wrapped.year), cy + 28 + dy, C_WHITE, 2, elapsedMs);
  drawResponsiveCentered("WRAPPED", cy + 48 + dy, C_SPOTIFY, 2, elapsedMs);

  int pillY = H - 28 + dy;
  canvas.fillRoundRect(12, pillY, W - 24, 17, 8, C_CARD);
  canvas.drawRoundRect(12, pillY, W - 24, 17, 8, C_SPOTIFY);
  drawResponsiveCentered(wrapped.userName + "'S MIX", pillY + 5, C_WHITE, 1, elapsedMs, 16);
}

void renderSlideMinutes(unsigned long elapsedMs) {
  int W = canvas.width();
  int H = canvas.height();
  canvas.fillScreen(C_PURPLE_DK);
  drawStoryProgress(elapsedMs);
  drawHeader("TIME LISTENED", C_CYAN);

  int dy = slideOffsetY(elapsedMs);
  float progress = easeOutCubic(min(1.0f, (float)elapsedMs / 1300.0f));
  uint32_t shownMins = (uint32_t)(wrapped.minutesListened * progress);
  String minStr = formatNumber(shownMins);

  int cardH = (H * 38) / 100;
  canvas.fillRoundRect(6, 26 + dy, W - 12, cardH, 8, C_BG);
  canvas.drawRoundRect(6, 26 + dy, W - 12, cardH, 8, C_PURPLE);

  uint8_t numSize = (minStr.length() <= 6) ? 3 : 2;
  int numY = 26 + (cardH / 2) - (numSize == 3 ? 16 : 12) + dy;
  drawResponsiveCentered(minStr, numY, C_SPOTIFY, numSize, elapsedMs, 10);
  drawResponsiveCentered("MINUTES", 26 + cardH - 15 + dy, C_WHITE, 1, elapsedMs, 10);

  int pillY = 26 + cardH + 8 + dy;
  canvas.fillRoundRect(12, pillY, W - 24, 18, 9, C_SPOTIFY);
  drawResponsiveCentered("TOP " + String(wrapped.topPercent) + "% LISTENER", pillY + 5, C_BG, 1, elapsedMs, 16);

  float days = wrapped.minutesListened / 1440.0f;
  char subBuf[32];
  snprintf(subBuf, sizeof(subBuf), "%.1fD | %lu SONGS", days, (unsigned long)wrapped.totalSongs);
  drawResponsiveCentered(String(subBuf), pillY + 24 + dy, C_MUTED, 1, elapsedMs, 6);

  drawEqualizer((W - 38) / 2, H - 20, 8, 13, C_CYAN, elapsedMs);
}

void renderSlideTopArtistHero(unsigned long elapsedMs) {
  int W = canvas.width();
  int H = canvas.height();
  canvas.fillScreen(C_BG);
  drawStoryProgress(elapsedMs);
  drawHeader("YOUR #1 ARTIST", C_SPOTIFY);

  int dy = slideOffsetY(elapsedMs);
  float pulse = sinf(elapsedMs * 0.005f);
  int cx = W / 2;
  int cy = (H * 38) / 100 + dy;

  canvas.drawCircle(cx, cy, 29 + (int)(pulse * 2.0f), C_SPOTIFY_DK);
  canvas.fillCircle(cx, cy, 23, C_CARD);
  canvas.drawCircle(cx, cy, 23, C_SPOTIFY);
  canvas.drawCircle(cx, cy, 15, C_BORDER);
  canvas.fillCircle(cx, cy, 6, C_SPOTIFY);

  float ang = elapsedMs * 0.004f;
  int vx = cx + (int)(cosf(ang) * 18.0f);
  int vy = cy + (int)(sinf(ang) * 18.0f);
  canvas.fillCircle(vx, vy, 2, C_CYAN);

  int boxY = H - 64 + dy;
  canvas.fillRoundRect(6, boxY, W - 12, 54, 8, C_CARD);
  canvas.drawRoundRect(6, boxY, W - 12, 54, 8, C_SPOTIFY);

  drawMarqueeText(wrapped.topArtists[0], 12, boxY + 8, W - 24, C_WHITE, 2, elapsedMs, true);
  drawResponsiveCentered(formatNumber(wrapped.artistPlays[0]) + " PLAYS", boxY + 29, C_SPOTIFY, 1, elapsedMs, 12);
  drawResponsiveCentered("#1 MOST PLAYED", boxY + 41, C_MUTED, 1, elapsedMs, 12);
}

void renderSlideTopArtists(unsigned long elapsedMs) {
  int W = canvas.width();
  int H = canvas.height();
  canvas.fillScreen(C_BG);
  drawStoryProgress(elapsedMs);
  drawHeader("TOP ARTISTS", C_SPOTIFY);

  float anim = easeOutCubic(min(1.0f, (float)elapsedMs / 700.0f));
  uint16_t maxPlays = max((uint16_t)1, wrapped.artistPlays[0]);

  // #1 Hero
  int heroY = 25;
  int heroH = 31;
  canvas.fillRoundRect(6, heroY, W - 12, heroH, 6, C_SPOTIFY);
  canvas.setTextSize(2);
  canvas.setTextColor(C_BG);
  canvas.setCursor(11, heroY + 8);
  canvas.print("#1");
  drawMarqueeText(wrapped.topArtists[0], 39, heroY + 5, W - 49, C_BG, 1, elapsedMs);
  canvas.setTextSize(1);
  canvas.setTextColor(C_SPOTIFY_DK);
  canvas.setCursor(39, heroY + 17);
  canvas.print(String(wrapped.artistPlays[0]) + " PLAYS");

  // #2 - #5 dynamically spaced to fit H
  int listTop = heroY + heroH + 5;
  int availH = H - listTop - 4;
  int step = availH / 4;
  int rowH = step - 3;

  for (int i = 1; i < 5; i++) {
    int ry = listTop + (i - 1) * step;
    uint16_t rowBg = (i % 2 == 1) ? C_CARD : C_CARD_ALT;
    canvas.fillRoundRect(6, ry, W - 12, rowH, 4, rowBg);

    canvas.setTextSize(1);
    canvas.setTextColor(C_SPOTIFY);
    canvas.setCursor(10, ry + 3);
    canvas.print("#" + String(i + 1));

    drawMarqueeText(wrapped.topArtists[i], 27, ry + 3, W - 37, C_WHITE, 1, elapsedMs);

    int targetW = max(6, (int)(((float)wrapped.artistPlays[i] / maxPlays) * (W - 40)));
    int barW = max(2, (int)(targetW * anim));
    canvas.fillRoundRect(27, ry + rowH - 5, barW, 3, 1, C_CYAN);
  }
}

void renderSlideTopTracks(unsigned long elapsedMs) {
  int W = canvas.width();
  int H = canvas.height();
  canvas.fillScreen(C_BG);
  drawStoryProgress(elapsedMs);
  drawHeader("TOP SONGS", C_PINK);

  // #1 Song Hero
  int heroY = 25;
  int heroH = 34;
  canvas.fillRoundRect(6, heroY, W - 12, heroH, 6, C_PINK);
  canvas.setTextSize(2);
  canvas.setTextColor(C_WHITE);
  canvas.setCursor(11, heroY + 9);
  canvas.print("#1");
  drawMarqueeText(wrapped.topTracks[0].title, 39, heroY + 6, W - 49, C_WHITE, 1, elapsedMs);
  drawMarqueeText(wrapped.topTracks[0].artist, 39, heroY + 19, W - 49, C_PINK_DK, 1, elapsedMs);

  // #2 - #5 dynamically spaced
  int listTop = heroY + heroH + 5;
  int availH = H - listTop - 4;
  int step = availH / 4;
  int rowH = step - 3;

  for (int i = 1; i < 5; i++) {
    int ry = listTop + (i - 1) * step;
    uint16_t rowBg = (i % 2 == 1) ? C_CARD : C_CARD_ALT;
    canvas.fillRoundRect(6, ry, W - 12, rowH, 4, rowBg);

    canvas.setTextSize(1);
    canvas.setTextColor(C_PINK);
    canvas.setCursor(10, ry + 3);
    canvas.print("#" + String(i + 1));

    drawMarqueeText(wrapped.topTracks[i].title, 27, ry + 2, W - 37, C_WHITE, 1, elapsedMs);
    drawMarqueeText(wrapped.topTracks[i].artist, 27, ry + rowH - 10, W - 37, C_MUTED, 1, elapsedMs);
  }
}

void renderSlideGenresAndAura(unsigned long elapsedMs) {
  int W = canvas.width();
  int H = canvas.height();
  canvas.fillScreen(C_BG);
  drawStoryProgress(elapsedMs);
  drawHeader("GENRES & AURA", C_GOLD);

  uint16_t palette[5] = {C_SPOTIFY, C_PINK, C_CYAN, C_GOLD, C_PURPLE};
  float anim = easeOutCubic(min(1.0f, (float)elapsedMs / 750.0f));

  int auraH = 28;
  int auraY = H - auraH - 4;
  int listTop = 25;
  int step = (auraY - listTop - 4) / 5;

  for (int i = 0; i < 5; i++) {
    int gy = listTop + i * step;
    String pctStr = String(wrapped.topGenres[i].pct) + "%";
    int pctW = pctStr.length() * 6 + 4;

    drawMarqueeText(wrapped.topGenres[i].name, 8, gy, W - 16 - pctW, C_WHITE, 1, elapsedMs);

    canvas.setTextSize(1);
    canvas.setTextColor(palette[i]);
    canvas.setCursor(W - 8 - pctStr.length() * 6, gy);
    canvas.print(pctStr);

    canvas.fillRoundRect(8, gy + 10, W - 16, 6, 3, C_CARD);
    int targetW = max(6, (int)((W - 16) * (wrapped.topGenres[i].pct / 45.0f)));
    int fillW = min(W - 16, max(2, (int)(targetW * anim)));
    canvas.fillRoundRect(8, gy + 10, fillW, 6, 3, palette[i]);
  }

  canvas.fillRoundRect(6, auraY, W - 12, auraH, 6, C_PURPLE_DK);
  canvas.drawRoundRect(6, auraY, W - 12, auraH, 6, C_PURPLE);
  drawResponsiveCentered(wrapped.personality, auraY + 4, C_WHITE, 1, elapsedMs, 10);
  drawResponsiveCentered(wrapped.auraMood1 + " * " + wrapped.peakHour, auraY + 15, C_CYAN, 1, elapsedMs, 10);
}

void renderSlideSummaryCard(unsigned long elapsedMs) {
  int W = canvas.width();
  int H = canvas.height();
  canvas.fillScreen(C_SPOTIFY_DK);
  drawStoryProgress(elapsedMs);

  int dy = slideOffsetY(elapsedMs);
  int cardY = 13 + dy;
  int cardH = H - 19;
  canvas.fillRoundRect(6, cardY, W - 12, cardH, 10, C_BG);
  canvas.drawRoundRect(6, cardY, W - 12, cardH, 10, C_SPOTIFY);

  drawSpotifyBadge(12, cardY + 6, C_SPOTIFY);
  canvas.setTextSize(1);
  canvas.setTextColor(C_SPOTIFY);
  canvas.setCursor(24, cardY + 7);
  canvas.print(String(wrapped.year) + " WRAPPED");

  canvas.setTextColor(C_MUTED);
  canvas.setCursor(12, cardY + 21);
  canvas.print("MINUTES LISTENED");
  drawMarqueeText(formatNumber(wrapped.minutesListened), 12, cardY + 31, W - 24, C_WHITE, 2, elapsedMs);

  canvas.drawFastHLine(12, cardY + 51, W - 24, C_BORDER);

  canvas.setTextSize(1);
  canvas.setTextColor(C_SPOTIFY);
  canvas.setCursor(12, cardY + 57);
  canvas.print("TOP ARTIST");
  drawMarqueeText(wrapped.topArtists[0], 12, cardY + 67, W - 24, C_WHITE, 1, elapsedMs);

  canvas.setTextColor(C_PINK);
  canvas.setCursor(12, cardY + 81);
  canvas.print("TOP SONG");
  drawMarqueeText(wrapped.topTracks[0].title, 12, cardY + 91, W - 24, C_WHITE, 1, elapsedMs);

  canvas.setTextColor(C_CYAN);
  canvas.setCursor(12, cardY + 105);
  canvas.print("TOP GENRE");
  drawMarqueeText(wrapped.topGenres[0].name, 12, cardY + 115, W - 56, C_WHITE, 1, elapsedMs);

  drawEqualizer(W - 44, cardY + cardH - 18, 6, 12, C_SPOTIFY, elapsedMs);
}

void renderCurrentSlide() {
  unsigned long elapsedMs = millis() - slideStartMs;
  switch (currentSlide) {
    case 0: renderSlideIntro(elapsedMs); break;
    case 1: renderSlideMinutes(elapsedMs); break;
    case 2: renderSlideTopArtistHero(elapsedMs); break;
    case 3: renderSlideTopArtists(elapsedMs); break;
    case 4: renderSlideTopTracks(elapsedMs); break;
    case 5: renderSlideGenresAndAura(elapsedMs); break;
    case 6: renderSlideSummaryCard(elapsedMs); break;
  }
  tft.drawRGBBitmap(0, 0, canvas.getBuffer(), SCREEN_W, SCREEN_H);
}

// ============================================================================
// OPTIONAL SERIAL JSON UPDATE (SAVES OFFLINE TO FLASH)
// ============================================================================
void processSerialLine(const String& line) {
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, line);
  if (err) return;

  const char* type = doc["type"] | "";
  if (strcmp(type, "wrapped") == 0) {
    if (doc["user"].is<const char*>()) wrapped.userName = doc["user"].as<String>();
    if (doc["year"].is<int>()) wrapped.year = doc["year"];
    if (doc["minutes"].is<unsigned long>()) wrapped.minutesListened = doc["minutes"];
    if (doc["top_pct"].is<int>()) wrapped.topPercent = doc["top_pct"];
    if (doc["songs"].is<unsigned long>()) wrapped.totalSongs = doc["songs"];
    if (doc["personality"].is<const char*>()) wrapped.personality = doc["personality"].as<String>();
    if (doc["mood1"].is<const char*>()) wrapped.auraMood1 = doc["mood1"].as<String>();
    if (doc["mood2"].is<const char*>()) wrapped.auraMood2 = doc["mood2"].as<String>();
    if (doc["peak"].is<const char*>()) wrapped.peakHour = doc["peak"].as<String>();

    JsonArray artists = doc["artists"];
    for (int i = 0; i < 5 && i < (int)artists.size(); i++) {
      wrapped.topArtists[i] = artists[i]["name"] | wrapped.topArtists[i];
      wrapped.artistPlays[i] = artists[i]["plays"] | wrapped.artistPlays[i];
    }

    JsonArray tracks = doc["tracks"];
    for (int i = 0; i < 5 && i < (int)tracks.size(); i++) {
      wrapped.topTracks[i].title = tracks[i]["title"] | wrapped.topTracks[i].title;
      wrapped.topTracks[i].artist = tracks[i]["artist"] | wrapped.topTracks[i].artist;
    }

    JsonArray genres = doc["genres"];
    for (int i = 0; i < 5 && i < (int)genres.size(); i++) {
      wrapped.topGenres[i].name = genres[i]["name"] | wrapped.topGenres[i].name;
      wrapped.topGenres[i].pct = genres[i]["pct"] | wrapped.topGenres[i].pct;
    }

    saveWrappedToNVS();
    Serial.println("{\"status\":\"wrapped_saved\"}");
  } else if (strcmp(type, "cmd") == 0) {
    const char* action = doc["action"] | "";
    if (strcmp(action, "next") == 0) {
      currentSlide = (currentSlide + 1) % NUM_SLIDES;
      slideStartMs = millis();
    } else if (strcmp(action, "slide") == 0) {
      uint8_t idx = doc["index"] | 0;
      currentSlide = idx % NUM_SLIDES;
      slideStartMs = millis();
    } else if (strcmp(action, "pause") == 0) {
      paused = !paused;
    }
  }
}

void handleSerial() {
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n') {
      serialBuf.trim();
      if (serialBuf.length() > 0) {
        processSerialLine(serialBuf);
      }
      serialBuf = "";
    } else if (c != '\r') {
      if (serialBuf.length() < 2048) {
        serialBuf += c;
      }
    }
  }
}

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
      currentSlide = (currentSlide + 1) % NUM_SLIDES;
      slideStartMs = now;
    }
  }
  lastBtnState = state;
}

// ============================================================================
// SETUP & LOOP
// ============================================================================
void setup() {
  Serial.begin(115200);
  pinMode(BTN_BOOT, INPUT_PULLUP);

  ledcAttach(TFT_BL, 5000, 8);
  ledcWrite(TFT_BL, 225);

  tft.initR(INITR_BLACKTAB);
  tft.setSPISpeed(40000000);  // 40 MHz SPI for smooth 60 FPS frame transfers
  tft.setRotation(0);         // Portrait 128x160
  tft.fillScreen(C_BG);

  loadWrappedFromNVS();
  slideStartMs = millis();
  lastFrameMs = millis();
  Serial.println("{\"status\":\"spotify_wrapped_60fps_offline_ready\"}");
}

void loop() {
  handleSerial();
  handleButton();

  unsigned long now = millis();
  if (!paused && (now - slideStartMs >= SLIDE_DURATION_MS)) {
    currentSlide = (currentSlide + 1) % NUM_SLIDES;
    slideStartMs = now;
  }

  // 60 FPS double-buffered refresh (16 ms frame pacing)
  if (now - lastFrameMs >= TARGET_FRAME_MS) {
    lastFrameMs = now;
    renderCurrentSlide();
  }
}
