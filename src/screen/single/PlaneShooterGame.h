#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include <cmath>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Sky Shooter — single-player only (endless). Tilt the CoreS3 to fly left/right,
// tap anywhere to shoot. Blast the descending invaders; let three slip past (or
// ram you) and it's over. Score = kills, kept on the leaderboard. Off-screen
// canvas, so it never flickers.
class PlaneShooterGame : public Game {
public:
  PlaneShooterGame() { _single = true; }

  const char* title() const override { return "Sky Shooter"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    g.fillTriangle(cx, cy - r, cx - r, cy + r, cx + r, cy + r, color);   // ship
    g.fillRect(cx - 1, cy - r - 4, 2, 4, COL_WARN);                      // shot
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

    const int HUD = 24, PY = 210, PHW = 13, MAXB = 8, MAXE = 6, BULR = 3, ER = 13;
    float px = SCREEN_W / 2.0f, axf = 0, espeed = 1.6f, espawn = 30;
    float bx[MAXB], by[MAXB], ex[MAXE], ey[MAXE];
    bool blive[MAXB], elive[MAXE];
    for (int i = 0; i < MAXB; i++) blive[i] = false;
    for (int i = 0; i < MAXE; i++) elive[i] = false;
    int score = 0, lives = 3;
    uint32_t lastShot = 0;

    M5.Display.fillScreen(COL_BG);
    for (;;) {
      M5.update();
      M5.Imu.update();
      float ax = 0, ay = 0, az = 0;
      M5.Imu.getAccel(&ax, &ay, &az);
      axf = axf * 0.8f + ax * 0.2f;
      px += -axf * 30.0f;
      if (px < PHW) px = PHW;
      if (px > SCREEN_W - PHW) px = SCREEN_W - PHW;

      if (M5.Touch.getDetail().wasPressed() && millis() - lastShot > 170) {
        for (int i = 0; i < MAXB; i++) if (!blive[i]) { blive[i] = true; bx[i] = px; by[i] = PY - 16; break; }
        lastShot = millis(); Sound::note(1500, 14);
      }
      for (int i = 0; i < MAXB; i++) if (blive[i]) { by[i] -= 8; if (by[i] < HUD) blive[i] = false; }

      espawn -= 1;
      if (espawn <= 0) {
        for (int i = 0; i < MAXE; i++) if (!elive[i]) { elive[i] = true; ex[i] = ER + esp_random() % (SCREEN_W - 2 * ER); ey[i] = HUD + ER; break; }
        espawn = 34 + esp_random() % 30;
        if (espeed < 4.6f) espeed += 0.06f;
      }

      bool over = false;
      for (int i = 0; i < MAXE; i++) if (elive[i]) {
        ey[i] += espeed;
        for (int j = 0; j < MAXB; j++) if (blive[j]) {
          float dx = bx[j] - ex[i], dy = by[j] - ey[i];
          if (dx * dx + dy * dy < (ER + BULR) * (ER + BULR)) { elive[i] = false; blive[j] = false; score++; Sound::note(700, 22); break; }
        }
        if (elive[i] && (ey[i] > SCREEN_H + ER || (ey[i] > PY - ER && fabsf(ex[i] - px) < ER + PHW))) {
          elive[i] = false; lives--; Sound::error();
          if (lives <= 0) over = true;
        }
      }
      if (over) break;

      cv.fillScreen(COL_BG);
      char hb[24]; snprintf(hb, sizeof(hb), "SCORE  %d", score);
      Ui::textLeft(cv, hb, 10, 13, COL_TEXT, COL_BG, 2);
      for (int i = 0; i < lives; i++) cv.fillCircle(SCREEN_W - 16 - i * 18, 12, 5, COL_BAD);
      for (int i = 0; i < MAXE; i++) if (elive[i]) {
        cv.fillCircle((int)ex[i], (int)ey[i], ER, COL_BAD);
        cv.fillCircle((int)ex[i], (int)ey[i], ER - 6, COL_WARN);
      }
      for (int i = 0; i < MAXB; i++) if (blive[i]) cv.fillRect((int)bx[i] - 1, (int)by[i] - 5, 3, 9, COL_ACCENT);
      cv.fillTriangle((int)px, PY - 16, (int)px - PHW, PY + 6, (int)px + PHW, PY + 6, accent);
      cv.pushSprite(0, 0);
      delay(8);
    }

    Sound::error();
    Ui::textCentered(M5.Display, "GAME OVER", SCREEN_W / 2, SCREEN_H / 2, COL_BAD, COL_CARD, 3);
    delayUpdate(1300);
    return score;
  }
};
