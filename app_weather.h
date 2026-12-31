#pragma once
// ============================ WEATHER ICONS =================================
enum { K_SUN, K_PART, K_CLOUD, K_FOG, K_RAIN, K_SNOW, K_STORM };

int wxKind(int c) {
  if (c == 0) return K_SUN;
  if (c <= 2) return K_PART;
  if (c == 3) return K_CLOUD;
  if (c == 45 || c == 48) return K_FOG;
  if ((c >= 51 && c <= 67) || (c >= 80 && c <= 82)) return K_RAIN;
  if ((c >= 71 && c <= 77) || c == 85 || c == 86) return K_SNOW;
  if (c >= 95) return K_STORM;
  return K_CLOUD;
}

const char* wxDesc(int c) {
  switch (c) {
    case 0: return "Clear sky";
    case 1: return "Mostly clear";
    case 2: return "Partly cloudy";
    case 3: return "Overcast";
    case 45: case 48: return "Fog";
    case 51: case 53: case 55: return "Drizzle";
    case 56: case 57: return "Freezing drizzle";
    case 61: return "Light rain";
    case 63: return "Rain";
    case 65: return "Heavy rain";
    case 66: case 67: return "Freezing rain";
    case 71: return "Light snow";
    case 73: return "Snow";
    case 75: return "Heavy snow";
    case 77: return "Snow grains";
    case 80: case 81: case 82: return "Rain showers";
    case 85: case 86: return "Snow showers";
    case 95: return "Thunderstorm";
    case 96: case 99: return "Thunderstorm, hail";
  }
  return "Unknown";
}

void drawCloud(int cx, int cy, int s, uint16_t col) {
  tft.fillCircle(cx - s * 55 / 100, cy + s * 15 / 100, s * 35 / 100, col);
  tft.fillCircle(cx - s * 5 / 100,  cy - s * 15 / 100, s * 50 / 100, col);
  tft.fillCircle(cx + s * 55 / 100, cy + s * 20 / 100, s * 32 / 100, col);
  tft.fillRect(cx - s * 55 / 100, cy + s * 15 / 100, s * 110 / 100, s * 37 / 100, col);
}

void drawSun(int cx, int cy, int s, uint16_t col) {
  tft.fillCircle(cx, cy, s * 45 / 100, col);
  for (int k = 0; k < 8; k++) {
    float a = k * 0.785398f;
    int x0 = cx + cosf(a) * s * 65 / 100, y0 = cy + sinf(a) * s * 65 / 100;
    int x1 = cx + cosf(a) * s * 95 / 100, y1 = cy + sinf(a) * s * 95 / 100;
    tft.drawLine(x0, y0, x1, y1, col);
    tft.drawLine(x0 + 1, y0, x1 + 1, y1, col);
  }
}

