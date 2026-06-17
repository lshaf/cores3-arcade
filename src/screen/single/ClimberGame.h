#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Tilt Climber — single-player only (endless, so no pass-and-play). The hero hops
// by itself; tilt the CoreS3 left/right to steer onto the next platform. Climb as
// high as you can; fall off the bottom and it's over. Edges wrap around. Score =
// height climbed, kept on the leaderboard. Off-screen canvas — no flicker.
class ClimberGame : public Game {
public:
  ClimberGame() { _single = true; }

  const char* title() const override { return "Tilt Climber"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    g.fillRoundRect(cx - r, cy + r - 3, 2 * r, 4, 1, COL_GOOD);   // platform
    g.fillRoundRect(cx - r / 2, cy - r, r, 2 * r - 4, 3, color);  // hero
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

    const int PW = 22, PH = 18, PLW = 58, PLH = 10, NP = 7;
    const float G = 0.42f, JUMP = 9.4f;
    float plx[NP], ply[NP];
    for (int i = 0; i < NP; i++) {
      plx[i] = esp_random() % (SCREEN_W - PLW);
      ply[i] = SCREEN_H - 20 - i * 32;
    }
    float px = SCREEN_W / 2.0f - PW / 2.0f, py = ply[0] - PH, vy = -JUMP, axf = 0, climbed = 0;
    int score = 0;

    M5.Display.fillScreen(COL_BG);
    for (;;) {
      M5.update();
      M5.Imu.update();
      float ax = 0, ay = 0, az = 0;
      M5.Imu.getAccel(&ax, &ay, &az);
      axf = axf * 0.8f + ax * 0.2f;
      px += -axf * 24.0f;
      if (px < -PW)        px = SCREEN_W;                     // wrap around the edges
      if (px > SCREEN_W)   px = -PW;

      vy += G; py += vy;
      if (vy > 0) {                                          // falling: land on a platform
        for (int i = 0; i < NP; i++) {
          if (py + PH >= ply[i] && py + PH <= ply[i] + PLH + vy &&
              px + PW > plx[i] && px < plx[i] + PLW) {
            py = ply[i] - PH; vy = -JUMP; Sound::note(820, 22); break;
          }
        }
      }

      if (py < SCREEN_H / 2) {                               // camera follows up
        float dy = SCREEN_H / 2 - py;
        py = SCREEN_H / 2;
        climbed += dy;
        for (int i = 0; i < NP; i++) ply[i] += dy;
        for (int i = 0; i < NP; i++)
          if (ply[i] > SCREEN_H) {                           // recycle below -> above the top
            float top = SCREEN_H;
            for (int j = 0; j < NP; j++) if (ply[j] < top) top = ply[j];
            ply[i] = top - (24 + esp_random() % 22);
            plx[i] = esp_random() % (SCREEN_W - PLW);
          }
        score = (int)(climbed / 20);
      }
      if (py > SCREEN_H) break;                              // fell off the bottom

      cv.fillScreen(COL_BG);
      char hb[24]; snprintf(hb, sizeof(hb), "HEIGHT  %d", score);
      Ui::textLeft(cv, hb, 10, 13, COL_TEXT, COL_BG, 2);
      for (int i = 0; i < NP; i++) cv.fillRoundRect((int)plx[i], (int)ply[i], PLW, PLH, 3, COL_GOOD);
      cv.fillRoundRect((int)px, (int)py, PW, PH, 4, accent);
      cv.pushSprite(0, 0);
      delay(7);
    }

    Sound::error();
    Ui::textCentered(M5.Display, "GAME OVER", SCREEN_W / 2, SCREEN_H / 2, COL_BAD, COL_CARD, 3);
    delayUpdate(1300);
    return score;
  }
};
