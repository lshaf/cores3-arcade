#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Tilt. Physically tilt the CoreS3 (BMI270 accelerometer) to roll the ball into
// the glowing targets. Grab as many as you can in 30 seconds. Score = targets
// collected (higher is better).
class TiltGame : public Game {
public:
  const char* title() const override { return "Tilt"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    g.drawRoundRect(cx - r, cy - r, 2 * r, 2 * r, 4, color);
    g.fillCircle(cx + r / 3, cy - r / 3, 4, color);
  }

protected:
  int playRound(uint16_t accent) override {
    if (!M5.Imu.isEnabled()) {
      M5.Display.fillScreen(COL_BG);
      Ui::textCentered(M5.Display, "IMU not available", SCREEN_W / 2, SCREEN_H / 2, COL_BAD, COL_BG, 2);
      delayUpdate(1500);
      return 0;
    }

    const uint32_t DURATION = 30000;
    const int TOP = 30, R = 9, TR = 8;
    const int SH = 18, WTOP = TOP + SH;            // ball-sprite half-size; keep it below the HUD

    int   score = 0;
    float bx = SCREEN_W / 2.0f, by = (TOP + SCREEN_H) / 2.0f, vx = 0, vy = 0;
    int   obx = (int)bx, oby = (int)by;
    int   tx = rnd(R + 4, SCREEN_W - R - 4), ty = rnd(WTOP + R, SCREEN_H - R - 4);

    M5Canvas ball(&M5.Display);                    // small off-screen ball -> flicker-free
    bool sprOk = ball.createSprite(2 * SH, 2 * SH);

    M5.Display.fillScreen(COL_BG);
    drawScore(score);
    drawTimeBar(1.0f, accent);
    M5.Display.fillCircle(tx, ty, TR, COL_GOOD);
    M5.Display.fillCircle(obx, oby, R, COL_TEXT);

    uint32_t start = millis(), lastUi = 0;
    for (;;) {
      M5.update();
      M5.Imu.update();
      uint32_t el = millis() - start;
      if (el >= DURATION) break;

      float ax = 0, ay = 0, az = 0;
      M5.Imu.getAccel(&ax, &ay, &az);
      (void)az;
      // map board tilt to screen acceleration (landscape, rotation 1).
      // tilt left -> roll left (-x); tilt the top down -> roll up (-y).
      vx += -ax * 0.9f;
      vy +=  ay * 0.9f;
      vx *= 0.90f; vy *= 0.90f;                       // friction
      if (vx > 6) vx = 6; if (vx < -6) vx = -6;
      if (vy > 6) vy = 6; if (vy < -6) vy = -6;

      bx += vx; by += vy;
      if (bx < R)            { bx = R;            vx = -vx * 0.5f; }
      if (bx > SCREEN_W - R) { bx = SCREEN_W - R; vx = -vx * 0.5f; }
      if (by < WTOP)         { by = WTOP;         vy = -vy * 0.5f; }
      if (by > SCREEN_H - R) { by = SCREEN_H - R; vy = -vy * 0.5f; }

      float dx = bx - tx, dy = by - ty;
      if (dx * dx + dy * dy <= (R + TR) * (R + TR)) { // collected
        score++;
        Sound::note(880, 50);
        M5.Display.fillCircle(tx, ty, TR, COL_BG);    // remove eaten target
        tx = rnd(R + 4, SCREEN_W - R - 4);
        ty = rnd(WTOP + R, SCREEN_H - R - 4);
        M5.Display.fillCircle(tx, ty, TR, COL_GOOD);  // new target
        drawScore(score);
      }

      // Draw the ball via a small off-screen sprite: one blit per frame, so the
      // overlap between old and new position never flashes -> no flicker.
      int nbx = (int)bx, nby = (int)by;
      if (sprOk) {
        int sx = nbx - SH, sy = nby - SH;
        ball.fillScreen(COL_BG);
        ball.fillCircle(tx - sx, ty - sy, TR, COL_GOOD);   // target part inside the box
        ball.fillCircle(SH, SH, R, COL_TEXT);              // ball, centred
        ball.pushSprite(sx, sy);
      } else if (nbx != obx || nby != oby) {               // fallback (no sprite memory)
        M5.Display.fillCircle(obx, oby, R, COL_BG);
        M5.Display.fillCircle(tx, ty, TR, COL_GOOD);
        M5.Display.fillCircle(nbx, nby, R, COL_TEXT);
        obx = nbx; oby = nby;
      }

      if (millis() - lastUi > 50) { drawTimeBar(1.0f - (float)el / DURATION, accent); lastUi = millis(); }
      delay(12);
    }
    return score;
  }

private:
  static int rnd(int lo, int hi) { return lo + (int)(esp_random() % (uint32_t)(hi - lo)); }

  void drawScore(int s) {
    M5.Display.fillRect(0, 8, 200, 20, COL_BG);
    char b[24];
    snprintf(b, sizeof(b), "SCORE  %d", s);
    Ui::textLeft(M5.Display, b, 10, 18, COL_TEXT, COL_BG, 2);
  }

  void drawTimeBar(float frac, uint16_t col) {
    if (frac < 0) frac = 0;
    if (frac > 1) frac = 1;
    M5.Display.fillRect(0, 0, SCREEN_W, 6, COL_CARD);
    M5.Display.fillRect(0, 0, (int)(SCREEN_W * frac), 6, col);
  }
};