void drawWxIcon(int cx, int cy, int s, int code) {
  const uint16_t SUN = RGB565(255, 200, 30), CLD = RGB565(200, 205, 215),
                 DRK = RGB565(120, 125, 140), RAIN = RGB565(140, 220, 255);
  switch (wxKind(code)) {
    case K_SUN:  drawSun(cx, cy, s, SUN); break;
    case K_PART: drawSun(cx + s * 35 / 100, cy - s * 35 / 100, s * 70 / 100, SUN);
                 drawCloud(cx - s * 10 / 100, cy + s * 20 / 100, s * 80 / 100, CLD); break;
    case K_CLOUD: drawCloud(cx, cy, s, CLD); break;
    case K_FOG:  drawCloud(cx, cy - s * 25 / 100, s * 90 / 100, CLD);
                 for (int i = 0; i < 3; i++)
                   tft.drawFastHLine(cx - s * 70 / 100, cy + s * 35 / 100 + i * s * 22 / 100, s * 140 / 100, DRK);
                 break;
    case K_RAIN: drawCloud(cx, cy - s * 25 / 100, s * 90 / 100, DRK);
                 for (int i = -1; i <= 1; i++) {
                   int x = cx + i * s * 40 / 100, y = cy + s * 35 / 100;
                   tft.drawLine(x, y, x - s * 12 / 100, y + s * 35 / 100, RAIN);
                   tft.drawLine(x + 1, y, x - s * 12 / 100 + 1, y + s * 35 / 100, RAIN);
                 }
                 break;
    case K_SNOW: drawCloud(cx, cy - s * 25 / 100, s * 90 / 100, CLD);
                 for (int i = -1; i <= 1; i++)
                   tft.fillCircle(cx + i * s * 40 / 100, cy + s * 50 / 100, max(2, s / 10), TFT_WHITE);
                 break;
    case K_STORM: drawCloud(cx, cy - s * 25 / 100, s * 90 / 100, DRK);
                 tft.fillTriangle(cx + s / 10, cy + s * 20 / 100, cx - s * 30 / 100, cy + s * 60 / 100,
                                  cx + s * 5 / 100, cy + s * 60 / 100, SUN);
                 tft.fillTriangle(cx + s * 5 / 100, cy + s * 60 / 100, cx + s * 30 / 100, cy + s * 35 / 100,
                                  cx - s * 10 / 100, cy + s * 95 / 100, SUN);
                 break;
  }
}

#include "moon.h"

// Disc drawn line by line; mirrored south of the equator
void drawMoon(int cx, int cy, int r, double a, bool south) {
  bool litRight = (a < M_PI) != south;
  double c = cos(a);
  for (int dy = -r; dy <= r; dy++) {
    int hw = (int)(sqrt((double)(r * r - dy * dy)) + 0.5);
    tft.drawFastHLine(cx - hw, cy + dy, 2 * hw + 1, RGB565(55, 55, 70));
    int from = lround(hw * c);                 // terminator
    if (from >= hw) continue;
    int x = litRight ? cx + from : cx - hw;
    tft.drawFastHLine(x, cy + dy, hw - from + 1, RGB565(245, 238, 200));
  }
}

String moonClock(time_t t) {
  if (!t) return "--:--";
  struct tm m;
  localtime_r(&t, &m);
  char b[10];
  int h = use24h ? m.tm_hour : (m.tm_hour % 12 ? m.tm_hour % 12 : 12);
  snprintf(b, sizeof(b), "%d:%02d%s", h, m.tm_min, use24h ? "" : (m.tm_hour >= 12 ? "p" : "a"));
  return b;
}

// Phase disc top right, name and rise/set times of the selected city below
void drawMoonInfo() {
  time_t now = time(nullptr);
  if (now < 1700000000) return;
  const Zone& z = ZONES[zoneIdx];
  double a = moonElongation(now);
  time_t rise, set;
  moonRiseSet(now, z.lat, z.lon, rise, set);
  drawMoon(272, 50, 18, a, z.lat < 0);
  tft.setFont(F16);
  tft.setTextDatum(TC);
  textCol(C_DIM);
  tft.drawString(String((int)lround((1 - cos(a)) * 50)) + "%", 272, 70);
  tft.setTextDatum(TL);
  textCol(C_ACC);
  String line = String(moonName(a)) + "  up " + moonClock(rise) + " dn " + moonClock(set);
  tft.drawString(line, 8, 148);
}

