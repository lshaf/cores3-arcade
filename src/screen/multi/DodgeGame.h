#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Dodge. Tilt the CoreS3 left/right (IMU) to slide your ship and dodge the
// falling blocks; they fall faster as your score climbs. One hit ends the round.
// Score = blocks dodged. Falls back to touch-drag without an IMU. The playfield
// is drawn into an off-screen canvas and blitted once per frame -> no flicker.
class DodgeGame : public Game {
public:
  const char* title() const override { return "Dodge"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    g.fillRect(cx - r + 2, cy - r, 6, 6, COL_BAD);                          // a falling block
    g.fillTriangle(cx - r, cy + r, cx + r, cy + r, cx, cy + r - 8, color);  // ship
  }

protected:
  int playRound(uint16_t accent) override {
    const int HUDH = 24;
    const int W = SCREEN_W, H = SCREEN_H - HUDH;
    const int SHW = 44, SHH = 12, BH = 18;

    M5Canvas cv(&M5.Display);
    cv.setPsram(true);
    if (!cv.createSprite(W, H)) {
      M5.Display.fillScreen(COL_BG);
      Ui::textCentered(M5.Display, "out of memory", SCREEN_W / 2, SCREEN_H / 2, COL_BAD, COL_BG, 2);
      delayUpdate(1200);
      return 0;
    }

    bool  useImu = M5.Imu.isEnabled();
    float axf = 0;
    float shipX = (W - SHW) / 2.0f;
    const int shipY = H - SHH - 4;

    struct Block { float x, y; int w; };
    Block blocks[10];
    int   nb = 0, score = 0;
    uint32_t spawnT = 0;

    M5.Display.fillScreen(COL_BG);
    drawScore(score);

    for (;;) {
      M5.update();

      // ship control: tilt (IMU) or drag (fallback)
      int target;
      if (useImu) {
        M5.Imu.update();
        float ax = 0, ay = 0, az = 0;
        M5.Imu.getAccel(&ax, &ay, &az); (void)ay; (void)az;
        axf = axf * 0.82f + ax * 0.18f;
        target = (int)((W - SHW) / 2.0f - axf * 240.0f);
      } else {
        auto t = M5.Touch.getDetail();
        target = (int)shipX;
        if (t.isPressed()) target = t.x - SHW / 2;
      }
      if (target < 0) target = 0;
      if (target > W - SHW) target = W - SHW;
      shipX += (target - shipX) * 0.5f;

      float spd = 2.0f + score * 0.12f;
      if (spd > 6.5f) spd = 6.5f;

      if (millis() - spawnT > 680 && nb < 10) {
        spawnT = millis();
        int w = rndi(24, 52);
        blocks[nb++] = { (float)rndi(0, W - w), -(float)BH, w };
      }

      bool dead = false;
      int k = 0;
      for (int i = 0; i < nb; i++) {
        blocks[i].y += spd;
        bool hit = (blocks[i].y + BH >= shipY && blocks[i].y <= shipY + SHH &&
                    blocks[i].x + blocks[i].w > shipX && blocks[i].x < shipX + SHW);
        if (hit) dead = true;
        if (blocks[i].y > H) { score++; Sound::note(1000, 30); drawScore(score); }  // dodged
        else blocks[k++] = blocks[i];
      }
      nb = k;

      cv.fillScreen(COL_BG);
      for (int i = 0; i < nb; i++)
        cv.fillRoundRect((int)blocks[i].x, (int)blocks[i].y, blocks[i].w, BH, 3, COL_BAD);
      cv.fillRoundRect((int)shipX, shipY, SHW, SHH, 3, accent);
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
