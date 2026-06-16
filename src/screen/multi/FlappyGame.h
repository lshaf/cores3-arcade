#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Flappy. Tap to flap upward; gravity pulls you down. Thread the gaps between
// the scrolling pipes. Score = pipes passed. The whole playfield is drawn into
// an off-screen canvas and blitted once per frame, so it never flickers.
class FlappyGame : public Game {
public:
  const char* title() const override { return "Flappy"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    g.fillCircle(cx - 1, cy, r - 2, color);
    g.fillTriangle(cx + r - 5, cy - 3, cx + r + 1, cy, cx + r - 5, cy + 3, color);  // beak
  }

protected:
  int playRound(uint16_t accent) override {
    (void)accent;
    const int HUDH = 24;
    const int W = SCREEN_W, H = SCREEN_H - HUDH;          // canvas size
    const int BX = 64, R = 9;
    const int PW = 40, GAP = 80, SPACING = 150;
    const float G = 0.5f, JUMP = -6.2f, SPD = 2.6f;

    M5Canvas cv(&M5.Display);
    cv.setPsram(true);
    if (!cv.createSprite(W, H)) {
      M5.Display.fillScreen(COL_BG);
      Ui::textCentered(M5.Display, "out of memory", SCREEN_W / 2, SCREEN_H / 2, COL_BAD, COL_BG, 2);
      delayUpdate(1200);
      return 0;
    }

    struct Pipe { float x; int gap; bool passed; };
    Pipe pipes[6];
    int np = 0;
    pipes[np++] = { (float)(W + 20),           rndi(GAP / 2 + 16, H - GAP / 2 - 16), false };
    pipes[np++] = { (float)(W + 20 + SPACING), rndi(GAP / 2 + 16, H - GAP / 2 - 16), false };

    float by = H / 2.0f, vy = 0;
    int   score = 0;
    M5.Display.fillScreen(COL_BG);
    drawScore(score);

    for (;;) {
      M5.update();
      if (M5.Touch.getDetail().wasPressed()) { vy = JUMP; Sound::tap(); }

      vy += G; by += vy;
      for (int i = 0; i < np; i++) pipes[i].x -= SPD;

      float rightmost = -1000;
      for (int i = 0; i < np; i++) if (pipes[i].x > rightmost) rightmost = pipes[i].x;
      if (rightmost < W - SPACING && np < 6)
        pipes[np++] = { rightmost + SPACING, rndi(GAP / 2 + 16, H - GAP / 2 - 16), false };

      int k = 0;
      for (int i = 0; i < np; i++) if (pipes[i].x > -PW) pipes[k++] = pipes[i];
      np = k;

      bool dead = false;
      if (by + R >= H) { by = H - R; dead = true; }       // ground
      if (by - R < 0)  { by = R; vy = 0; }                // ceiling

      for (int i = 0; i < np; i++) {
        int gt = pipes[i].gap - GAP / 2, gb = pipes[i].gap + GAP / 2;
        if (BX + R > pipes[i].x && BX - R < pipes[i].x + PW && (by - R < gt || by + R > gb))
          dead = true;
        if (!pipes[i].passed && pipes[i].x + PW < BX) {
          pipes[i].passed = true; score++; Sound::note(1200, 40); drawScore(score);
        }
      }

      cv.fillScreen(COL_BG);
      for (int i = 0; i < np; i++) {
        int gt = pipes[i].gap - GAP / 2, gb = pipes[i].gap + GAP / 2;
        cv.fillRect((int)pipes[i].x, 0,  PW, gt,     COL_GOOD);
        cv.fillRect((int)pipes[i].x, gb, PW, H - gb, COL_GOOD);
      }
      cv.fillCircle(BX, (int)by, R, COL_WARN);
      cv.pushSprite(0, HUDH);

      if (dead) { Sound::error(); delayUpdate(650); break; }
      delay(6);
    }
    return score;
  }

private:
  static int rndi(int lo, int hi) { return lo + (int)(esp_random() % (uint32_t)(hi - lo)); }

  void drawScore(int s) {
    M5.Display.fillRect(0, 4, 200, 18, COL_BG);
    char b[16];
    snprintf(b, sizeof(b), "SCORE  %d", s);
    Ui::textLeft(M5.Display, b, 10, 13, COL_TEXT, COL_BG, 2);
  }
};
