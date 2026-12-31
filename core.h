#pragma once
// ============================ GLOBALS =======================================
static LGFX tft;
Preferences prefs;
SemaphoreHandle_t dataMutex;
#define LOCK()   xSemaphoreTake(dataMutex, portMAX_DELAY)
#define UNLOCK() xSemaphoreGive(dataMutex)

enum Page { P_CLOCK, P_WEATHER, P_NEWS0, P_NEWS1, P_NEWS2, P_SETTINGS, NUM_PAGES };
enum Overlay { OV_NONE, OV_TZ, OV_TIME, OV_HOME, OV_ABOUT, OV_QR };
int page = P_CLOCK;
Overlay overlay = OV_NONE;
uint32_t lastActivity = 0;   // last time the screen was touched
uint32_t pageShownAt  = 0;   // when the current page was shown
bool     userTouched  = false;

int  zoneIdx = 0;
bool ntpOn = true, use24h = true, useF = false;
int  brightIdx = 0;
const uint8_t BRIGHT[4] = {255, 170, 90, 30};

volatile bool uiDirty = true;
volatile bool reqWeather = true;
volatile bool reqNews[3] = {true, true, true};

#include "theme.h"

// font / datum shortcuts
// Size optimisation: only ONE UTF-8 font (lgfxJapanGothic_16) is linked in,
// because each lgfxJapanGothic size embeds a huge glyph set. Bigger text uses
// the tiny ASCII-only GFX fonts (digits/dates only), never accented text.
#include "topaz.h"
#include "zxfont.h"
#include "c64font.h"
#include "termfont.h"
#define IS_TERM (themeIdx == TH_GREEN || themeIdx == TH_AMBER)
#define F16 (IS_TERM ? &TERM16 : themeIdx == TH_ZX ? &ZX8 : themeIdx == TH_C64 ? &C64_8 : &TOPAZ16)
#define F12 F16
#define F20 F16
#define F24 (IS_TERM ? &TERM32 : themeIdx == TH_ZX ? &ZX16 : themeIdx == TH_C64 ? &C64_16 : &TOPAZ32)
#define TL lgfx::textdatum::top_left
#define TC lgfx::textdatum::top_center
#define TR lgfx::textdatum::top_right
#define MC lgfx::textdatum::middle_center

