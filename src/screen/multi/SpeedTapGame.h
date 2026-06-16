#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Speed Tap (multiplayer base). A target keeps popping up at random spots — tap
// it as many times as you can before the 15s timer runs out. Same rules for
// both players, so the hand-off comparison is fair.
//
// The single-player variant lives in screen/single/SpeedTapGame.h and only sets
// the single attribute; all gameplay below is shared.
class SpeedTapGame : public Game {
public:
  const char* title() const override { return "Speed Tap"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    g.fillCircle(cx, cy, r, color);
    g.fillCircle(cx, cy, r * 2 / 3, COL_CARD);
    g.fillCircle(cx, cy, r / 3, color);
  }

protected:
  int playRound(uint16_t accent) override {
    const uint32_t DURATION = 15000;  // ms per round
    const int R   = 24;               // target radius
    const int TOP = 40;               // playfield starts below the HUD

    int score = 0;
    int tx = rnd(R + 6, SCREEN_W - R - 6);
    int ty = rnd(TOP + R, SCREEN_H - R - 6);

    M5.Display.fillScreen(COL_BG);
    drawScore(score);
    drawTimeBar(1.0f, accent);
    drawTarget(tx, ty, R, accent);

    uint32_t start  = millis();
    uint32_t lastUi = 0;
    for (;;) {
      M5.update();
      uint32_t el = millis() - start;
      if (el >= DURATION) break;

      auto t = M5.Touch.getDetail();
      if (t.wasPressed()) {
        int dx = t.x - tx, dy = t.y - ty;
        if (dx * dx + dy * dy <= R * R) {          // hit
          score++;
          Sound::tap();
          M5.Display.fillCircle(tx, ty, R + 1, COL_BG);
          tx = rnd(R + 6, SCREEN_W - R - 6);
          ty = rnd(TOP + R, SCREEN_H - R - 6);
          drawTarget(tx, ty, R, accent);
          drawScore(score);
        }
      }
      if (millis() - lastUi > 50) {
        drawTimeBar(1.0f - (float)el / DURATION, accent);
        lastUi = millis();
      }
      delay(5);
    }
    return score;
  }

private:
  static int rnd(int lo, int hi) { return lo + (int)(esp_random() % (uint32_t)(hi - lo)); }

  void drawTarget(int x, int y, int r, uint16_t col) {
    M5.Display.fillCircle(x, y, r, col);
    M5.Display.fillCircle(x, y, r - 6, COL_BG);
    M5.Display.fillCircle(x, y, r - 12, col);
  }

  void drawScore(int s) {
    M5.Display.fillRect(0, 9, 160, 24, COL_BG);
    char b[24];
    snprintf(b, sizeof(b), "SCORE  %d", s);
    Ui::textLeft(M5.Display, b, 10, 21, COL_TEXT, COL_BG, 2);
  }

  void drawTimeBar(float frac, uint16_t col) {
    if (frac < 0) frac = 0;
    if (frac > 1) frac = 1;
    M5.Display.fillRect(0, 0, SCREEN_W, 6, COL_CARD);
    M5.Display.fillRect(0, 0, (int)(SCREEN_W * frac), 6, col);
  }
};
