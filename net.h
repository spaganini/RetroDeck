#pragma once
void netTask(void*) {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  uint32_t nextWx = 0, nextNews[3] = {0, 0, 0}, lastTry = millis();
  bool wasConnected = false;
  auto due = [](uint32_t t) { return (int32_t)(millis() - t) >= 0; };

  for (;;) {
    if (WiFi.status() != WL_CONNECTED) {
      if (wasConnected) { wasConnected = false; uiDirty = true; }
      if (millis() - lastTry > 15000) { lastTry = millis(); WiFi.disconnect(); WiFi.begin(WIFI_SSID, WIFI_PASS); }
      vTaskDelay(pdMS_TO_TICKS(500));
      continue;
    }
    if (!wasConnected) { wasConnected = true; if (ntpOn) applyTimeConfig(); uiDirty = true; }

    if (reqWeather) { reqWeather = false; nextWx = millis(); }
    if (due(nextWx)) {
      bool ok = fetchWeather();
      nextWx = millis() + (ok ? WX_INTERVAL_MS : 60000UL);
      uiDirty = true;
    }
    for (int f = 0; f < 3; f++) {
      if (reqNews[f]) { reqNews[f] = false; nextNews[f] = millis(); }
      if (due(nextNews[f])) {
        bool ok = fetchFeed(f);
        nextNews[f] = millis() + (ok ? NEWS_INTERVAL_MS : 60000UL);
        uiDirty = true;
      }
    }
    vTaskDelay(pdMS_TO_TICKS(300));
  }
}
