#pragma once
#include <M5Unified.h>
#include <cmath>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Breakout — single-player only (endless, so no pass-and-play). Tilt the CoreS3 to
// slide the paddle, bounce the ball, smash the bricks. Clear the wall and a fresh,
// faster one drops in. Miss the ball and it's over. Score = bricks broken, kept on
// the leaderboard. Whole frame renders to an off-screen canvas — no flicker.
class BreakoutGame : public Game {
public:
  BreakoutGame() { _single = true; }

  const char* title() const override { return "Breakout"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    int bw = (2 * r) / 3;
    g.fillRect(cx - r,      cy - r, bw - 1, r / 2 - 1, rgb565(233, 100, 80));
    g.fillRect(cx - r + bw, cy - r, bw - 1, r / 2 - 1, rgb565(240, 200, 70));
    g.fillRect(cx - r + 2 * bw, cy - r, bw - 1, r / 2 - 1, rgb565(90, 220, 120));
    g.fillRect(cx - r / 2, cy + r - 3, r, 3, color);          // paddle
    g.fillCircle(cx, cy + 2, 2, COL_TEXT);                    // ball
  }

protected:
  int playRound(uint16_t accent) override {
    if (!M5.Imu.isEnabled()) {
      M5.Display.fillScreen(COL_BG);
      Ui::textCentered(M5.Display, "IMU not available", SCREEN_W / 2, SCREEN_H / 2, COL_BAD, COL_BG, 2);
      delayUpdate(1300);
      return 0;
    }
    M5Canvas cv(&M5.Display);
    cv.setPsram(true);
    if (!cv.createSprite(SCREEN_W, SCREEN_H)) {
      M5.Display.fillScreen(COL_BG);
      Ui::textCentered(M5.Display, "out of memory", SCREEN_W / 2, SCREEN_H / 2, COL_BAD, COL_BG, 2);
      delayUpdate(1200);
      return 0;
    }

    const int HUD = 24, PW = 58, PH = 8, PY = 224, BALLR = 4;
    const int BCOLS = 8, BROWS = 4, BW = SCREEN_W / BCOLS, BH = 16, BTOP = 36;
    bool brick[BROWS][BCOLS];
    for (int r = 0; r < BROWS; r++) for (int c = 0; c < BCOLS; c++) brick[r][c] = true;

    float px = (SCREEN_W - PW) / 2.0f, axf = 0;
    float bx = SCREEN_W / 2.0f, by = PY - 24, vbx = 2.4f, vby = -3.3f;
    int score = 0;

    M5.Display.fillScreen(COL_BG);
    for (;;) {
      M5.update();
      M5.Imu.update();
      float ax = 0, ay = 0, az = 0;
      M5.Imu.getAccel(&ax, &ay, &az);
      axf = axf * 0.8f + ax * 0.2f;
      px += -axf * 32.0f;                                     // tilt slides the paddle (snappy)
      if (px < 0) px = 0;
      if (px > SCREEN_W - PW) px = SCREEN_W - PW;

      float sp = sqrtf(vbx * vbx + vby * vby);
      int steps = (int)(sp / 2.5f) + 1;
      bool dead = false;
      for (int s = 0; s < steps && !dead; s++) {
        bx += vbx / steps; by += vby / steps;
        if (bx < BALLR)             { bx = BALLR;             vbx = -vbx; }
        if (bx > SCREEN_W - BALLR)   { bx = SCREEN_W - BALLR;  vbx = -vbx; }
        if (by < HUD + BALLR)        { by = HUD + BALLR;       vby = -vby; }
        if (vby > 0 && by >= PY - BALLR && by <= PY + PH && bx >= px - BALLR && bx <= px + PW + BALLR) {
          by = PY - BALLR; vby = -vby;
          vbx = ((bx - (px + PW / 2.0f)) / (PW / 2.0f)) * 3.4f;   // english from paddle hit
          Sound::tap();
        }
        if (by >= BTOP && by < BTOP + BROWS * BH) {
          int r = (int)((by - BTOP) / BH), c = (int)(bx / BW);
          if (r >= 0 && r < BROWS && c >= 0 && c < BCOLS && brick[r][c]) {
            brick[r][c] = false; score++; vby = -vby; Sound::note(680 + r * 90, 30);
          }
        }
        if (by > SCREEN_H + 8) dead = true;
      }
      if (dead) break;

      int alive = 0;
      for (int r = 0; r < BROWS; r++) for (int c = 0; c < BCOLS; c++) if (brick[r][c]) alive++;
      if (alive == 0) {                                        // wall cleared -> faster refill
        for (int r = 0; r < BROWS; r++) for (int c = 0; c < BCOLS; c++) brick[r][c] = true;
        vbx *= 1.12f; vby *= 1.12f; Sound::ok();
      }

      cv.fillScreen(COL_BG);
      char hb[24]; snprintf(hb, sizeof(hb), "SCORE  %d", score);
      Ui::textLeft(cv, hb, 10, 13, COL_TEXT, COL_BG, 2);
      for (int r = 0; r < BROWS; r++)
        for (int c = 0; c < BCOLS; c++)
          if (brick[r][c]) cv.fillRect(c * BW + 1, BTOP + r * BH + 1, BW - 2, BH - 2, brickColor(r));
      cv.fillRoundRect((int)px, PY, PW, PH, 3, accent);
      cv.fillCircle((int)bx, (int)by, BALLR, COL_TEXT);
      cv.pushSprite(0, 0);
      delay(7);
    }

    Sound::error();
    Ui::textCentered(M5.Display, "GAME OVER", SCREEN_W / 2, SCREEN_H / 2, COL_BAD, COL_CARD, 3);
    delayUpdate(1300);
    return score;
  }

private:
  static uint16_t brickColor(int row) {
    static const uint16_t pal[4] = {
      rgb565(233, 100, 80), rgb565(240, 165, 70), rgb565(240, 210, 70), rgb565(90, 220, 120) };
    return pal[row % 4];
  }
};
