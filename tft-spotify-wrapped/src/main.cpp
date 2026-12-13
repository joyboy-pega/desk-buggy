// ============================================================================
// Spotify Wrapped 1.8" ST7735 TFT Display (128x160 Portrait, Double-Buffered)
// Responsive Stories UI + Mac Live Spotify Sync + NVS Flash Persistence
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
#define BTN_BOOT 0   // Built-in BOOT button: short press = next slide, hold = pause/resume

#define SCREEN_W 128
#define SCREEN_H 160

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
#define C_CYAN        0x07DF  // #00F0FF Electric Cyan
#define C_GOLD        0xFEA0  // #FFD700 Gold
#define C_ORANGE      0xFC60  // #FF8C00 Warm Orange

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

struct NowPlayingData {
  bool active = false;
  bool playing = false;
  String track = "Waiting for Mac...";
  String artist = "Run mac_spotify_sync.py";
  String album = "";
  uint32_t posSec = 0;
  uint32_t durSec = 180;
  unsigned long lastUpdateMs = 0;
};

WrappedData wrapped;
NowPlayingData nowPlaying;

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
// RESPONSIVE TEXT & UI HELPERS
// ============================================================================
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

String formatTime(uint32_t sec) {
  uint32_t m = sec / 60;
  uint32_t s = sec % 60;
  char buf[12];
  snprintf(buf, sizeof(buf), "%lu:%02lu", (unsigned long)m, (unsigned long)s);
  return String(buf);
}

// Draws text within maxW pixels; smoothly scrolls horizontally if longer
void drawMarqueeText(const String& text, int x, int y, int maxW, uint16_t color, uint16_t bg, uint8_t size, unsigned long elapsedMs) {
  int charW = 6 * size;
  int maxChars = maxW / charW;
  if (maxChars <= 0) return;

  canvas.setTextSize(size);
  canvas.setTextColor(color, bg);
  canvas.setTextWrap(false);

  if ((int)text.length() <= maxChars) {
    canvas.setCursor(x, y);
    canvas.print(text);
    return;
  }

  // Smooth character-stepped marquee with pause at start
  String padded = text + "   *   ";
  int totalLen = padded.length();
  unsigned long step = (elapsedMs < 1200) ? 0 : ((elapsedMs - 1200) / 240);
  int offset = step % totalLen;

  String view = "";
  for (int i = 0; i < maxChars; i++) {
    view += padded[(offset + i) % totalLen];
  }
  canvas.setCursor(x, y);
  canvas.print(view);
}

void drawCenteredText(const String& text, int y, uint16_t color, uint8_t size) {
  canvas.setTextSize(size);
  canvas.setTextColor(color);
  canvas.setTextWrap(false);
  int w = text.length() * 6 * size;
  int x = (SCREEN_W - w) / 2;
  if (x < 2) x = 2;
  canvas.setCursor(x, y);
  canvas.print(text);
}

void drawSpotifyBadge(int x, int y, uint16_t color) {
  canvas.fillCircle(x + 4, y + 4, 4, color);
  canvas.drawFastHLine(x + 2, y + 3, 5, C_BG);
  canvas.drawFastHLine(x + 2, y + 5, 4, C_BG);
}

void drawStoryProgress(unsigned long elapsedMs) {
  int gap = 2;
  int totalGap = (NUM_SLIDES - 1) * gap;
  int barW = (SCREEN_W - 8 - totalGap) / NUM_SLIDES;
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
  drawSpotifyBadge(6, 12, accentColor);
  canvas.setTextSize(1);
  canvas.setTextColor(accentColor);
  canvas.setCursor(18, 13);
  canvas.print(tag);

  if (paused) {
    canvas.setTextColor(C_GOLD);
    canvas.setCursor(SCREEN_W - 22, 13);
    canvas.print("II");
  } else if (nowPlaying.active && nowPlaying.playing) {
    // Live indicator dot
    canvas.fillCircle(SCREEN_W - 8, 16, 2, C_SPOTIFY);
  }
}

void drawEqualizer(int x, int y, int bars, int maxH, uint16_t color, unsigned long t) {
  for (int i = 0; i < bars; i++) {
    float phase = (t * 0.008f) + i * 1.3f;
    int h = 3 + (int)((sinf(phase) * 0.5f + 0.5f) * (maxH - 3));
    canvas.fillRoundRect(x + i * 5, y + (maxH - h), 3, h, 1, color);
  }
}

