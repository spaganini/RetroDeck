/*
 * RetroDeck: clock / weather / RSS news on ESP32-S3 2.8" touch
 * Home screen: tap the clock, or long-press any page.
 * Stefano Paganini - 2026
 * ---------------------------------------------------------------------------
 * Libraries (Library Manager):
 *   - LovyanGFX   (>= 1.1.x)
 *   - ArduinoJson (>= 7.x)
 * Target board: Freenove ESP32-S3 Display 2.8" (FNK0104B), 240x320 IPS.
 * Arduino IDE: Board "ESP32S3 Dev Module", USB CDC On Boot = Enabled,
 *              Flash Size = 16MB (128Mb), PSRAM = OPI PSRAM.
 *
 * Auto-rotation: clock -> weather -> BBC -> CNN -> ANSA -> clock ... (5 s each).
 * Touching the screen pauses it; it restarts after 15 s without touches.
 *
 * Screens (swipe LEFT / RIGHT, wraps around):
 *   1. Clock      2. Weather      3. BBC news     4. CNN news
 *   5. ANSA news  6. Settings
 *   News pages: swipe UP / DOWN to scroll headlines, tap the header to refresh.
 *   Settings: time zone (also sets the weather city), manual time/date,
 *             NTP on/off, 12h/24h, brightness, C/F, restart.
 *
 * Weather: Open-Meteo (free, no API key). News: plain RSS over HTTPS.
 *
 * Note: all news pages are provided as examples and all trademarks and trade names are property of their respective owners.
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <time.h>
#include <sys/time.h>
#include "esp_sntp.h"

#define LGFX_USE_V1
#include <LovyanGFX.hpp>

#include "config.h"
#include "hardware.h"
#include "core.h"
#include "app_weather.h"
#include "app_clock.h"
#include "app_news.h"
#include "app_settings.h"
#include "launcher.h"
#include "screens.h"
#include "net.h"
#include "input.h"

// ============================ SETUP / LOOP ==================================
void setup() {
  Serial.begin(115200);
  prefs.begin("clock", false);
  zoneIdx   = constrain(prefs.getInt("zone", 0), 0, ZONE_COUNT - 1);
  ntpOn     = prefs.getBool("ntp", true);
  use24h    = prefs.getBool("h24", true);
  useF      = prefs.getBool("useF", false);
  brightIdx = constrain(prefs.getInt("bri", 0), 0, 3);
  themeIdx  = constrain(prefs.getInt("theme", TH_AMIGA), 0, TH_COUNT - 1);

  dataMutex = xSemaphoreCreateMutex();

  tft.init();
  tft.setRotation(1);                       // landscape 320x240
  tft.setBrightness(BRIGHT[brightIdx]);
  paintScreen();

  applyTimeConfig();
  xTaskCreatePinnedToCore(netTask, "net", 16384, nullptr, 1, nullptr, 0);
  redraw();
}

void loop() {
  handleTouch();

  // Auto-rotation: paused while the user interacts, resumes after AUTO_RESUME_MS.
  // Overlays (time zone list, set time) are never interrupted.
  if (overlay == OV_NONE) {
    uint32_t nowMs = millis();
    bool idle = !userTouched || (nowMs - lastActivity >= AUTO_RESUME_MS);
    if (idle && nowMs - pageShownAt >= AUTO_PAGE_MS) {
      page = (page + 1 >= P_SETTINGS) ? P_CLOCK : page + 1;   // settings is not in the loop
      if (page >= P_NEWS0 && page <= P_NEWS2) {
        LOCK(); newsFirst[page - P_NEWS0] = 0; UNLOCK();
      }
      pageShownAt = nowMs;
      redraw();
    }
  }

  // the QR code closes by itself
  if (overlay == OV_QR && millis() - qrShownAt >= QR_TIME_MS) {
    overlay = OV_NONE; pageShownAt = millis(); redraw();
  }

  // the home screen closes by itself when left idle
  if (overlay == OV_HOME && millis() - lastActivity >= AUTO_RESUME_MS) {
    overlay = OV_NONE; pageShownAt = millis(); redraw();
  }

  static int lastSec = -1;
  if (overlay == OV_NONE && page == P_CLOCK) {
    time_t now = time(nullptr);
    struct tm t; localtime_r(&now, &t);
    if (t.tm_sec != lastSec) { lastSec = t.tm_sec; drawClockTime(); }
  }
  if (uiDirty) {
    uiDirty = false;
    if (overlay == OV_NONE) redraw();
  }
  delay(10);
}
