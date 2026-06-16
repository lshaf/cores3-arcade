#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Reaction. Five rounds: wait for the screen to turn green, then tap as fast as
// you can. Points per round = max(0, 600 - reaction_ms); tapping before green
// scores 0 for that round. Score is the total (higher = faster).
class ReactionGame : public Game {
public:
  const char* title() const override { return "Reaction"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    g.fillTriangle(cx + r / 2, cy - r, cx - r / 2, cy + r / 5, cx + r / 8, cy + r / 5, color);
    g.fillTriangle(cx - r / 2, cy + r, cx + r / 2, cy - r / 5, cx - r / 8, cy - r / 5, color);
  }

protected:
  int playRound(uint16_t accent) override {
    const int ROUNDS = 5;
    int score = 0;

    for (int round = 1; round <= ROUNDS; round++) {
      // WAIT phase ---------------------------------------------------------
      M5.Display.fillScreen(COL_BG);
      drawHud(round, ROUNDS, score, accent);
      Ui::textCentered(M5.Display, "Wait for GREEN", SCREEN_W / 2, SCREEN_H / 2, COL_BAD, COL_BG, 2);

      uint32_t waitMs = 1200 + esp_random() % 1800;
      uint32_t t0 = millis();
      bool tooSoon = false;
      while (millis() - t0 < waitMs) {
        M5.update();
        if (M5.Touch.getDetail().wasPressed()) { tooSoon = true; break; }
        delay(4);
      }
      if (tooSoon) {
        Sound::error();
        M5.Display.fillScreen(COL_BG);
        drawHud(round, ROUNDS, score, accent);
        Ui::textCentered(M5.Display, "TOO SOON!", SCREEN_W / 2, SCREEN_H / 2, COL_BAD, COL_BG, 3);
        delayUpdate(1000);
        continue;
      }

      // GREEN phase --------------------------------------------------------
      M5.Display.fillScreen(COL_GOOD);
      Ui::textCentered(M5.Display, "TAP!", SCREEN_W / 2, SCREEN_H / 2, COL_BG, COL_GOOD, 6);
      uint32_t g0 = millis();
      uint32_t rt = 0;
      for (;;) {
        M5.update();
        if (M5.Touch.getDetail().wasPressed()) { rt = millis() - g0; break; }
        delay(2);
      }
      Sound::tap();
      int pts = 600 - (int)rt;
      if (pts < 0) pts = 0;
      score += pts;

      // RESULT -------------------------------------------------------------
      M5.Display.fillScreen(COL_BG);
      drawHud(round, ROUNDS, score, accent);
      char b[32];
      snprintf(b, sizeof(b), "%lu ms   +%d", (unsigned long)rt, pts);
      Ui::textCentered(M5.Display, b, SCREEN_W / 2, SCREEN_H / 2, COL_TEXT, COL_BG, 2);
      delayUpdate(1000);
    }
    return score;
  }

private:
  void drawHud(int round, int rounds, int score, uint16_t accent) {
    char b[24];
    snprintf(b, sizeof(b), "ROUND %d/%d", round, rounds);
    Ui::textLeft(M5.Display, b, 10, 16, accent, COL_BG, 2);
    snprintf(b, sizeof(b), "%d", score);
    Ui::textRight(M5.Display, b, SCREEN_W - 10, 16, COL_TEXT, COL_BG, 2);
  }
};
