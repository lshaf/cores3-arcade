#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Higher or Lower (multiplayer base). A number shows — tap HIGHER or LOWER to call
// the next one. As many correct calls as you can in 30s. Score = correct. Both
// modes; the single variant sets single.
class HigherLowerGame : public Game {
public:
  const char* title() const override { return "Higher Lower"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    g.fillTriangle(cx, cy - r, cx - r + 2, cy - 2, cx + r - 2, cy - 2, COL_GOOD);   // up
    g.fillTriangle(cx, cy + r, cx - r + 2, cy + 2, cx + r - 2, cy + 2, COL_BAD);    // down
  }

protected:
  int playRound(uint16_t accent) override {
    const uint32_t DURATION = 30000;
    const int BY = 176, BH = 52, GAP = 12;
    const int BW = (SCREEN_W - 3 * GAP) / 2;             // two buttons
    int cur = 1 + esp_random() % 99, nxt = roll(cur);
    int score = 0;

    M5.Display.fillScreen(COL_BG);
    drawScore(score);
    drawTimeBar(1.0f, accent);
    drawButtons(BY, BH, GAP, BW);
    showNumber(cur, COL_TEXT);

    uint32_t start = millis(), lastUi = 0;
    for (;;) {
      M5.update();
      uint32_t el = millis() - start;
      if (el >= DURATION) break;

      auto t = M5.Touch.getDetail();
      if (t.wasPressed() && t.y >= BY && t.y < BY + BH) {
        int guess = (t.x < GAP + BW) ? +1 : (t.x >= 2 * GAP + BW ? -1 : 0);
        if (guess) {
          bool right = (guess > 0) ? (nxt > cur) : (nxt < cur);
          showNumber(nxt, right ? COL_GOOD : COL_BAD);
          if (right) { score++; Sound::note(950, 35); } else Sound::error();
          drawScore(score);
          delayUpdate(260);
          cur = nxt; nxt = roll(cur);
          showNumber(cur, COL_TEXT);
        }
      }
      if (millis() - lastUi > 60) { drawTimeBar(1.0f - (float)el / DURATION, accent); lastUi = millis(); }
      delay(5);
    }
    return score;
  }

private:
  static int roll(int cur) { int n; do { n = 1 + esp_random() % 99; } while (n == cur); return n; }

  void showNumber(int n, uint16_t col) {
    M5.Display.fillRect(0, 56, SCREEN_W, 96, COL_BG);
    char b[8]; snprintf(b, sizeof(b), "%d", n);
    Ui::textCentered(M5.Display, b, SCREEN_W / 2, 104, col, COL_BG, 7);
  }

  void drawButtons(int BY, int BH, int GAP, int BW) {
    M5.Display.fillRoundRect(GAP, BY, BW, BH, 10, COL_CARD);
    Ui::textCentered(M5.Display, "HIGHER", GAP + BW / 2, BY + BH / 2, COL_GOOD, COL_CARD, 2);
    M5.Display.fillRoundRect(2 * GAP + BW, BY, BW, BH, 10, COL_CARD);
    Ui::textCentered(M5.Display, "LOWER", 2 * GAP + BW + BW / 2, BY + BH / 2, COL_BAD, COL_CARD, 2);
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
