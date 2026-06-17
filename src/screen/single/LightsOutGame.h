#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Lights Out — single-player only (puzzle). Tap a cell to flip it and its four
// neighbours; turn the whole grid off within the move budget for a fresh board.
// Score = boards cleared, kept on the leaderboard.
class LightsOutGame : public Game {
public:
  LightsOutGame() { _single = true; }

  const char* title() const override { return "Lights Out"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    g.fillRoundRect(cx - r, cy - r, r - 1, r - 1, 2, color);
    g.fillRoundRect(cx + 1, cy - r, r - 1, r - 1, 2, COL_CARD);
    g.fillRoundRect(cx - r, cy + 1, r - 1, r - 1, 2, COL_CARD);
    g.fillRoundRect(cx + 1, cy + 1, r - 1, r - 1, 2, color);
  }

protected:
  int playRound(uint16_t accent) override {
    int score = 0;
    for (;;) {
      gen(score);
      int budget = 14;

      M5.Display.fillScreen(COL_BG);
      drawHud(score, budget, accent);
      drawGrid(accent);

      bool solved = false, over = false;
      while (!solved && !over) {
        M5.update();
        auto t = M5.Touch.getDetail();
        if (t.wasPressed()) {
          int c = cellCol(t.x), r = cellRow(t.y);
          if (c >= 0 && c < N && r >= 0 && r < N) {
            press(r, c); budget--; Sound::tap();
            drawGrid(accent); drawHud(score, budget, accent);
            if (allOff()) solved = true;
            else if (budget <= 0) over = true;
          }
        }
        delay(5);
      }
      if (solved) { score++; Sound::ok(); flash(accent); }
      else        { Sound::error(); break; }
    }

    Ui::textCentered(M5.Display, "GAME OVER", SCREEN_W / 2, SCREEN_H / 2, COL_BAD, COL_CARD, 3);
    delayUpdate(1300);
    return score;
  }

private:
  static constexpr int N = 5, CELL = 40, GAP = 6;
  static constexpr int BX = (SCREEN_W - (N * CELL + (N - 1) * GAP)) / 2;   // 47
  static constexpr int BY = 40;
  bool _lit[N][N];

  int cellCol(int x) const { int c = (x - BX) / (CELL + GAP); return (x >= BX && x < BX + c * (CELL + GAP) + CELL) ? c : -1; }
  int cellRow(int y) const { int r = (y - BY) / (CELL + GAP); return (y >= BY && y < BY + r * (CELL + GAP) + CELL) ? r : -1; }

  void gen(int score) {
    for (int r = 0; r < N; r++) for (int c = 0; c < N; c++) _lit[r][c] = false;
    int taps = 4 + score; if (taps > 12) taps = 12;
    for (int i = 0; i < taps; i++) press(esp_random() % N, esp_random() % N);   // random taps stay solvable
  }
  void press(int r, int c) {
    flip(r, c); flip(r - 1, c); flip(r + 1, c); flip(r, c - 1); flip(r, c + 1);
  }
  void flip(int r, int c) { if (r >= 0 && r < N && c >= 0 && c < N) _lit[r][c] = !_lit[r][c]; }
  bool allOff() { for (int r = 0; r < N; r++) for (int c = 0; c < N; c++) if (_lit[r][c]) return false; return true; }

  void drawGrid(uint16_t accent) {
    for (int r = 0; r < N; r++)
      for (int c = 0; c < N; c++)
        M5.Display.fillRoundRect(BX + c * (CELL + GAP), BY + r * (CELL + GAP), CELL, CELL, 8, _lit[r][c] ? accent : COL_CARD);
  }
  void flash(uint16_t accent) {
    M5.Display.fillRect(BX, BY, N * (CELL + GAP), N * (CELL + GAP), COL_GOOD);
    delayUpdate(200);
  }
  void drawHud(int score, int budget, uint16_t accent) {
    M5.Display.fillRect(0, 6, SCREEN_W, 24, COL_BG);
    char b[16]; snprintf(b, sizeof(b), "BOARDS  %d", score);
    Ui::textLeft(M5.Display, b, 10, 17, COL_TEXT, COL_BG, 2);
    snprintf(b, sizeof(b), "TAPS %d", budget);
    Ui::textRight(M5.Display, b, SCREEN_W - 10, 17, budget <= 3 ? COL_BAD : accent, COL_BG, 2);
  }
};