// ============================================================================
// WRAPPED SLIDE RENDERERS (128x160 RESPONSIVE)
// ============================================================================
void renderSlideIntro(unsigned long elapsedMs) {
  canvas.fillScreen(C_BG);
  drawStoryProgress(elapsedMs);

  // Kinetic concentric rings
  int cx = SCREEN_W / 2;
  int cy = 62;
  int pulse = (int)(sinf(elapsedMs * 0.005f) * 4.0f);
  canvas.drawCircle(cx, cy, 34 + pulse, C_SPOTIFY_DK);
  canvas.drawCircle(cx, cy, 26 - pulse / 2, C_PURPLE);
  canvas.fillCircle(cx, cy, 18, C_SPOTIFY);

  // Spotify arcs inside circle
  canvas.drawFastHLine(cx - 8, cy - 4, 16, C_BG);
  canvas.drawFastHLine(cx - 8, cy - 3, 16, C_BG);
  canvas.drawFastHLine(cx - 6, cy + 1, 12, C_BG);
  canvas.drawFastHLine(cx - 4, cy + 5, 8, C_BG);

  drawCenteredText(String(wrapped.year), 92, C_WHITE, 2);
  drawCenteredText("WRAPPED", 112, C_SPOTIFY, 2);

  canvas.fillRoundRect(16, 134, SCREEN_W - 32, 16, 8, C_CARD);
  canvas.drawRoundRect(16, 134, SCREEN_W - 32, 16, 8, C_SPOTIFY);
  drawCenteredText(wrapped.userName + "'S MIX", 138, C_WHITE, 1);
}

void renderSlideMinutes(unsigned long elapsedMs) {
  canvas.fillScreen(C_PURPLE_DK);
  drawStoryProgress(elapsedMs);
  drawHeader("TIME LISTENED", C_CYAN);

  // Animated count-up over first 1.2s
  float progress = min(1.0f, (float)elapsedMs / 1200.0f);
  uint32_t shownMins = (uint32_t)(wrapped.minutesListened * progress);
  String minStr = formatNumber(shownMins);

  canvas.fillRoundRect(6, 28, SCREEN_W - 12, 66, 8, C_BG);
  canvas.drawRoundRect(6, 28, SCREEN_W - 12, 66, 8, C_PURPLE);

  uint8_t numSize = (minStr.length() <= 6) ? 3 : 2;
  drawCenteredText(minStr, numSize == 3 ? 42 : 46, C_SPOTIFY, numSize);
  drawCenteredText("MINUTES", 74, C_WHITE, 1);

  // Top % pill
  canvas.fillRoundRect(14, 102, SCREEN_W - 28, 18, 9, C_SPOTIFY);
  drawCenteredText("TOP " + String(wrapped.topPercent) + "% LISTENER", 107, C_BG, 1);

  // Days & songs stat row
  float days = wrapped.minutesListened / 1440.0f;
  char subBuf[32];
  snprintf(subBuf, sizeof(subBuf), "%.1f DAYS  |  %lu SONGS", days, (unsigned long)wrapped.totalSongs);
  drawCenteredText(String(subBuf), 128, C_MUTED, 1);

  drawEqualizer(44, 140, 8, 14, C_CYAN, elapsedMs);
}

void renderSlideTopArtists(unsigned long elapsedMs) {
  canvas.fillScreen(C_BG);
  drawStoryProgress(elapsedMs);
  drawHeader("TOP ARTISTS", C_SPOTIFY);

  // #1 Artist Hero Card
  canvas.fillRoundRect(6, 26, SCREEN_W - 12, 34, 6, C_SPOTIFY);
  canvas.setTextSize(2);
  canvas.setTextColor(C_BG);
  canvas.setCursor(11, 35);
  canvas.print("#1");
  drawMarqueeText(wrapped.topArtists[0], 40, 32, SCREEN_W - 50, C_BG, C_SPOTIFY, 1, elapsedMs);
  canvas.setTextSize(1);
  canvas.setTextColor(C_SPOTIFY_DK);
  canvas.setCursor(40, 44);
  canvas.print(String(wrapped.artistPlays[0]) + " PLAYS");

  // #2 - #5 Artists
  uint16_t maxPlays = max((uint16_t)1, wrapped.artistPlays[0]);
  for (int i = 1; i < 5; i++) {
    int ry = 65 + (i - 1) * 22;
    uint16_t rowBg = (i % 2 == 1) ? C_CARD : C_CARD_ALT;
    canvas.fillRoundRect(6, ry, SCREEN_W - 12, 19, 4, rowBg);

    canvas.setTextSize(1);
    canvas.setTextColor(C_SPOTIFY);
    canvas.setCursor(10, ry + 3);
    canvas.print("#" + String(i + 1));

    drawMarqueeText(wrapped.topArtists[i], 28, ry + 3, SCREEN_W - 38, C_WHITE, rowBg, 1, elapsedMs);

    // Mini proportional bar
    int barW = max(6, (int)(((float)wrapped.artistPlays[i] / maxPlays) * (SCREEN_W - 42)));
    canvas.fillRoundRect(28, ry + 13, barW, 3, 1, C_CYAN);
  }
}

