#pragma once
#include <M5Unified.h>
#include <cmath>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Shake — shake the CoreS3 as hard and fast as you can for 10 seconds. Scores the
// total "jerk" (frame-to-frame change in acceleration), so vigorous shaking wins.
class ShakeGame : public Game {
public:
  const char* title() const override { return "Shake"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    g.fillRoundRect(cx - r / 2, cy - r + 2, r, 2 * r - 4, 3, color);          // device
    g.drawLine(cx - r, cy - r / 2, cx - r / 2 - 2, cy - r / 2, color);        // motion
    g.drawLine(cx + r / 2 + 2, cy + r / 2, cx + r, cy + r / 2, color);
  }

protected:
  int playRound(uint16_t accent) override {
    if (!M5.Imu.isEnabled()) {
      M5.Display.fillScreen(COL_BG);
      Ui::textCentered(M5.Display, "IMU not available", SCREEN_W / 2, SCREEN_H / 2, COL_BAD, COL_BG, 2);
      delayUpdate(1300);
      return 0;
    }

    const int MX = SCREEN_W / 2 - 34, MY = 56, MW = 68, MH = 150;
    float energy = 0, disp = 0, pax = 0, pay = 0, paz = 0;
    bool have = false;

    M5.Display.fillScreen(COL_BG);
    Ui::textCentered(M5.Display, "SHAKE!", SCREEN_W / 2, 30, accent, COL_BG, 3);
    M5.Display.drawRect(MX, MY, MW, MH, COL_TEXT_DIM);

    const uint32_t DUR = 10000;
    uint32_t start = millis(), lastUi = 0;
    for (;;) {
      M5.update();
      M5.Imu.update();
      uint32_t el = millis() - start;
      if (el >= DUR) break;

      float ax = 0, ay = 0, az = 0;
      M5.Imu.getAccel(&ax, &ay, &az);
      float jerk = 0;
      if (have) {
        float dx = ax - pax, dy = ay - pay, dz = az - paz;
        jerk = sqrtf(dx * dx + dy * dy + dz * dz);
      }
      pax = ax; pay = ay; paz = az; have = true;

      energy += jerk;
      disp = disp * 0.6f + jerk * 0.4f;

      if (millis() - lastUi > 40) {
        drawMeter(MX, MY, MW, MH, disp / 1.2f);
        drawScore((int)energy);
        drawTimeBar(1.0f - (float)el / DUR, accent);
        lastUi = millis();
      }
    }

    Sound::ok();
    return (int)energy;
  }

private:
  void drawMeter(int x, int y, int w, int h, float frac) {
    if (frac < 0) frac = 0;
    if (frac > 1) frac = 1;
    int fh = (int)((h - 4) * frac);
    uint16_t c = (frac > 0.8f) ? COL_BAD : (frac > 0.5f) ? COL_WARN : COL_GOOD;
    M5.Display.fillRect(x + 2, y + 2, w - 4, (h - 4) - fh, COL_BG);
    if (fh > 0) M5.Display.fillRect(x + 2, y + h - 2 - fh, w - 4, fh, c);
  }

  void drawScore(int s) {
    M5.Display.fillRect(0, 214, SCREEN_W, 22, COL_BG);
    char b[24];
    snprintf(b, sizeof(b), "SCORE  %d", s);
    Ui::textCentered(M5.Display, b, SCREEN_W / 2, 224, COL_TEXT, COL_BG, 2);
  }

  void drawTimeBar(float frac, uint16_t col) {
    if (frac < 0) frac = 0;
    M5.Display.fillRect(0, 0, SCREEN_W, 4, COL_CARD);
    M5.Display.fillRect(0, 0, (int)(SCREEN_W * frac), 4, col);
  }
};
