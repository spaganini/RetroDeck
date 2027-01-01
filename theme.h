#pragma once
// Themes, selectable in Settings
enum { TH_AMIGA, TH_ZX, TH_GREEN, TH_AMBER, TH_C64, TH_COUNT };
struct Theme {
  const char* name;
  uint16_t bg, fg, dim, acc, line, btn, hdr, bar, bartxt, good, bad;
};
static const Theme THEMES[TH_COUNT] = {
  {"Amiga", RGB565(0,85,170), RGB565(255,255,255), RGB565(190,215,245), RGB565(255,136,0),
   RGB565(120,170,225), RGB565(0,0,34), RGB565(0,0,34), RGB565(255,255,255), RGB565(0,85,170),
   RGB565(0,110,50), RGB565(170,40,30)},
  {"ZX Spectrum", RGB565(0,0,0), RGB565(255,255,255), RGB565(0,215,215), RGB565(255,255,0),
   RGB565(70,70,70), RGB565(0,0,170), RGB565(0,0,90), RGB565(0,0,0), RGB565(255,255,255),
   RGB565(0,150,0), RGB565(200,0,0)},
  {"Terminal Green", RGB565(0,0,0), RGB565(80,255,110), RGB565(45,170,75), RGB565(190,255,200),
   RGB565(20,80,35), RGB565(8,45,18), RGB565(6,32,14), RGB565(60,200,85), RGB565(0,0,0),
   RGB565(20,110,45), RGB565(130,45,30)},
  {"Terminal Amber", RGB565(0,0,0), RGB565(255,180,30), RGB565(175,120,15), RGB565(255,225,140),
   RGB565(90,60,0), RGB565(52,34,0), RGB565(36,24,0), RGB565(215,148,15), RGB565(0,0,0),
   RGB565(110,80,0), RGB565(140,45,20)},
  {"Commodore 64", RGB565(62,49,162), RGB565(175,167,255), RGB565(145,135,225), RGB565(255,255,255),
   RGB565(124,112,218), RGB565(40,30,115), RGB565(40,30,115), RGB565(124,112,218), RGB565(40,30,115),
   RGB565(50,130,60), RGB565(150,55,55)},
};
int themeIdx = TH_AMIGA;

#define C_BG     (THEMES[themeIdx].bg)
#define C_FG     (THEMES[themeIdx].fg)
#define C_DIM    (THEMES[themeIdx].dim)
#define C_ACC    (THEMES[themeIdx].acc)
#define C_LINE   (THEMES[themeIdx].line)
#define C_BTN    (THEMES[themeIdx].btn)
#define C_HDR    (THEMES[themeIdx].hdr)
#define C_BAR    (THEMES[themeIdx].bar)
#define C_BARTXT (THEMES[themeIdx].bartxt)
#define C_GOOD   (THEMES[themeIdx].good)
#define C_BAD    (THEMES[themeIdx].bad)