void renderSlideTopTracks(unsigned long elapsedMs) {
  canvas.fillScreen(C_BG);
  drawStoryProgress(elapsedMs);
  drawHeader("TOP SONGS", C_PINK);

  // #1 Song Hero Card
  canvas.fillRoundRect(6, 26, SCREEN_W - 12, 36, 6, C_PINK);
  canvas.setTextSize(2);
  canvas.setTextColor(C_WHITE);
  canvas.setCursor(11, 36);
  canvas.print("#1");
  drawMarqueeText(wrapped.topTracks[0].title, 40, 31, SCREEN_W - 50, C_WHITE, C_PINK, 1, elapsedMs);
  drawMarqueeText(wrapped.topTracks[0].artist, 40, 44, SCREEN_W - 50, C_BG, C_PINK, 1, elapsedMs);

  // #2 - #5 Songs
  for (int i = 1; i < 5; i++) {
    int ry = 66 + (i - 1) * 22;
    uint16_t rowBg = (i % 2 == 1) ? C_CARD : C_CARD_ALT;
    canvas.fillRoundRect(6, ry, SCREEN_W - 12, 19, 4, rowBg);

    canvas.setTextSize(1);
    canvas.setTextColor(C_PINK);
    canvas.setCursor(10, ry + 2);
    canvas.print("#" + String(i + 1));

    drawMarqueeText(wrapped.topTracks[i].title, 28, ry + 2, SCREEN_W - 38, C_WHITE, rowBg, 1, elapsedMs);
    drawMarqueeText(wrapped.topTracks[i].artist, 28, ry + 10, SCREEN_W - 38, C_MUTED, rowBg, 1, elapsedMs);
  }
}

void renderSlideTopGenres(unsigned long elapsedMs) {
  canvas.fillScreen(C_BG);
  drawStoryProgress(elapsedMs);
  drawHeader("TOP GENRES", C_GOLD);

  uint16_t palette[5] = {C_SPOTIFY, C_PINK, C_CYAN, C_GOLD, C_PURPLE};
  float anim = min(1.0f, (float)elapsedMs / 800.0f);

  for (int i = 0; i < 5; i++) {
    int gy = 28 + i * 25;
    canvas.setTextSize(1);
    canvas.setTextColor(C_WHITE);
    canvas.setCursor(8, gy);
    canvas.print(wrapped.topGenres[i].name);

    String pctStr = String(wrapped.topGenres[i].pct) + "%";
    canvas.setTextColor(palette[i]);
    canvas.setCursor(SCREEN_W - 8 - pctStr.length() * 6, gy);
    canvas.print(pctStr);

    // Track bar
    canvas.fillRoundRect(8, gy + 10, SCREEN_W - 16, 8, 4, C_CARD);
    int fillW = max(6, (int)(((SCREEN_W - 16) * (wrapped.topGenres[i].pct / 45.0f)) * anim));
    fillW = min(SCREEN_W - 16, fillW);
    canvas.fillRoundRect(8, gy + 10, fillW, 8, 4, palette[i]);
  }
}

void renderSlideAura(unsigned long elapsedMs) {
  canvas.fillScreen(C_BG);
  drawStoryProgress(elapsedMs);
  drawHeader("AUDIO AURA", C_PURPLE);

  // Overlapping animated aura circles
  int dx = (int)(sinf(elapsedMs * 0.003f) * 6.0f);
  int dy = (int)(cosf(elapsedMs * 0.003f) * 4.0f);
  canvas.fillCircle(48 + dx, 62 + dy, 26, C_PURPLE);
  canvas.fillCircle(80 - dx, 62 - dy, 26, C_CYAN);
  canvas.fillCircle(64, 68, 18, C_SPOTIFY);
  canvas.drawCircle(64, 64, 34, C_BORDER);

  // Personality card
  canvas.fillRoundRect(8, 102, SCREEN_W - 16, 50, 8, C_CARD);
  canvas.drawRoundRect(8, 102, SCREEN_W - 16, 50, 8, C_PURPLE);

  drawCenteredText("YOUR PERSONALITY", 108, C_MUTED, 1);
  drawCenteredText(wrapped.personality, 120, C_WHITE, 1);
  drawCenteredText(wrapped.auraMood1 + " + " + wrapped.auraMood2, 132, C_CYAN, 1);
  drawCenteredText("PEAK HOUR: " + wrapped.peakHour, 142, C_SPOTIFY, 1);
}