const char* DAYS[]   = {"Sunday","Monday","Tuesday","Wednesday","Thursday","Friday","Saturday"};
const char* DAYS3[]  = {"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
const char* MONTHS[] = {"January","February","March","April","May","June","July",
                        "August","September","October","November","December"};

// ---- weather data
struct Weather {
  bool valid = false;
  float temp = 0, feels = 0, wind = 0;
  int hum = 0, code = 0;
  float tmax[4] = {0}, tmin[4] = {0};
  int dcode[4] = {0}, pop[4] = {0};
  char dow[4][4] = {{0}};
} wx;

// ---- news data
struct News {
  String items[MAX_ITEMS];
  String links[MAX_ITEMS];
  int count = 0;
  bool failed = false;
};
News news[3];
int newsFirst[3] = {0, 0, 0};
int newsShown[3] = {1, 1, 1};

// headline rows on screen (for touch) and the QR code being shown
int rowBottom[MAX_ITEMS];
String qrUrl;
uint32_t qrShownAt = 0;
#define QR_TIME_MS 15000

// ---- overlay state
int tzScroll = 0;
int ts[5];  // hour, minute, day, month, year (time-set screen)

void redraw();

// ============================ UTILITIES =====================================
String cpToUtf8(uint32_t cp) {
  switch (cp) {
    case 0x2018: case 0x2019: return "'";
    case 0x201C: case 0x201D: return "\"";
    case 0x2013: case 0x2014: return "-";
    case 0x2026: return "...";
    case 0xA0: return " ";
  }
  String r;
  if (cp < 0x80) r += (char)cp;
  else if (cp < 0x800) { r += (char)(0xC0 | (cp >> 6)); r += (char)(0x80 | (cp & 0x3F)); }
  else if (cp < 0x10000) {
    r += (char)(0xE0 | (cp >> 12)); r += (char)(0x80 | ((cp >> 6) & 0x3F)); r += (char)(0x80 | (cp & 0x3F));
  } else {
    r += (char)(0xF0 | (cp >> 18)); r += (char)(0x80 | ((cp >> 12) & 0x3F));
    r += (char)(0x80 | ((cp >> 6) & 0x3F)); r += (char)(0x80 | (cp & 0x3F));
  }
  return r;
}

String cleanText(String s) {
  int i;
  while ((i = s.indexOf("&#")) >= 0) {
    int e = s.indexOf(';', i);
    if (e < 0 || e - i > 9) break;
    long cp = (s[i + 2] == 'x' || s[i + 2] == 'X') ? strtol(s.c_str() + i + 3, nullptr, 16)
                                                    : strtol(s.c_str() + i + 2, nullptr, 10);
    s = s.substring(0, i) + cpToUtf8((uint32_t)cp) + s.substring(e + 1);
  }
  s.replace("&quot;", "\""); s.replace("&apos;", "'");
  s.replace("&lt;", "<");    s.replace("&gt;", ">");
  s.replace("&nbsp;", " ");  s.replace("&amp;", "&");
  // typographic punctuation the font may not have
  s.replace("\xE2\x80\x98", "'"); s.replace("\xE2\x80\x99", "'");
  s.replace("\xE2\x80\x9C", "\""); s.replace("\xE2\x80\x9D", "\"");
  s.replace("\xE2\x80\x93", "-"); s.replace("\xE2\x80\x94", "-");
  s.replace("\xE2\x80\xA6", "...");
  s.replace("\xE2\x82\xAC", "EUR");
  s.trim();
  return s;
}

static bool tagIs(const String& t, const char* name) {
  size_t n = strlen(name);
  if (!t.startsWith(name)) return false;
  return t.length() == n || isspace((unsigned char)t[n]);
}

String fmtTemp(float c) {
  if (useF) c = c * 9.0f / 5.0f + 32.0f;
  char b[16];
  snprintf(b, sizeof(b), "%.0f\xC2\xB0%c", c, useF ? 'F' : 'C');
  return String(b);
}

int daysIn(int y, int m) {
  static const int d[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) return 29;
  return d[m - 1];
}

void applyTimeConfig() {
  const char* tz = ZONES[zoneIdx].tz;
  if (ntpOn) {
    configTzTime(tz, "pool.ntp.org", "time.google.com", "time.cloudflare.com");
  } else {
    esp_sntp_stop();
    setenv("TZ", tz, 1);
    tzset();
  }
}

void savePrefs() {
  prefs.putInt("zone", zoneIdx);
  prefs.putBool("ntp", ntpOn);
  prefs.putBool("h24", use24h);
  prefs.putBool("useF", useF);
  prefs.putInt("bri", brightIdx);
  prefs.putInt("theme", themeIdx);
}

// ============================ DRAWING HELPERS ===============================
void drawBtn(int x, int y, int w, int h, const String& label, uint16_t fill) {
  tft.fillRoundRect(x, y, w, h, 8, fill);
  tft.setFont(F16);
  tft.setTextDatum(MC);
  tft.setTextPadding(0);
  tft.setTextColor(C_FG, fill);
  tft.drawString(label, x + w / 2, y + h / 2);
}

// Background; terminal themes add faint raster lines and a little static
void paintBg(LovyanGFX& g, int top) {       // top = screen row of g's first line
  g.fillScreen(C_BG);
  if (!IS_TERM) return;
  bool green = themeIdx == TH_GREEN;
  uint16_t faint = green ? RGB565(0,24,6) : RGB565(28,18,0);
  uint16_t band  = green ? RGB565(0,40,12) : RGB565(46,30,0);
  for (int y = 0; y < g.height(); y++) {
    int sy = y + top;
    if (sy % 3) continue;
    bool inBand = (sy > 66 && sy < 80) || (sy > 172 && sy < 180);
    g.drawFastHLine(0, y, g.width(), inBand ? band : faint);
  }
  for (int i = g.width() * g.height() / 500; i > 0; i--)
    g.drawFastHLine(random(g.width()), random(g.height()), random(1, 4), band);
}
void paintScreen() { paintBg(tft, 0); }

// text on the page background
void textCol(uint16_t c) {
  if (IS_TERM) tft.setTextColor(c);
  else tft.setTextColor(c, C_BG);
}

// Spectrum theme: slanted rainbow stripes, bottom right of every screen
void drawRainbow() {
  if (themeIdx != TH_ZX) return;
  const uint16_t col[4] = {RGB565(216,0,0), RGB565(255,255,0), RGB565(0,200,0), RGB565(0,200,200)};
  for (int k = 0; k < 4; k++) {
    int x = 250 + k * 14;
    tft.fillTriangle(x, 239, x + 13, 239, x + 14, 227, col[k]);
    tft.fillTriangle(x + 13, 239, x + 27, 227, x + 14, 227, col[k]);
  }
}

// Window-style title bar shared by every screen
#define BAR_H 24
void drawTitleBar(const char* title) {
  if (themeIdx != TH_AMIGA) {
    tft.fillRect(0, 0, 320, BAR_H, C_BAR);
    tft.setFont(F16);
    tft.setTextDatum(TL);
    tft.setTextPadding(0);
    tft.setTextColor(C_BARTXT, C_BAR);
    tft.drawString(title, 8, 4);
    if (themeIdx == TH_C64) {                  // light blue screen border
      tft.fillRect(0, BAR_H, 4, 240 - BAR_H, C_BAR);
      tft.fillRect(316, BAR_H, 4, 240 - BAR_H, C_BAR);
    } else {
      tft.drawFastHLine(0, BAR_H - 2, 320, C_FG);
    }
    drawRainbow();
    return;
  }
  tft.fillRect(0, 0, 320, BAR_H, C_BAR);
  tft.setFont(F16);
  tft.setTextDatum(TL);
  tft.setTextPadding(0);
  tft.setTextColor(C_BARTXT, C_BAR);
  tft.drawString(title, 8, 4);
  // two overlapping squares, like a window gadget
  tft.drawRect(294, 4, 14, 12, C_BARTXT);
  tft.fillRect(300, 9, 14, 12, C_BAR);
  tft.drawRect(300, 9, 14, 12, C_BARTXT);
}

// Workbench 1.3-style window: title bar, white frame, scroll bar on the right
void drawWindow(const char* title, const char* info, int first, int shown, int count) {
  if (themeIdx != TH_AMIGA) {
    drawTitleBar(title);
    tft.setTextDatum(TR);
    tft.drawString(info, 312, 4);       // same colours as the title
    if (count > 0) {                           // thin scroll indicator
      int kh = max(12, 198 * shown / count);
      tft.fillRect(312, min(25 + 198 * first / count, 223 - kh), 4, kh, C_ACC);
    }
    return;
  }
  tft.fillRect(0, 0, 320, 22, C_BAR);
  // close gadget (tap it to open the home screen)
  tft.drawRect(3, 3, 17, 16, C_BARTXT);
  tft.drawRect(4, 4, 15, 14, C_BARTXT);
  tft.fillRect(9, 9, 5, 4, TFT_BLACK);

  tft.setFont(F16);
  tft.setTextPadding(0);
  tft.setTextColor(C_BARTXT, C_BAR);
  tft.setTextDatum(TL);
  tft.drawString(title, 26, 3);
  int left = 26 + tft.textWidth(title) + 8;
  tft.setTextDatum(TR);
  tft.drawString(info, 290, 3);
  int right = 290 - tft.textWidth(info) - 8;
  if (right > left) {                          // drag stripes
    tft.fillRect(left, 6, right - left, 3, C_BARTXT);
    tft.fillRect(left, 13, right - left, 3, C_BARTXT);
  }
  // front/back gadget
  tft.drawRect(296, 3, 14, 11, C_BARTXT);
  tft.fillRect(302, 8, 14, 11, TFT_BLACK);

  // window frame and scroll bar
  tft.fillRect(0, 22, 2, 205, C_BAR);
  tft.fillRect(318, 22, 2, 205, C_BAR);
  tft.fillRect(0, 225, 320, 2, C_BAR);
  if (count < 0) return;                       // no scroll bar
  tft.fillRect(302, 22, 2, 205, C_BAR);
  int ky = 25, kh = 198;
  if (count > 0) {
    kh = max(12, 198 * shown / count);
    ky = min(25 + 198 * first / count, 223 - kh);
  }
  tft.fillRect(306, ky, 10, kh, C_BAR);
}

void drawDots() {
  for (int i = 0; i < NUM_PAGES; i++) {
    int x = 160 + (i - (NUM_PAGES - 1) / 2.0f) * 16;
    if (i == page) tft.fillCircle(x, 233, 4, C_ACC);
    else           tft.fillCircle(x, 233, 3, C_LINE);
  }
}

// Word-wrap using the current font. Returns used height; draws only if draw==true.
int wrapText(const String& s, int x, int y, int maxW, int maxLines, bool draw) {
  int lh = tft.fontHeight();
  int lines = 0, start = 0, n = s.length();
  String line;
  while (start < n && lines < maxLines) {
    int sp = s.indexOf(' ', start);
    String word = (sp < 0) ? s.substring(start) : s.substring(start, sp);
    start = (sp < 0) ? n : sp + 1;
    String test = line.length() ? line + " " + word : word;
    if (tft.textWidth(test.c_str()) <= maxW || line.length() == 0) {
      line = test;
    } else {
      if (draw) tft.drawString(line, x, y + lines * lh);
      lines++;
      line = word;
    }
  }
  if (line.length() && lines < maxLines) {
    if (draw) tft.drawString(line, x, y + lines * lh);
    lines++;
  }
  return lines * lh;
}
