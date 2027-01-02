#pragma once
// ============================ WEB SETTINGS (port 80) ========================
#include <WebServer.h>
#include <ESPmDNS.h>

WebServer web(80);
String webToken;          // stops other websites from submitting the forms
bool webStarted = false;

String option(int value, const char* label, int current) {
  return String("<option value='") + value + (value == current ? "' selected>" : "'>") + label + "</option>";
}

void webPage() {
  String h;
  h.reserve(5000);
  h = F("<!doctype html><html><head><meta charset='utf-8'>"
        "<meta name='viewport' content='width=device-width,initial-scale=1'><title>RetroDeck</title><style>"
        "body{font-family:monospace;background:#0055aa;color:#fff;max-width:26em;margin:auto;padding:1em}"
        "h1{background:#fff;color:#0055aa;font-size:1.3em;padding:.3em .5em}"
        "label{display:block;margin-top:1em}select,input,button{font:inherit;width:100%;padding:.5em;box-sizing:border-box}"
        "button{margin-top:1em;background:#002;color:#fff;border:2px solid #fff}</style></head><body>"
        "<h1>RetroDeck settings</h1>");
  if (web.hasArg("saved")) h += F("<p><b>Saved.</b></p>");
  String tok = "<input type='hidden' name='token' value='" + webToken + "'>";

  h += "<form method='post' action='/save'>" + tok + "<label>Time zone<select name='zone'>";
  for (int i = 0; i < ZONE_COUNT; i++) h += option(i, ZONES[i].name, zoneIdx);
  h += F("</select></label><label>Theme<select name='theme'>");
  for (int i = 0; i < TH_COUNT; i++) h += option(i, THEMES[i].name, themeIdx);
  h += F("</select></label><label>Brightness<select name='bri'>");
  const char* LEVELS[4] = {"Level 1", "Level 2", "Level 3", "Level 4"};
  for (int i = 0; i < 4; i++) h += option(i, LEVELS[i], brightIdx);
  h += F("</select></label><label>Clock<select name='h24'>");
  h += option(1, "24 hour", use24h) + option(0, "12 hour", use24h);
  h += F("</select></label><label>Temperature<select name='useF'>");
  h += option(0, "Celsius", useF) + option(1, "Fahrenheit", useF);
  h += F("</select></label><label>Automatic time (NTP)<select name='ntp'>");
  h += option(1, "On", ntpOn) + option(0, "Off", ntpOn);
  h += F("</select></label><label>Set date and time (only with NTP off)"
         "<input type='datetime-local' name='when'></label><button>Save</button></form>");

  h += "<form method='post' action='/refresh'>" + tok + "<button>Refresh data</button></form>";
  h += "<form method='post' action='/restart'>" + tok + "<button>Restart RetroDeck</button></form></body></html>";
  web.send(200, "text/html", h);
}

bool tokenOk() {
  if (web.arg("token") == webToken) return true;
  web.send(403, "text/plain", "Reload the page and try again.");
  return false;
}

void backToPage(const char* to) {
  web.sendHeader("Location", to);
  web.send(303);
}

// value of a form field, kept within range; unchanged if the field is missing
int field(const char* name, int current, int count) {
  return web.hasArg(name) ? constrain((int)web.arg(name).toInt(), 0, count - 1) : current;
}

void webSave() {
  if (!tokenOk()) return;
  int zone = field("zone", zoneIdx, ZONE_COUNT);
  bool zoneChanged = zone != zoneIdx;
  zoneIdx   = zone;
  themeIdx  = field("theme", themeIdx, TH_COUNT);
  brightIdx = field("bri", brightIdx, 4);
  use24h    = field("h24", use24h, 2);
  useF      = field("useF", useF, 2);
  ntpOn     = field("ntp", ntpOn, 2);
  savePrefs();
  applyTimeConfig();
  tft.setBrightness(BRIGHT[brightIdx]);

  int y, mo, d, hh, mm;
  if (!ntpOn && sscanf(web.arg("when").c_str(), "%d-%d-%dT%d:%d", &y, &mo, &d, &hh, &mm) == 5) {
    struct tm t = {};
    t.tm_year = y - 1900; t.tm_mon = mo - 1; t.tm_mday = d;
    t.tm_hour = hh; t.tm_min = mm; t.tm_isdst = -1;
    struct timeval tv = {mktime(&t), 0};
    settimeofday(&tv, nullptr);
  }
  if (zoneChanged) {
    LOCK(); wx.valid = false; UNLOCK();
    reqWeather = true;
  }
  overlay = OV_NONE;                     // show the change on the device right away
  pageShownAt = millis();
  redraw();
  backToPage("/?saved=1");
}

// call from loop(): starts the server once WiFi is up, then serves requests
void webLoop() {
  if (!webStarted) {
    if (WiFi.status() != WL_CONNECTED) return;
    webToken = String(esp_random(), HEX);
    web.on("/", HTTP_GET, webPage);
    web.on("/save", HTTP_POST, webSave);
    web.on("/refresh", HTTP_POST, [] {
      if (!tokenOk()) return;
      reqWeather = true; reqNews[0] = reqNews[1] = reqNews[2] = true;
      backToPage("/");
    });
    web.on("/restart", HTTP_POST, [] {
      if (!tokenOk()) return;
      web.send(200, "text/plain", "Restarting...");
      delay(500);
      ESP.restart();
    });
    web.begin();
    if (MDNS.begin("retrodeck")) MDNS.addService("http", "tcp", 80);
    webStarted = true;
    Serial.printf("Settings page: http://%s/\n", WiFi.localIP().toString().c_str());
  }
  web.handleClient();
}
