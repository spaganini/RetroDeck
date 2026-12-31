#pragma once
// RetroDeck home: 3x2 tiles, same order as the Page enum
void drawHome() {
  const char* NAMES[NUM_PAGES] = {"Clock", "Weather", "News", "Tech", "ANSA", "Settings"};
  paintScreen();
  drawTitleBar("RetroDeck");
  for (int i = 0; i < NUM_PAGES; i++) {
    int x = 8 + (i % 3) * 104, y = 36 + (i / 3) * 100;
    drawBtn(x, y, 96, 88, NAMES[i], C_BTN);
    tft.drawRoundRect(x, y, 96, 88, 8, C_DIM);
  }
}

void openHome() { overlay = OV_HOME; drawHome(); }

void tapHome(int x, int y) {
  if (y < 36) return;
  int i = constrain(x / 107, 0, 2) + (y >= 132 ? 3 : 0);
  page = i;
  overlay = OV_NONE;
  pageShownAt = millis();
  redraw();
}
