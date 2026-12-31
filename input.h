#pragma once
// ============================ TOUCH =========================================
void changeTimeField(int col, int d) {
  switch (col) {
    case 0: ts[0] = (ts[0] + d + 24) % 24; break;
    case 1: ts[1] = (ts[1] + d + 60) % 60; break;
    case 2: { int dim = daysIn(ts[4], ts[3]); ts[2] = (ts[2] - 1 + d + dim) % dim + 1; break; }
    case 3: ts[3] = (ts[3] - 1 + d + 12) % 12 + 1; break;
    case 4: ts[4] = constrain(ts[4] + d, 2024, 2099); break;
  }
  int dim = daysIn(ts[4], ts[3]);
  if (ts[2] > dim) ts[2] = dim;
}

void tapTime(int x, int y) {
  int col = constrain(x / 64, 0, 4);
  if (y >= 44 && y < 84)        { changeTimeField(col, +1); drawTimeSet(); }
  else if (y >= 124 && y < 164) { changeTimeField(col, -1); drawTimeSet(); }
  else if (y >= 188) {
    if (x < 160) {                       // Save
      struct tm t = {};
      t.tm_year = ts[4] - 1900; t.tm_mon = ts[3] - 1; t.tm_mday = ts[2];
      t.tm_hour = ts[0]; t.tm_min = ts[1]; t.tm_sec = 0; t.tm_isdst = -1;
      time_t tt = mktime(&t);
      struct timeval tv = {tt, 0};
      settimeofday(&tv, nullptr);
      ntpOn = false;
      savePrefs();
      applyTimeConfig();
    }
    overlay = OV_NONE;
    redraw();
  }
}

void selectZone(int i) {
  zoneIdx = i;
  savePrefs();
  applyTimeConfig();
  LOCK(); wx.valid = false; UNLOCK();
  reqWeather = true;
  overlay = OV_NONE;
  redraw();
}

void tapTz(int x, int y) {
  if (y < 32) { if (x > 240) { overlay = OV_NONE; redraw(); } return; }
  int r = (y - 36) / TZ_ROW_H;
  int i = tzScroll + r;
  if (y >= 36 && r < TZ_VIS && i < ZONE_COUNT) selectZone(i);
}

void tapSettings(int x, int y) {
  for (int i = 0; i < SET_BTN_COUNT; i++) {
    int bx, by, bw, bh;
    settingsBtnRect(i, bx, by, bw, bh);
    if (x < bx || x > bx + bw || y < by || y > by + bh) continue;
    switch (i) {
      case 0:
        tzScroll = constrain(zoneIdx - 2, 0, max(0, ZONE_COUNT - TZ_VIS));
        overlay = OV_TZ; drawTz(); return;
      case 1: {
        time_t now = time(nullptr); struct tm t; localtime_r(&now, &t);
        ts[0] = t.tm_hour; ts[1] = t.tm_min; ts[2] = t.tm_mday; ts[3] = t.tm_mon + 1;
        ts[4] = max(2024, t.tm_year + 1900);
        overlay = OV_TIME; drawTimeSet(); return;
      }
      case 2: ntpOn = !ntpOn; savePrefs(); applyTimeConfig(); break;
      case 3: use24h = !use24h; savePrefs(); break;
      case 4: brightIdx = (brightIdx + 1) % 4; tft.setBrightness(BRIGHT[brightIdx]); savePrefs(); break;
      case 5: useF = !useF; savePrefs(); break;
      case 6: ESP.restart(); break;
      case 9: overlay = OV_ABOUT; drawAbout(); return;
      case 8: themeIdx = (themeIdx + 1) % TH_COUNT; savePrefs(); break;
      case 7: reqWeather = true; reqNews[0] = reqNews[1] = reqNews[2] = true; break;
    }
    drawSettingsPage();
    return;
  }
}

void tapPage(int x, int y) {
  switch (page) {
    case P_CLOCK: openHome(); break;
    case P_WEATHER: if (y < 28 && x < 28) openHome(); else reqWeather = true; break;
    case P_NEWS0: case P_NEWS1: case P_NEWS2:
      if (y < 28 && x < 28) openHome();
      else if (y < 28) { int f = page - P_NEWS0; reqNews[f] = true; }
      else tapHeadline(page - P_NEWS0, y);
      break;
    case P_SETTINGS: tapSettings(x, y); break;
  }
}

void onGesture(int sx, int sy, int ex, int ey) {
  int dx = ex - sx, dy = ey - sy;
  bool swipeH = abs(dx) > 45 && abs(dx) > abs(dy) * 1.5f;
  bool swipeV = abs(dy) > 35 && abs(dy) > abs(dx) * 1.5f;

  if (overlay == OV_TZ) {
    if (swipeV) {
      tzScroll = constrain(tzScroll + (dy < 0 ? 3 : -3), 0, max(0, ZONE_COUNT - TZ_VIS));
      drawTz();
    } else if (!swipeH) tapTz(sx, sy);
    return;
  }
  if (overlay == OV_QR) { overlay = OV_NONE; pageShownAt = millis(); redraw(); return; }
  if (overlay == OV_ABOUT) { overlay = OV_NONE; redraw(); return; }
  if (overlay == OV_HOME) { if (!swipeH && !swipeV) tapHome(sx, sy); return; }
  if (overlay == OV_TIME) { if (!swipeH && !swipeV) tapTime(sx, sy); return; }

  if (swipeH) {
    page = (page + (dx < 0 ? 1 : -1) + NUM_PAGES) % NUM_PAGES;
    pageShownAt = millis();
    redraw();
    return;
  }
  if (swipeV && page >= P_NEWS0 && page <= P_NEWS2) {
    int f = page - P_NEWS0;
    LOCK();
    int cnt = news[f].count, step = max(1, newsShown[f]);
    if (dy < 0) { if (newsFirst[f] + step < cnt) newsFirst[f] += step; }
    else        { newsFirst[f] = max(0, newsFirst[f] - step); }
    UNLOCK();
    drawNewsPage(f);
    return;
  }
  if (!swipeH && !swipeV) tapPage(sx, sy);
}

void handleTouch() {
  static bool down = false;
  static int sx, sy, lx, ly;
  static uint32_t lastTouch = 0, downAt = 0;
  int32_t x, y;
  if (tft.getTouch(&x, &y)) {
    lastActivity = millis();
    userTouched = true;
    if (!down) { down = true; sx = x; sy = y; downAt = millis(); }
    lx = x; ly = y;
    lastTouch = millis();
  } else if (down && millis() - lastTouch > 60) {   // small release debounce
    down = false;
    bool longPress = lastTouch - downAt > 700 && abs(lx - sx) < 20 && abs(ly - sy) < 20;
    if (longPress && overlay == OV_NONE) openHome();
    else onGesture(sx, sy, lx, ly);
  }
}
