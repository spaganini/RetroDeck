#pragma once
// ============================ USER CONFIG ===================================
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";

// RSS feeds (URLs change now and then - check them if a feed stays empty)
struct Feed { const char* name; const char* url; uint16_t color; };
#define RGB565(r,g,b) ((((r)&0xF8)<<8)|(((g)&0xFC)<<3)|((b)>>3))
const Feed FEEDS[3] = {
  {"BBC World", "https://feeds.bbci.co.uk/news/world/rss.xml", RGB565(187, 25, 25)},
  {"BBC Tech",  "https://feeds.bbci.co.uk/news/technology/rss.xml", RGB565(187, 25, 25)},
  {"ANSA",      "https://www.ansa.it/sito/ansait_rss.xml",     RGB565(0, 90, 170)},
};

// Time zones. The chosen zone also selects the weather location (lat/lon).
struct Zone { const char* name; const char* tz; float lat; float lon; };
const Zone ZONES[] = {
  {"Milan",       "CET-1CEST,M3.5.0,M10.5.0/3",   45.4642,   9.1900},
  {"Rome",        "CET-1CEST,M3.5.0,M10.5.0/3",   41.9028,  12.4964},
  {"London",      "GMT0BST,M3.5.0/1,M10.5.0",     51.5072,  -0.1276},
  {"Berlin",      "CET-1CEST,M3.5.0,M10.5.0/3",   52.5200,  13.4050},
  {"Athens",      "EET-2EEST,M3.5.0/3,M10.5.0/4", 37.9838,  23.7275},
  {"Moscow",      "MSK-3",                        55.7558,  37.6173},
  {"Dubai",       "<+04>-4",                      25.2048,  55.2708},
  {"Mumbai",      "IST-5:30",                     19.0760,  72.8777},
  {"Singapore",   "<+08>-8",                       1.3521, 103.8198},
  {"Tokyo",       "JST-9",                        35.6762, 139.6503},
  {"Sydney",      "AEST-10AEDT,M10.1.0,M4.1.0/3", -33.8688, 151.2093},
  {"Auckland",    "NZST-12NZDT,M9.5.0,M4.1.0/3",  -36.8485, 174.7633},
  {"Sao Paulo",   "<-03>3",                       -23.5505, -46.6333},
  {"New York",    "EST5EDT,M3.2.0,M11.1.0",       40.7128,  -74.0060},
  {"Chicago",     "CST6CDT,M3.2.0,M11.1.0",       41.8781,  -87.6298},
  {"Los Angeles", "PST8PDT,M3.2.0,M11.1.0",       34.0522, -118.2437},
};
#define ZONE_COUNT ((int)(sizeof(ZONES) / sizeof(ZONES[0])))

#define WX_INTERVAL_MS   (15UL * 60UL * 1000UL)
#define NEWS_INTERVAL_MS (10UL * 60UL * 1000UL)
#define MAX_ITEMS 12

// Auto-rotation of the main screens (clock -> weather -> news x3 -> clock ...)
#define AUTO_PAGE_MS     5000UL    // time spent on each screen
#define AUTO_RESUME_MS  15000UL    // idle time after a touch before rotation restarts

// Font used for headlines
#define NEWS_FONT F16
