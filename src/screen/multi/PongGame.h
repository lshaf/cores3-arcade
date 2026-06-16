#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Pong (solo rally). Tilt the CoreS3 left/right (IMU) to slide the paddle and
// keep the ball in play; every paddle hit scores a rally and speeds the ball up
// a touch. Miss and the round ends. Score = rallies (higher is better).
// Falls back to touch-drag if the IMU isn't available.
class PongGame : public Game {
public:
  const char* title() const override { return "Pong"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    g.fillRoundRect(cx - r, cy + r - 5, 2 * r, 5, 2, color);   // paddle
    g.fillCircle(cx + r / 3, cy - 2, 4, color);                // ball
  }

protected:
  int playRound(uint16_t accent) override {
    const int TOP  = 30;
    const int padW = 58, padH = 10, padY = SCREEN_H - 18;
    const int R    = 6;

    int   score = 0;
    int   padX  = (SCREEN_W - padW) / 2;
    float bx = SCREEN_W / 2.0f, by = TOP + 50;
    float vx = (esp_random() & 1) ? 2.0f : -2.0f, vy = 2.6f;
    int   obx = (int)bx, oby = (int)by;

    M5.Display.fillScreen(COL_BG);
    M5.Display.drawFastHLine(0, TOP, SCREEN_W, COL_CARD);
    drawScore(score);
    M5.Display.fillRect(padX, padY, padW, padH, accent);
    M5.Display.fillCircle(obx, oby, R, COL_TEXT);

    bool  useImu = M5.Imu.isEnabled();
    float axf = 0;                                  // low-pass filtered tilt
    for (;;) {
      M5.update();
      if (useImu) M5.Imu.update();

      // paddle: tilt left/right (IMU) or drag (fallback). Erase only the vacated
      // sliver so it never flickers.
      int nx = padX;
      if (useImu) {
        float ax = 0, ay = 0, az = 0;
        M5.Imu.getAccel(&ax, &ay, &az);
        (void)ay; (void)az;
        axf = axf * 0.82f + ax * 0.18f;            // low-pass: kill hand tremor / noise
        float center = (SCREEN_W - padW) / 2.0f;
        int target = (int)(center - axf * 240.0f); // tilt left -> paddle left
        if (target < 0) target = 0;
        if (target > SCREEN_W - padW) target = SCREEN_W - padW;
        nx = padX + (target - padX) / 2;           // ease toward target (extra smoothing)
      } else {
        auto t = M5.Touch.getDetail();
        if (t.isPressed()) nx = t.x - padW / 2;
      }
      if (nx < 0) nx = 0;
      if (nx > SCREEN_W - padW) nx = SCREEN_W - padW;
      if (nx != padX) {
        if (nx > padX) M5.Display.fillRect(padX, padY, nx - padX, padH, COL_BG);
        else           M5.Display.fillRect(nx + padW, padY, padX - nx, padH, COL_BG);
        padX = nx;
      }

      M5.Display.fillCircle(obx, oby, R, COL_BG);             // erase old ball

      bx += vx; by += vy;
      if (bx < R)            { bx = R;            vx = -vx; }
      if (bx > SCREEN_W - R) { bx = SCREEN_W - R; vx = -vx; }
      if (by < TOP + R)      { by = TOP + R;      vy = -vy; }

      if (vy > 0 && by + R >= padY && by + R <= padY + padH &&
          bx >= padX - R && bx <= padX + padW + R) {          // paddle hit
        by = padY - R;
        vy = -vy * 1.04f;
        if (vy < -5.5f) vy = -5.5f;
        float english = (bx - (padX + padW / 2.0f)) / (padW / 2.0f);   // -1..1
        vx += english * 1.2f;
        if (vx > 4.5f) vx = 4.5f;
        if (vx < -4.5f) vx = -4.5f;
        score++;
        Sound::tap();
        drawScore(score);
      }

      if (by > SCREEN_H + R) { Sound::error(); break; }       // miss -> game over

      M5.Display.fillRect(padX, padY, padW, padH, accent);    // (re)draw paddle + ball
      M5.Display.fillCircle((int)bx, (int)by, R, COL_TEXT);
      obx = (int)bx; oby = (int)by;

      delay(11);
    }
    return score;
  }

private:
  void drawScore(int s) {
    M5.Display.fillRect(0, 6, 200, 20, COL_BG);
    char b[24];
    snprintf(b, sizeof(b), "RALLIES  %d", s);
    Ui::textLeft(M5.Display, b, 10, 16, COL_TEXT, COL_BG, 2);
  }
};
