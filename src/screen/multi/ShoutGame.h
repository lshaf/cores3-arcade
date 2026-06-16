#pragma once
#include <M5Unified.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "helper/MicIn.h"
#include "core/Game.h"

// Shout — how loud can you get? A VU meter tracks your voice for 10 seconds;
// score is the loudest peak you hit. (Mic, so the speaker is muted during play.)
class ShoutGame : public Game {
public:
  const char* title() const override { return "Shout"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    g.fillTriangle(cx - r, cy - r / 2, cx - r, cy + r / 2, cx - 2, cy, color);   // megaphone
    g.fillTriangle(cx - 2, cy - r + 2, cx - 2, cy + r - 2, cx + r, cy, color);
  }

protected:
  int playRound(uint16_t accent) override {
    MicIn mic;
    if (!mic.begin()) {
      M5.Display.fillScreen(COL_BG);
      Ui::textCentered(M5.Display, "mic not available", SCREEN_W / 2, SCREEN_H / 2, COL_BAD, COL_BG, 2);
      delayUpdate(1300);
      mic.end();
      return 0;
    }

    const float MAXL = 2500.0f;          // loudness mapped to a full meter (tune)
    float peak = 0, disp = 0;
    const int MX = SCREEN_W / 2 - 34, MY = 56, MW = 68, MH = 150;

    M5.Display.fillScreen(COL_BG);
    Ui::textCentered(M5.Display, "SHOUT!", SCREEN_W / 2, 30, accent, COL_BG, 3);
    M5.Display.drawRect(MX, MY, MW, MH, COL_TEXT_DIM);

    const uint32_t DUR = 10000;
    uint32_t start = millis(), lastUi = 0;
    for (;;) {
      M5.update();
      uint32_t el = millis() - start;
      if (el >= DUR) break;

      float l = mic.loudness();
      if (l > peak) peak = l;
      disp = disp * 0.5f + l * 0.5f;

      if (millis() - lastUi > 40) {
        drawMeter(MX, MY, MW, MH, disp / MAXL);
        drawPeak((int)peak);
        drawTimeBar(1.0f - (float)el / DUR, accent);
        lastUi = millis();
      }
    }

    mic.end();
    Sound::ok();
    return (int)peak;
  }

private:
  void drawMeter(int x, int y, int w, int h, float frac) {
    if (frac < 0) frac = 0;
    if (frac > 1) frac = 1;
    int fh = (int)((h - 4) * frac);
    uint16_t c = (frac > 0.8f) ? COL_BAD : (frac > 0.5f) ? COL_WARN : COL_GOOD;
    M5.Display.fillRect(x + 2, y + 2, w - 4, (h - 4) - fh, COL_BG);          // empty (top)
    if (fh > 0) M5.Display.fillRect(x + 2, y + h - 2 - fh, w - 4, fh, c);     // filled (bottom)
  }

  void drawPeak(int p) {
    M5.Display.fillRect(0, 214, SCREEN_W, 22, COL_BG);
    char b[24];
    snprintf(b, sizeof(b), "PEAK  %d", p);
    Ui::textCentered(M5.Display, b, SCREEN_W / 2, 224, COL_TEXT, COL_BG, 2);
  }

  void drawTimeBar(float frac, uint16_t col) {
    if (frac < 0) frac = 0;
    M5.Display.fillRect(0, 0, SCREEN_W, 4, COL_CARD);
    M5.Display.fillRect(0, 0, (int)(SCREEN_W * frac), 4, col);
  }
};
