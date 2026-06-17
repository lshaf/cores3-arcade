#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Memory Match — single-player only (puzzle). Flip cards to find matching pairs;
// clear the board before the timer to face a fresh, quicker one. Score = boards
// cleared, kept on the leaderboard.
class MemoryMatchGame : public Game {
public:
  MemoryMatchGame() { _single = true; }

  const char* title() const override { return "Memory Match"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    g.fillRoundRect(cx - r, cy - r, r - 1, r - 1, 2, COL_ACCENT);
    g.fillRoundRect(cx + 1, cy - r, r - 1, r - 1, 2, COL_CARD);
    g.fillRoundRect(cx - r, cy + 1, r - 1, r - 1, 2, COL_CARD);
    g.fillRoundRect(cx + 1, cy + 1, r - 1, r - 1, 2, COL_ACCENT);
  }

protected:
  int playRound(uint16_t accent) override {
    int score = 0;
    for (;;) {
      int sym[16]; bool matched[16], up[16];
      for (int i = 0; i < 8; i++) { sym[i] = i; sym[i + 8] = i; }
      for (int i = 15; i > 0; i--) { int j = esp_random() % (i + 1); int t = sym[i]; sym[i] = sym[j]; sym[j] = t; }
      for (int i = 0; i < 16; i++) { matched[i] = false; up[i] = false; }

      uint32_t limit = 30000 - (uint32_t)score * 2500; if (limit < 14000) limit = 14000;
      M5.Display.fillScreen(COL_BG);
      drawScore(score);
      drawTimeBar(1.0f, accent);
      for (int i = 0; i < 16; i++) drawCard(i, sym, matched, up);

      int first = -1, pairs = 0;
      uint32_t start = millis(), lastUi = 0;
      bool over = false;
      while (pairs < 8) {
        M5.update();
        uint32_t el = millis() - start;
        if (el >= limit) { over = true; break; }

        auto t = M5.Touch.getDetail();
        if (t.wasPressed()) {
          int c = cardAt(t.x, t.y);
          if (c >= 0 && !matched[c] && !up[c]) {
            up[c] = true; drawCard(c, sym, matched, up); Sound::tap();
            if (first < 0) {
              first = c;
            } else {
              if (sym[c] == sym[first]) { matched[c] = matched[first] = true; pairs++; Sound::note(950, 35); first = -1; }
              else {
                delayUpdate(650);
                up[c] = up[first] = false;
                drawCard(c, sym, matched, up); drawCard(first, sym, matched, up);
                first = -1;
              }
            }
          }
        }
        if (millis() - lastUi > 80) { drawTimeBar(1.0f - (float)el / limit, accent); lastUi = millis(); }
        delay(5);
      }

      if (over) { Sound::error(); break; }
      score++; Sound::ok(); delayUpdate(350);
    }

    Ui::textCentered(M5.Display, "GAME OVER", SCREEN_W / 2, SCREEN_H / 2, COL_BAD, COL_CARD, 3);
    delayUpdate(1300);
    return score;
  }

private:
  static constexpr int COLS = 4, ROWS = 4, CW = 66, CH = 40, GAP = 8;
  static constexpr int GX = (SCREEN_W - (COLS * CW + (COLS - 1) * GAP)) / 2;   // 31
  static constexpr int GY = 42;

  int cardX(int i) const { return GX + (i % COLS) * (CW + GAP); }
  int cardY(int i) const { return GY + (i / COLS) * (CH + GAP); }

  int cardAt(int x, int y) const {
    for (int i = 0; i < 16; i++)
      if (x >= cardX(i) && x < cardX(i) + CW && y >= cardY(i) && y < cardY(i) + CH) return i;
    return -1;
  }

  static uint16_t symColor(int s) {
    static const uint16_t pal[8] = {
      rgb565(240, 90, 90), rgb565(90, 220, 120), rgb565(80, 150, 255), rgb565(240, 210, 70),
      rgb565(170, 110, 235), rgb565(80, 210, 210), rgb565(240, 150, 70), rgb565(230, 110, 170) };
    return pal[s % 8];
  }

  void drawCard(int i, int* sym, bool* matched, bool* up) {
    int x = cardX(i), y = cardY(i);
    if (matched[i]) { M5.Display.fillRoundRect(x, y, CW, CH, 8, COL_BG); return; }
    if (up[i]) M5.Display.fillRoundRect(x, y, CW, CH, 8, symColor(sym[i]));
    else { M5.Display.fillRoundRect(x, y, CW, CH, 8, COL_CARD); Ui::textCentered(M5.Display, "?", x + CW / 2, y + CH / 2, COL_TEXT_DIM, COL_CARD, 3); }
  }

  void drawScore(int s) {
    M5.Display.fillRect(0, 9, 200, 24, COL_BG);
    char b[24]; snprintf(b, sizeof(b), "BOARDS  %d", s);
    Ui::textLeft(M5.Display, b, 10, 21, COL_TEXT, COL_BG, 2);
  }
  void drawTimeBar(float f, uint16_t c) {
    if (f < 0) f = 0; if (f > 1) f = 1;
    M5.Display.fillRect(0, 0, SCREEN_W, 6, COL_CARD);
    M5.Display.fillRect(0, 0, (int)(SCREEN_W * f), 6, c);
  }
};
