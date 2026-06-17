#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Tilt Catch (multiplayer base). Tilt the CoreS3 to slide the basket; catch the
// falling drops and dodge the bombs. As many as you can in 20s. Score = good
// drops caught (a bomb costs you). Both modes; the single variant sets single.
class TiltCatchGame : public Game {
public:
  const char* title() const override { return "Tilt Catch"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    g.fillTriangle(cx - r, cy, cx + r, cy, cx, cy + r, color);   // basket
    g.fillCircle(cx, cy - r + 3, 3, COL_GOOD);                   // a drop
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

    const uint32_t DURATION = 20000;
    const int BW = 58, BH = 12, BY = 206, DR = 9, MAXD = 6;
    float dropx[MAXD], dropy[MAXD]; int dtype[MAXD]; bool live[MAXD];
    for (int i = 0; i < MAXD; i++) live[i] = false;

    float bx = (SCREEN_W - BW) / 2.0f, axf = 0, speed = 3.0f, spawn = 30;
    int score = 0;

    M5.Display.fillScreen(COL_BG);
    uint32_t start = millis();
    for (;;) {
      M5.update();
      M5.Imu.update();
      uint32_t el = millis() - start;
      if (el >= DURATION) break;

      float ax = 0, ay = 0, az = 0;
      M5.Imu.getAccel(&ax, &ay, &az);
      axf = axf * 0.8f + ax * 0.2f;
      bx += -axf * 30.0f;
      if (bx < 0) bx = 0;
      if (bx > SCREEN_W - BW) bx = SCREEN_W - BW;

      spawn -= 1;
      if (spawn <= 0) {
        for (int i = 0; i < MAXD; i++) if (!live[i]) { live[i] = true; dropx[i] = DR + esp_random() % (SCREEN_W - 2 * DR); dropy[i] = 30; dtype[i] = (esp_random() % 5 == 0) ? 1 : 0; break; }
        spawn = 22 + esp_random() % 26;
        if (speed < 6.5f) speed += 0.05f;
      }
      for (int i = 0; i < MAXD; i++) if (live[i]) {
        dropy[i] += speed;
        if (dropy[i] + DR >= BY && dropy[i] < BY + BH + 6 && dropx[i] > bx - 2 && dropx[i] < bx + BW + 2) {
          live[i] = false;
          if (dtype[i] == 0) { score++; Sound::note(950, 25); }
          else { score = score > 2 ? score - 2 : 0; Sound::error(); }
        } else if (dropy[i] > SCREEN_H + DR) {
          live[i] = false;
        }
      }

      cv.fillScreen(COL_BG);
      cv.fillRect(0, 0, SCREEN_W, 6, COL_CARD);                        // HUD drawn INTO the canvas
      cv.fillRect(0, 0, (int)(SCREEN_W * (1.0f - (float)el / DURATION)), 6, accent);
      char hb[24]; snprintf(hb, sizeof(hb), "SCORE  %d", score);
      Ui::textLeft(cv, hb, 10, 21, COL_TEXT, COL_BG, 2);
      for (int i = 0; i < MAXD; i++) if (live[i]) {
        if (dtype[i] == 0) cv.fillCircle((int)dropx[i], (int)dropy[i], DR, COL_GOOD);
        else { cv.fillCircle((int)dropx[i], (int)dropy[i], DR, COL_BAD); cv.fillRect((int)dropx[i] - 1, (int)dropy[i] - DR - 3, 2, 4, COL_WARN); }
      }
      cv.fillRoundRect((int)bx, BY, BW, BH, 4, accent);
      cv.fillRect((int)bx, BY - 5, 4, 5, accent);
      cv.fillRect((int)bx + BW - 4, BY - 5, 4, 5, accent);
      cv.pushSprite(0, 0);
      delay(8);
    }
    return score;
  }
};
