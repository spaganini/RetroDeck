#pragma once
void redraw() {
  if (overlay == OV_TZ)   { drawTz(); return; }
  if (overlay == OV_TIME) { drawTimeSet(); return; }
  if (overlay == OV_HOME) { drawHome(); return; }
  if (overlay == OV_QR) { drawQr(); return; }
  if (overlay == OV_ABOUT) { drawAbout(); return; }
  switch (page) {
    case P_CLOCK:    drawClockPage(); break;
    case P_WEATHER:  drawWeatherPage(); break;
    case P_NEWS0:    drawNewsPage(0); break;
    case P_NEWS1:    drawNewsPage(1); break;
    case P_NEWS2:    drawNewsPage(2); break;
    case P_SETTINGS: drawSettingsPage(); break;
  }
}
