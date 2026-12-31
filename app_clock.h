#pragma once
// Analog clock in the style of the Workbench 1.3 Clock window
#define DIAL_SIZE 193
#define DIAL_X 14
#define DIAL_Y 27
static LGFX_Sprite dial(&tft);

// tapered diamond hand; turn = fraction of a full circle, clockwise from 12
void drawHand(float turn, int len, int half, uint16_t col) {
  const int c = DIAL_SIZE / 2;
  float a = turn * TWO_PI, dx = sinf(a), dy = -cosf(a);
  int tx = c + dx * len,  ty = c + dy * len;          // tip
  int bx = c - dx * 10,   by = c - dy * 10;           // tail
  int mx = c + dx * len * 0.3f, my = c + dy * len * 0.3f;
  int px = -dy * half, py = dx * half;                // sideways offset
  dial.fillTriangle(tx, ty, mx + px, my + py, mx - px, my - py, col);
  dial.fillTriangle(bx, by, mx + px, my + py, mx - px, my - py, col);
}

void drawDial(const struct tm& t, bool ok) {
  if (!dial.getBuffer()) {
    dial.setColorDepth(16);
    dial.setPsram(true);
    if (!dial.createSprite(DIAL_SIZE, DIAL_SIZE)) return;
  }
  const int c = DIAL_SIZE / 2;
  paintBg(dial, DIAL_Y);
  dial.drawCircle(c, c, 95, C_FG);
  dial.drawCircle(c, c, 94, C_FG);
  for (int i = 0; i < 60; i++) {
    float a = i * TWO_PI / 60;
    int x = c + sinf(a) * 86, y = c - cosf(a) * 86;
    if (i % 5 == 0) dial.fillRect(x - 3, y - 3, 7, 7, C_FG);
    else            dial.fillRect(x, y, 2, 2, C_FG);
  }
  if (ok) {
    drawHand((t.tm_hour % 12 + t.tm_min / 60.0f) / 12, 50, 7, C_FG);
    drawHand((t.tm_min + t.tm_sec / 60.0f) / 60, 76, 5, C_FG);
    drawHand(t.tm_sec / 60.0f, 80, 2, C_ACC);
  }
  dial.fillCircle(c, c, 4, C_ACC);
  dial.pushSprite(DIAL_X, DIAL_Y);
}

// called once per second: dial, digital time and date
void drawClockTime() {
  time_t now = time(nullptr);
  bool ok = now > 1700000000;
  struct tm t;
  localtime_r(&now, &t);
  drawDial(t, ok);

  char hm[10] = "--:--", day[16] = "Waiting", date[24] = "for time", year[8] = "";
  if (ok) {
    int h = use24h ? t.tm_hour : (t.tm_hour % 12 ? t.tm_hour % 12 : 12);
    snprintf(hm, sizeof(hm), "%d:%02d", h, t.tm_min);
    snprintf(day, sizeof(day), "%s", DAYS[t.tm_wday]);
    snprintf(date, sizeof(date), "%d %s", t.tm_mday, MONTHS[t.tm_mon]);
    snprintf(year, sizeof(year), "%d", t.tm_year + 1900);
  }
  tft.setTextDatum(TC);
  tft.setTextColor(C_FG, C_BG);
  tft.setTextPadding(104);
  tft.setFont(F24);
  tft.drawString(hm, 263, 36);
  tft.setFont(F16);
  tft.drawString(!use24h && ok ? (t.tm_hour >= 12 ? "PM" : "AM") : "", 263, 72);
  tft.drawString(day, 263, 96);
  tft.drawString(date, 263, 116);
  tft.drawString(year, 263, 136);
  tft.setTextPadding(0);
}

void drawClockPage() {
  paintScreen();
  String title = String("Clock - ") + ZONES[zoneIdx].name;
  drawWindow(title.c_str(), WiFi.status() == WL_CONNECTED ? "WiFi" : "no WiFi", 0, 0, -1);

  LOCK();
  if (wx.valid) {
    drawWxIcon(263, 176, 14, wx.code);
    tft.setFont(F16);
    tft.setTextDatum(TC);
    tft.setTextColor(C_FG, C_BG);
    tft.drawString(fmtTemp(wx.temp), 263, 200);
  }
  UNLOCK();
  drawDots();
  drawClockTime();
}
