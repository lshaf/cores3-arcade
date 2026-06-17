#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Flood It — single-player only (puzzle). Flood the board from the top-left to a
// single colour by tapping the palette. Solve within the move budget and a fresh,
// tighter board appears; run out of moves and it's over. Score = boards cleared,
// kept on the leaderboard.
class FloodGame : public Game {
public:
  FloodGame() { _single = true; }

  const char* title() const override { return "Flood It"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    g.fillRect(cx - r, cy - r, r, r, COLP[0]);
    g.fillRect(cx,     cy - r, r, r, COLP[1]);
    g.fillRect(cx - r, cy,     r, r, COLP[2]);
    g.fillRect(cx,     cy,     r, r, COLP[3]);
  }

protected:
  int playRound(uint16_t accent) override {
    int score = 0;
    for (;;) {
      genBoard();
      int budget = 26 - score; if (budget < 20) budget = 20;

      M5.Display.fillScreen(COL_BG);
      drawHud(score, budget);
      drawBoard();
      drawPalette();

      bool solved = false, over = false;
      while (!solved && !over) {
        M5.update();
        auto t = M5.Touch.getDetail();
        if (t.wasPressed()) {
          int sel = paletteAt(t.x, t.y);
          if (sel >= 0 && sel != _bd[0][0]) {
            flood(_bd[0][0], sel);
            budget--; Sound::tap();
            drawBoard(); drawHud(score, budget);
            if (uniform()) solved = true;
            else if (budget <= 0) over = true;
          }
        }
        delay(5);
      }

      if (solved) { score++; Sound::ok(); flashSolved(); }
      else        { Sound::error(); break; }
    }

    Ui::textCentered(M5.Display, "GAME OVER", SCREEN_W / 2, SCREEN_H / 2, COL_BAD, COL_CARD, 3);
    delayUpdate(1300);
    return score;
  }

private:
  static constexpr int N = 8, K = 5;
  static constexpr int CELL = 20, BX = (SCREEN_W - N * CELL) / 2, BY = 34;
  static constexpr int PW = 52, PH = 30, PGAP = 6, PY = 206;
  static constexpr int PX0 = (SCREEN_W - (K * PW + (K - 1) * PGAP)) / 2;
  // shared little palette used by the icon too
  static constexpr uint16_t COLP[5] = {
    rgb565(240, 90, 90), rgb565(90, 220, 120), rgb565(80, 150, 255),
    rgb565(240, 210, 70), rgb565(170, 110, 235) };

  uint8_t _bd[N][N];

  void genBoard() {
    for (int r = 0; r < N; r++)
      for (int c = 0; c < N; c++) _bd[r][c] = esp_random() % K;
  }

  void flood(int from, int to) {
    if (from == to) return;
    uint8_t sx[N * N], sy[N * N];
    int sp = 0;
    _bd[0][0] = to; sx[sp] = 0; sy[sp] = 0; sp++;
    const int dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };
    while (sp > 0) {
      int x = sx[--sp], y = sy[sp];
      for (int k = 0; k < 4; k++) {
        int nx = x + dx[k], ny = y + dy[k];
        if (nx >= 0 && nx < N && ny >= 0 && ny < N && _bd[ny][nx] == from) {
          _bd[ny][nx] = to; sx[sp] = nx; sy[sp] = ny; sp++;
        }
      }
    }
  }

  bool uniform() {
    for (int r = 0; r < N; r++)
      for (int c = 0; c < N; c++) if (_bd[r][c] != _bd[0][0]) return false;
    return true;
  }

  void drawBoard() {
    for (int r = 0; r < N; r++)
      for (int c = 0; c < N; c++)
        M5.Display.fillRect(BX + c * CELL, BY + r * CELL, CELL - 1, CELL - 1, COLP[_bd[r][c]]);
  }

  void drawPalette() {
    for (int i = 0; i < K; i++) {
      int x = PX0 + i * (PW + PGAP);
      M5.Display.fillRoundRect(x, PY, PW, PH, 6, COLP[i]);
      if (i == _bd[0][0]) M5.Display.drawRoundRect(x - 2, PY - 2, PW + 4, PH + 4, 7, COL_TEXT);
    }
  }

  int paletteAt(int x, int y) {
    if (y < PY || y >= PY + PH) return -1;
    for (int i = 0; i < K; i++) {
      int px = PX0 + i * (PW + PGAP);
      if (x >= px && x < px + PW) return i;
    }
    return -1;
  }

  void flashSolved() {
    M5.Display.fillRect(BX, BY, N * CELL, N * CELL, COL_GOOD);
    delayUpdate(220);
  }

  void drawHud(int score, int budget) {
    M5.Display.fillRect(0, 6, SCREEN_W, 24, COL_BG);
    char b[16];
    snprintf(b, sizeof(b), "BOARDS  %d", score);
    Ui::textLeft(M5.Display, b, 10, 17, COL_TEXT, COL_BG, 2);
    snprintf(b, sizeof(b), "MOVES %d", budget);
    Ui::textRight(M5.Display, b, SCREEN_W - 10, 17, budget <= 5 ? COL_BAD : COL_ACCENT, COL_BG, 2);
  }
};
