#pragma once
// full-screen QR code: black on white
void drawQr() {
  tft.fillScreen(TFT_WHITE);
  tft.qrcode(qrUrl.c_str(), 56, 16, 208, 3);
}

// if (y) falls on a headline, show the QR code of its link
void tapHeadline(int f, int y) {
  if (y < 27) return;
  int row = 0;
  while (row < newsShown[f] && y >= rowBottom[row]) row++;
  if (row >= newsShown[f]) return;
  int i = newsFirst[f] + row;
  LOCK();
  qrUrl = i < news[f].count ? news[f].links[i] : String();
  UNLOCK();
  if (qrUrl.length() == 0) return;
  overlay = OV_QR;
  qrShownAt = millis();
  drawQr();
}

void drawNewsPage(int f) {
  paintScreen();
  char info[24] = "";
  int first = 0, shown = 0, count = 0;

  newsShown[f] = 0;
  LOCK();
  News& n = news[f];
  tft.setFont(NEWS_FONT);
  textCol(C_FG);
  if (n.count == 0) {
    tft.setTextDatum(MC);
    String msg = WiFi.status() != WL_CONNECTED ? "Waiting for WiFi..."
               : n.failed ? "Feed unavailable - tap title" : "Loading headlines...";
    tft.drawString(msg, 152, 120);
  } else {
    if (newsFirst[f] >= n.count) newsFirst[f] = 0;
    first = newsFirst[f];
    count = n.count;
    int y = 27;
    tft.setTextDatum(TL);
    for (int i = first; i < count; i++) {
      int h = wrapText(n.items[i], 8, y, 290, 3, false);
      if (y + h > 223 && shown > 0) break;
      wrapText(n.items[i], 8, y, 290, 3, true);
      y += h + 3;
      if (y < 220) tft.drawFastHLine(8, y, 288, C_LINE);
      y += 4;
      rowBottom[shown] = y;
      shown++;
    }
    newsShown[f] = max(1, shown);
    snprintf(info, sizeof(info), "%d-%d/%d", first + 1, first + shown, count);
  }
  UNLOCK();
  drawWindow(FEEDS[f].name, info, first, shown, count);
  drawDots();
}

bool fetchFeed(int f) {
  WiFiClientSecure client;
  client.setInsecure();                 // no certificate pinning (see notes)
  HTTPClient http;
  http.useHTTP10(true);                 // avoids chunked encoding -> simple streaming
  http.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
  http.setTimeout(8000);
  http.setUserAgent("Mozilla/5.0 (ESP32-S3 clock)");
  if (!http.begin(client, FEEDS[f].url)) return false;
  int code = http.GET();
  if (code != 200) { http.end(); LOCK(); news[f].failed = true; UNLOCK(); return false; }

  WiFiClient* s = http.getStreamPtr();
  s->setTimeout(3000);
  String tmp[MAX_ITEMS], tmpLink[MAX_ITEMS];
  String title, link;                       // of the item being read
  int n = 0;
  bool inItem = false;
  uint32_t deadline = millis() + 20000;
  while (n < MAX_ITEMS && millis() < deadline && (http.connected() || s->available())) {
    s->readStringUntil('<');                  // discard text before the next tag
    String tag = s->readStringUntil('>');
    if (tagIs(tag, "item")) { inItem = true; title = ""; link = ""; }
    else if (tagIs(tag, "/item")) {
      inItem = false;
      if (title.length() > 3) { tmp[n] = title; tmpLink[n] = link; n++; }
    }
    else if (inItem && tagIs(tag, "link")) {
      String u = s->readStringUntil('<');
      u.trim();
      if (u.length() == 0) {                  // <![CDATA[ ... ]]>
        String c = s->readStringUntil('>');
        if (c.startsWith("![CDATA[")) u = c.substring(8, c.length() >= 10 ? c.length() - 2 : 8);
      }
      u.replace("&amp;", "&");
      u.trim();
      if (u.startsWith("http") && u.length() <= 500) link = u;
    }
    else if (inItem && tagIs(tag, "title")) {
      String t = s->readStringUntil('<');
      if (t.length() == 0) {                  // <![CDATA[ ... ]]>
        String c = s->readStringUntil('>');
        if (c.startsWith("![CDATA[")) t = c.substring(8, c.length() >= 10 ? c.length() - 2 : 8);
      }
      t = cleanText(t);
      title = t.substring(0, 220);
    }
  }
  http.end();

  LOCK();
  if (n > 0) {
    for (int i = 0; i < n; i++) { news[f].items[i] = tmp[i]; news[f].links[i] = tmpLink[i]; }
    news[f].count = n;
    if (newsFirst[f] >= n) newsFirst[f] = 0;
  }
  news[f].failed = (n == 0);
  UNLOCK();
  return n > 0;
}
