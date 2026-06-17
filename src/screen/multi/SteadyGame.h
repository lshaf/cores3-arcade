#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Steady Hand (multiplayer base). A green bar slides back and forth on its own
// (with sudden direction changes); tilt the CoreS3 to steer the blue strip and
// keep it inside the green. Score ticks up for every moment you stay on it over
// 20s. Short session, so it plays in both modes; the single variant sets single.
class SteadyGame : public Game {
public:
  const char* title() const override { return "Steady Hand"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    g.drawRoundRect(cx - r, cy - 5, 2 * r, 10, 3, color);
    g.fillRect(cx - 5, cy - 5, 14, 10, COL_GOOD);          // green bar
    g.fillRect(cx - 2, cy - 8, 4, 16, COL_ACCENT);         // blue strip inside it
  }

protected:
  int playRound(uint16_t accent) override {
    if (!M5.Imu.isEnabled()) {
      M5.Display.fillScreen(COL_BG);
      Ui::textCentered(M5.Display, "IMU not available", SCREEN_W / 2, SCREEN_H / 2, COL_BAD, COL_BG, 2);
      delayUpdate(1300);
      return 0;
    }
    const uint32_t DURATION = 20000;
    const int TX = 18, TW = SCREEN_W - 36, TY = 128, TH = 26;
    const int BANDY = TY - 16, BANDH = 58, GW = 52;

    M5Canvas band(&M5.Display);
    band.setPsram(true);
    bool haveBand = band.createSprite(SCREEN_W, BANDH);

    float gx = TX + (TW - GW) / 2.0f, gv = (esp_random() % 2 ? 3.2f : -3.2f);
    float bx = TX + TW / 2.0f, axf = 0;
    int score = 0;

    M5.Display.fillScreen(COL_BG);
    drawScore(score);
    drawTimeBar(1.0f, accent);
    Ui::textCentered(M5.Display, "tilt to keep the strip in the green", SCREEN_W / 2, 70, COL_TEXT_DIM, COL_BG, 1);

    uint32_t start = millis(), lastUi = 0, lastDir = millis();
    for (;;) {
      M5.update();
      M5.Imu.update();
      uint32_t el = millis() - start;
      if (el >= DURATION) break;

      gx += gv;                                            // the green bar drifts on its own
      if (gx < TX)            { gx = TX;            gv = -gv; }
      if (gx + GW > TX + TW)  { gx = TX + TW - GW;  gv = -gv; }
      if (millis() - lastDir > 850) {                      // sudden change to keep you chasing
        lastDir = millis();
        gv = (gv > 0 ? -1.0f : 1.0f) * (2.6f + (esp_random() % 22) / 10.0f);
      }

      float ax = 0, ay = 0, az = 0;
      M5.Imu.getAccel(&ax, &ay, &az);
      axf = axf * 0.8f + ax * 0.2f;
      bx += -axf * 28.0f;                                  // tilt steers the strip
      if (bx < TX + 3) bx = TX + 3;
      if (bx > TX + TW - 3) bx = TX + TW - 3;

      bool on = bx >= gx && bx <= gx + GW;
      if (on) score++;

      if (haveBand) {
        band.fillScreen(COL_BG);
        band.fillRoundRect(TX, TY - BANDY, TW, TH, 6, COL_CARD);
        band.fillRoundRect((int)gx, TY - BANDY, GW, TH, 6, COL_GOOD);
        band.fillRect((int)bx - 3, TY - BANDY - 8, 6, TH + 16, on ? COL_TEXT : COL_ACCENT);
        band.pushSprite(0, BANDY);
      }
      if (millis() - lastUi > 120) { drawScore(score); drawTimeBar(1.0f - (float)el / DURATION, accent); lastUi = millis(); }
      delay(10);
    }
    return score;
  }

private:
  void drawScore(int s) {
    M5.Display.fillRect(0, 9, 170, 24, COL_BG);
    char b[24]; snprintf(b, sizeof(b), "SCORE  %d", s);
    Ui::textLeft(M5.Display, b, 10, 21, COL_TEXT, COL_BG, 2);
  }
  void drawTimeBar(float f, uint16_t c) {
    if (f < 0) f = 0; if (f > 1) f = 1;
    M5.Display.fillRect(0, 0, SCREEN_W, 6, COL_CARD);
    M5.Display.fillRect(0, 0, (int)(SCREEN_W * f), 6, c);
  }
};