void drawWeatherPage() {
  paintScreen();
  LOCK();
  String title = String("Weather - ") + ZONES[zoneIdx].name;
  drawWindow(title.c_str(), "", 0, 0, 0);     // nothing to scroll: full-height knob
  if (!wx.valid) {
    tft.setFont(F16);
    textCol(C_DIM);
    tft.setTextDatum(MC);
    tft.drawString(WiFi.status() == WL_CONNECTED ? "Loading weather..." : "Waiting for WiFi...", 152, 110);
  } else {
    drawWxIcon(52, 78, 32, wx.code);
    {
      float tv = useF ? wx.temp * 9.0f / 5.0f + 32.0f : wx.temp;
      char num[10];
      snprintf(num, sizeof(num), "%.0f", tv);
      tft.setFont(F24);
      tft.setTextDatum(TL);
      textCol(C_FG);
      tft.drawString(num, 108, 38);
      int nw = tft.textWidth(num);
      tft.setFont(F16);
      tft.drawString(useF ? "\xC2\xB0" "F" : "\xC2\xB0" "C", 108 + nw + 4, 42);
    }
    tft.setFont(F20);
    textCol(C_ACC);
    tft.drawString(wxDesc(wx.code), 108, 84);

    tft.setFont(F16);
    textCol(C_DIM);
    char l1[64], l2[64];
    float wind = wx.wind;
    snprintf(l1, sizeof(l1), "Feels %s   Hum %d%%   Wind %.0f km/h", fmtTemp(wx.feels).c_str(), wx.hum, wind);
    snprintf(l2, sizeof(l2), "Today %s / %s   Rain %d%%", fmtTemp(wx.tmax[0]).c_str(), fmtTemp(wx.tmin[0]).c_str(), wx.pop[0]);
    tft.drawString(l1, 8, 116);
    tft.drawString(l2, 8, 132);
    drawMoonInfo();

    for (int i = 0; i < 3; i++) {
      int x = 6 + i * 99, y = 166;
      tft.fillRoundRect(x, y, 96, 56, 8, C_HDR);
      tft.setFont(F16);
      tft.setTextDatum(TC);
      tft.setTextColor(C_FG, C_HDR);
      tft.drawString(wx.dow[i + 1], x + 48, y + 2);
      drawWxIcon(x + 48, y + 30, 8, wx.dcode[i + 1]);
      tft.setTextColor(C_DIM, C_HDR);
      String hl = fmtTemp(wx.tmax[i + 1]) + " " + fmtTemp(wx.tmin[i + 1]);
      tft.drawString(hl, x + 48, y + 40);
    }
  }
  UNLOCK();
  drawDots();
}

bool fetchWeather() {
  char url[420];
  snprintf(url, sizeof(url),
    "https://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f"
    "&current=temperature_2m,relative_humidity_2m,apparent_temperature,weather_code,wind_speed_10m"
    "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max"
    "&timezone=auto&forecast_days=4",
    ZONES[zoneIdx].lat, ZONES[zoneIdx].lon);

  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(10000);
  if (!http.begin(client, url)) return false;
  int code = http.GET();
  if (code != 200) { http.end(); return false; }
  String body = http.getString();
  http.end();

  JsonDocument doc;
  if (deserializeJson(doc, body)) return false;

  Weather w;
  JsonObject cur = doc["current"];
  if (cur.isNull()) return false;
  w.temp  = cur["temperature_2m"] | 0.0f;
  w.feels = cur["apparent_temperature"] | 0.0f;
  w.hum   = cur["relative_humidity_2m"] | 0;
  w.code  = cur["weather_code"] | 0;
  w.wind  = cur["wind_speed_10m"] | 0.0f;
  JsonObject d = doc["daily"];
  for (int i = 0; i < 4; i++) {
    w.tmax[i]  = d["temperature_2m_max"][i] | 0.0f;
    w.tmin[i]  = d["temperature_2m_min"][i] | 0.0f;
    w.dcode[i] = d["weather_code"][i] | 0;
    w.pop[i]   = d["precipitation_probability_max"][i] | 0;
    const char* ds = d["time"][i] | "";
    int y, m, dd;
    if (sscanf(ds, "%d-%d-%d", &y, &m, &dd) == 3) {
      struct tm t = {};
      t.tm_year = y - 1900; t.tm_mon = m - 1; t.tm_mday = dd; t.tm_hour = 12;
      mktime(&t);
      strlcpy(w.dow[i], DAYS3[t.tm_wday], sizeof(w.dow[i]));
    }
  }
  w.valid = true;
  LOCK(); wx = w; UNLOCK();
  return true;
}