void renderSlideNowPlaying(unsigned long elapsedMs) {
  canvas.fillScreen(C_BG);
  drawStoryProgress(elapsedMs);
  drawHeader("NOW PLAYING", C_SPOTIFY);

  // Album art placeholder card with animated vinyl/wave
  canvas.fillRoundRect(24, 26, 80, 62, 8, C_CARD);
  canvas.drawRoundRect(24, 26, 80, 62, 8, nowPlaying.playing ? C_SPOTIFY : C_BORDER);

  if (nowPlaying.playing) {
    drawEqualizer(44, 38, 8, 36, C_SPOTIFY, elapsedMs);
  } else {
    canvas.drawCircle(64, 57, 18, C_MUTED);
    canvas.fillCircle(64, 57, 5, C_SPOTIFY);
  }

  // Track & Artist (responsive marquee)
  drawMarqueeText(nowPlaying.track, 8, 96, SCREEN_W - 16, C_WHITE, C_BG, 1, elapsedMs);
  drawMarqueeText(nowPlaying.artist, 8, 108, SCREEN_W - 16, C_SPOTIFY, C_BG, 1, elapsedMs);

  // Live interpolated playback position
  uint32_t curPos = nowPlaying.posSec;
  if (nowPlaying.playing && nowPlaying.lastUpdateMs > 0) {
    curPos += (millis() - nowPlaying.lastUpdateMs) / 1000;
  }
  uint32_t dur = max((uint32_t)1, nowPlaying.durSec);
  if (curPos > dur) curPos = dur;

  // Progress bar
  int barW = SCREEN_W - 16;
  canvas.fillRoundRect(8, 126, barW, 5, 2, C_CARD_ALT);
  int fillW = max(3, (int)((float)curPos / (float)dur * barW));
  canvas.fillRoundRect(8, 126, fillW, 5, 2, C_SPOTIFY);

  // Timestamps
  canvas.setTextSize(1);
  canvas.setTextColor(C_MUTED);
  canvas.setCursor(8, 136);
  canvas.print(formatTime(curPos));
  String durStr = formatTime(dur);
  canvas.setCursor(SCREEN_W - 8 - durStr.length() * 6, 136);
  canvas.print(durStr);

  drawCenteredText(nowPlaying.active ? "MAC SPOTIFY LIVE" : "WAITING FOR MAC", 148, C_DIM, 1);
}

void renderCurrentSlide() {
  unsigned long elapsedMs = millis() - slideStartMs;
  switch (currentSlide) {
    case 0: renderSlideIntro(elapsedMs); break;
    case 1: renderSlideMinutes(elapsedMs); break;
    case 2: renderSlideTopArtists(elapsedMs); break;
    case 3: renderSlideTopTracks(elapsedMs); break;
    case 4: renderSlideTopGenres(elapsedMs); break;
    case 5: renderSlideAura(elapsedMs); break;
    case 6: renderSlideNowPlaying(elapsedMs); break;
  }
  tft.drawRGBBitmap(0, 0, canvas.getBuffer(), SCREEN_W, SCREEN_H);
}

// ============================================================================
// SERIAL JSON SYNC HANDLER
// ============================================================================
void processSerialLine(const String& line) {
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, line);
  if (err) return;

  const char* type = doc["type"] | "";

  if (strcmp(type, "now_playing") == 0) {
    nowPlaying.active = true;
    nowPlaying.playing = doc["playing"] | false;
    nowPlaying.track = doc["track"] | "Unknown Track";
    nowPlaying.artist = doc["artist"] | "Unknown Artist";
    nowPlaying.album = doc["album"] | "";
    nowPlaying.posSec = doc["pos"] | 0;
    nowPlaying.durSec = doc["dur"] | 180;
    nowPlaying.lastUpdateMs = millis();
  } else if (strcmp(type, "wrapped") == 0) {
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
  ledcWrite(TFT_BL, 220);

  tft.initR(INITR_BLACKTAB);
  tft.setRotation(0); // Portrait 128x160 (Spotify Wrapped Stories)
  tft.fillScreen(C_BG);

  loadWrappedFromNVS();
  slideStartMs = millis();
  lastFrameMs = millis();
  Serial.println("{\"status\":\"spotify_wrapped_ready\"}");
}

void loop() {
  handleSerial();
  handleButton();

  unsigned long now = millis();
  if (!paused && (now - slideStartMs >= SLIDE_DURATION_MS)) {
    currentSlide = (currentSlide + 1) % NUM_SLIDES;
    slideStartMs = now;
  }

  // ~20 FPS smooth double-buffered refresh
  if (now - lastFrameMs >= 50) {
    lastFrameMs = now;
    renderCurrentSlide();
  }
}
