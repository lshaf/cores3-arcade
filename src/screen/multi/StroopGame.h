#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Stroop (multiplayer base). A colour word is printed in a mismatched ink — tap
// the swatch matching the INK, not the word. As many as you can in 20s. Score =
// correct taps. Short session, so it plays in both modes.
class StroopGame : public Game {
public:
  const char* title() const override { return "Stroop"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    int bw = (2 * r) / 3;
    g.fillRect(cx - r,          cy - r, bw - 1, 2 * r, rgb565(240, 90, 90));
    g.fillRect(cx - r + bw,     cy - r, bw - 1, 2 * r, rgb565(90, 220, 120));
    g.fillRect(cx - r + 2 * bw, cy - r, bw - 1, 2 * r, rgb565(80, 150, 255));
  }

protected:
  int playRound(uint16_t accent) override {
    const uint32_t DURATION = 20000;
    static const uint16_t COLS[4]  = { rgb565(240, 90, 90), rgb565(90, 220, 120),
                                       rgb565(80, 150, 255), rgb565(240, 210, 70) };
    static const char*    NAMES[4] = { "RED", "GREEN", "BLUE", "YELLOW" };
    const int BW = 68, BH = 50, GAP = 8, BY = 176;
    const int X0 = (SCREEN_W - (4 * BW + 3 * GAP)) / 2;

    int score = 0;
    int textIdx = esp_random() % 4, ink = esp_random() % 4;

    M5.Display.fillScreen(COL_BG);
    drawScore(score);
    drawTimeBar(1.0f, accent);
    Ui::textCentered(M5.Display, "tap the INK colour", SCREEN_W / 2, 44, COL_TEXT_DIM, COL_BG, 1);
    for (int i = 0; i < 4; i++) M5.Display.fillRoundRect(X0 + i * (BW + GAP), BY, BW, BH, 8, COLS[i]);
    showWord(NAMES[textIdx], COLS[ink]);

    uint32_t start = millis(), lastUi = 0;
    for (;;) {
      M5.update();
      uint32_t el = millis() - start;
      if (el >= DURATION) break;

      auto t = M5.Touch.getDetail();
      if (t.wasPressed() && t.y >= BY && t.y < BY + BH) {
        int i = (t.x - X0) / (BW + GAP);
        if (i >= 0 && i < 4 && t.x >= X0 + i * (BW + GAP) && t.x < X0 + i * (BW + GAP) + BW) {
          if (i == ink) {
            score++; Sound::tap(); drawScore(score);
            textIdx = esp_random() % 4; ink = esp_random() % 4;
            showWord(NAMES[textIdx], COLS[ink]);
          } else {
            Sound::error();
          }
        }
      }
      if (millis() - lastUi > 50) { drawTimeBar(1.0f - (float)el / DURATION, accent); lastUi = millis(); }
      delay(5);
    }
    return score;
  }

private:
  void showWord(const char* w, uint16_t ink) {
    M5.Display.fillRect(0, 78, SCREEN_W, 74, COL_BG);
    Ui::textCentered(M5.Display, w, SCREEN_W / 2, 116, ink, COL_BG, 5);
  }
  void drawScore(int s) {
    M5.Display.fillRect(0, 9, 160, 24, COL_BG);
    char b[24]; snprintf(b, sizeof(b), "SCORE  %d", s);
    Ui::textLeft(M5.Display, b, 10, 21, COL_TEXT, COL_BG, 2);
  }
  void drawTimeBar(float f, uint16_t c) {
    if (f < 0) f = 0; if (f > 1) f = 1;
    M5.Display.fillRect(0, 0, SCREEN_W, 6, COL_CARD);
    M5.Display.fillRect(0, 0, (int)(SCREEN_W * f), 6, c);
  }
};
