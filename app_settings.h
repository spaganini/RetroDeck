#pragma once
const int SET_BTN_COUNT = 10;
void settingsBtnRect(int i, int& x, int& y, int& w, int& h) {
  x = 8 + (i % 2) * 156; y = 28 + (i / 2) * 36; w = 148; h = 32;
}

void drawSettingsPage() {
  paintScreen();
  drawTitleBar("Settings");
  String labels[SET_BTN_COUNT] = {
    String("Zone: ") + ZONES[zoneIdx].name,
    "Set time",
    String("NTP: ") + (ntpOn ? "ON" : "OFF"),
    String("Clock: ") + (use24h ? "24h" : "12h"),
    String("Light: ") + (BRIGHT[brightIdx] * 100 / 255) + "%",
    String("Units: \xC2\xB0") + (useF ? "F" : "C"),
    "Restart",
    "Refresh data",
    String(THEMES[themeIdx].name),
    "About"
  };
  for (int i = 0; i < SET_BTN_COUNT; i++) {
    int x, y, w, h;
    settingsBtnRect(i, x, y, w, h);
    drawBtn(x, y, w, h, labels[i], (i == 2 && ntpOn) ? C_GOOD : C_BTN);
  }
  tft.setFont(F12);
  tft.setTextDatum(TL);
  textCol(C_DIM);
  String info = (WiFi.status() == WL_CONNECTED)
                ? String("WiFi: ") + WiFi.SSID() + "   IP: " + WiFi.localIP().toString()
                : String("WiFi: not connected");
  tft.drawString(info, 8, 208);
  drawDots();
}

#define TZ_ROW_H 31
#define TZ_VIS 6
void drawTz() {
  paintScreen();
  drawTitleBar("Time zone");
  drawBtn(244, 1, 68, 22, "Back", C_BTN);
  for (int r = 0; r < TZ_VIS; r++) {
    int i = tzScroll + r;
    if (i >= ZONE_COUNT) break;
    int y = 36 + r * TZ_ROW_H;
    bool sel = (i == zoneIdx);
    uint16_t bg = sel ? C_ACC : C_BTN;
    tft.fillRoundRect(6, y, 308, TZ_ROW_H - 4, 6, bg);
    tft.setFont(F20);
    tft.setTextDatum(TL);
    tft.setTextColor(sel ? C_HDR : C_FG, bg);
    tft.drawString(ZONES[i].name, 16, y + 4);
  }
}

void drawTimeSet() {
  paintScreen();
  drawTitleBar("Set date/time (NTP off)");
  const char* lab[5] = {"Hour", "Min", "Day", "Month", "Year"};
  for (int c = 0; c < 5; c++) {
    int x = c * 64;
    tft.setFont(F16);
    tft.setTextDatum(TC);
    textCol(C_DIM);
    tft.drawString(lab[c], x + 32, 26);
    drawBtn(x + 4, 44, 56, 40, "+", C_BTN);
    char b[8];
    if (c == 4) snprintf(b, sizeof(b), "%d", ts[c]); else snprintf(b, sizeof(b), "%02d", ts[c]);
    tft.setFont(F24);
    tft.setTextDatum(MC);
    textCol(C_FG);
    tft.drawString(b, x + 32, 104);
    drawBtn(x + 4, 124, 56, 40, "-", C_BTN);
  }
  drawBtn(20, 188, 130, 42, "Save", C_GOOD);
  drawBtn(170, 188, 130, 42, "Cancel", C_BAD);
}

// About screen: tap anywhere to go back
void drawAbout() {
  paintScreen();
  drawTitleBar("About");

  const uint16_t col[6] = {RGB565(230,50,50), RGB565(255,140,0), RGB565(255,220,0),
                           RGB565(60,200,80), RGB565(0,190,220), RGB565(170,110,240)};
  for (int i = 0; i < 6; i++) tft.fillRect(10 + i * 50, 30, 50, 38, col[i]);
  tft.setFont(F24);
  tft.setTextDatum(TC);
  tft.setTextPadding(0);
  tft.setTextColor(TFT_BLACK);                 // transparent background
  for (int dx = 0; dx < 3; dx++) tft.drawString("RetroDeck v. 0.2", 159 + dx, 33);   // bold

  const char* TEXT[3] = {
    "Idea, concept, ESP32 code by Stefano Paganini (C) 2026",
    "Part of the code has been optimized by Claude  (C) Anthropic.",
    "All trademarks, service marks, and trade names mentioned on this site are the property of their respective owners."
  };
  tft.setFont(F16);
  tft.setTextDatum(TL);
  textCol(C_FG);
  int y = 76;
  for (int i = 0; i < 3; i++) y += wrapText(TEXT[i], 10, y, 298, 5, true) + 6;
}
