#pragma once
#include <M5Unified.h>
#include <cmath>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Steady Hand (multiplayer base). Hold the CoreS3 perfectly still — the bubble
// drifts when you tilt; keep it inside the ring. Score = frames spent on target
// over 15s. Short session, so it plays in both modes. The single variant just
// sets the single attribute.
class SteadyGame : public Game {
public:
  const char* title() const override { return "Steady Hand"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    g.drawCircle(cx, cy, r, color);
    g.drawCircle(cx, cy, r / 2, COL_TEXT_DIM);
    g.fillCircle(cx, cy, 3, COL_GOOD);
  }

protected:
  int playRound(uint16_t accent) override {
    if (!M5.Imu.isEnabled()) {
      M5.Display.fillScreen(COL_BG);
      Ui::textCentered(M5.Display, "IMU not available", SCREEN_W / 2, SCREEN_H / 2, COL_BAD, COL_BG, 2);
      delayUpdate(1300);
      return 0;
    }
    const uint32_t DURATION = 15000;
    const int CX = SCREEN_W / 2, CY = 132, TR = 46;
    float bx = 0, by = 0;
    int score = 0, obx = CX, oby = CY;

    M5.Display.fillScreen(COL_BG);
    drawScore(score);
    drawTimeBar(1.0f, accent);
    Ui::textCentered(M5.Display, "keep the bubble centred", SCREEN_W / 2, 42, COL_TEXT_DIM, COL_BG, 1);

    uint32_t start = millis(), lastUi = 0;
    for (;;) {
      M5.update();
      M5.Imu.update();
      uint32_t el = millis() - start;
      if (el >= DURATION) break;

      float ax = 0, ay = 0, az = 0;
      M5.Imu.getAccel(&ax, &ay, &az);
      bx += -ax * 6.0f; by += ay * 6.0f;          // tilt pushes the bubble out
      bx *= 0.88f; by *= 0.88f;                    // and it eases back to centre
      if (bx < -92) bx = -92; if (bx > 92) bx = 92;
      if (by < -70) by = -70; if (by > 70) by = 70;

      int px = CX + (int)bx, py = CY + (int)by;
      bool on = sqrtf(bx * bx + by * by) < TR - 8;
      if (on) score++;

      M5.Display.fillCircle(obx, oby, 9, COL_BG);   // erase, redraw ring, draw bubble
      M5.Display.drawCircle(CX, CY, TR, on ? COL_GOOD : COL_CARD);
      M5.Display.fillCircle(px, py, 8, on ? COL_GOOD : accent);
      obx = px; oby = py;

      if (millis() - lastUi > 120) { drawScore(score); drawTimeBar(1.0f - (float)el / DURATION, accent); lastUi = millis(); }
      delay(12);
    }
    return score;
  }

private:
  void drawScore(int s) {
    M5.Display.fillRect(0, 9, 170, 24, COL_BG);
    char b[24]; snprintf(b, sizeof(b), "STEADY  %d", s);
    Ui::textLeft(M5.Display, b, 10, 21, COL_TEXT, COL_BG, 2);
  }
  void drawTimeBar(float f, uint16_t c) {
    if (f < 0) f = 0; if (f > 1) f = 1;
    M5.Display.fillRect(0, 0, SCREEN_W, 6, COL_CARD);
    M5.Display.fillRect(0, 0, (int)(SCREEN_W * f), 6, c);
  }
};
