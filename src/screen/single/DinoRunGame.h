#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Dino Run — single-player only (endless). A runner sprints along the ground; tap
// anywhere to jump the cacti. It speeds up the longer you last. Score = cacti
// cleared, kept on the leaderboard. Off-screen canvas, so it never flickers.
class DinoRunGame : public Game {
public:
  DinoRunGame() { _single = true; }

  const char* title() const override { return "Dino Run"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    g.fillRect(cx - r, cy + r - 1, 2 * r, 2, COL_TEXT_DIM);        // ground
    g.fillRoundRect(cx - 4, cy - r + 3, 9, 2 * r - 4, 3, color);   // body
    g.fillRoundRect(cx + 3, cy - r, 8, 8, 2, color);              // head
  }

protected:
  int playRound(uint16_t accent) override {
    M5Canvas cv(&M5.Display);
    cv.setPsram(true);
    if (!cv.createSprite(SCREEN_W, SCREEN_H)) {
      M5.Display.fillScreen(COL_BG);
      Ui::textCentered(M5.Display, "out of memory", SCREEN_W / 2, SCREEN_H / 2, COL_BAD, COL_BG, 2);
      delayUpdate(1200);
      return 0;
    }

    const int GND = 200, RUNX = 46, DW = 22, DH = 26, OW = 16, MAXO = 4;
    const float G = 0.9f, JUMP = -13.0f;
    float dy = 0, vy = 0;
    bool grounded = true;
    float ox[MAXO]; int oh[MAXO]; bool active[MAXO];
    for (int i = 0; i < MAXO; i++) active[i] = false;
    float speed = 4.2f, spawn = 60;
    int score = 0;

    M5.Display.fillScreen(COL_BG);
    for (;;) {
      M5.update();
      if (M5.Touch.getDetail().wasPressed() && grounded) { vy = JUMP; grounded = false; Sound::note(900, 25); }

      vy += G; dy += vy;
      if (dy >= 0) { dy = 0; vy = 0; grounded = true; }
      int dyTop = GND - DH + (int)dy;

      spawn -= speed;
      if (spawn <= 0) {
        for (int i = 0; i < MAXO; i++)
          if (!active[i]) { active[i] = true; ox[i] = SCREEN_W + 10; oh[i] = 18 + esp_random() % 18; break; }
        spawn = 120 + esp_random() % 90;
      }

      bool dead = false;
      for (int i = 0; i < MAXO; i++) if (active[i]) {
        ox[i] -= speed;
        bool xover = ox[i] < RUNX + DW && ox[i] + OW > RUNX;
        if (xover && dy > -oh[i]) dead = true;                     // not jumped high enough
        if (ox[i] + OW < 0) { active[i] = false; score++; speed += 0.15f; if (speed > 11) speed = 11; }
      }
      if (dead) break;

      cv.fillScreen(COL_BG);
      char hb[24]; snprintf(hb, sizeof(hb), "SCORE  %d", score);
      Ui::textLeft(cv, hb, 10, 13, COL_TEXT, COL_BG, 2);
      cv.fillRect(0, GND, SCREEN_W, 2, COL_CARD_HI);
      for (int i = 0; i < MAXO; i++) if (active[i]) cv.fillRoundRect((int)ox[i], GND - oh[i], OW, oh[i], 3, COL_GOOD);
      cv.fillRoundRect(RUNX, dyTop, DW, DH, 5, accent);
      cv.fillCircle(RUNX + DW - 6, dyTop + 7, 2, COL_BG);
      cv.pushSprite(0, 0);
      delay(8);
    }

    Sound::error();
    Ui::textCentered(M5.Display, "GAME OVER", SCREEN_W / 2, SCREEN_H / 2, COL_BAD, COL_CARD, 3);
    delayUpdate(1300);
    return score;
  }
};
