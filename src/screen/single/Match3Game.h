#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Match Three — single-player only. Swipe to swap two neighbouring gems; line up
// three or more to clear them, with cascades. A fixed number of swaps. Score =
// gems cleared, kept on the leaderboard. Swipes (a flick), not drags.
class Match3Game : public Game {
public:
  Match3Game() { _single = true; }

  const char* title() const override { return "Match Three"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t) const override {
    g.fillRoundRect(cx - r, cy - r, r - 1, r - 1, 2, rgb565(240, 90, 90));
    g.fillRoundRect(cx + 1, cy - r, r - 1, r - 1, 2, rgb565(90, 220, 120));
    g.fillRoundRect(cx - r, cy + 1, r - 1, r - 1, 2, rgb565(80, 150, 255));
    g.fillRoundRect(cx + 1, cy + 1, r - 1, r - 1, 2, rgb565(240, 210, 70));
  }

protected:
  int playRound(uint16_t accent) override {
    initBoard();
    int moves = 25, score = 0;

    M5.Display.fillScreen(COL_BG);
    drawHud(moves, score, accent);
    drawBoard();

    bool sw = false; int sx = 0, sy = 0;
    while (moves > 0) {
      M5.update();
      auto t = M5.Touch.getDetail();
      if (t.wasPressed()) { sw = true; sx = t.x; sy = t.y; }
      else if (t.wasReleased() && sw) {
        sw = false;
        int dx = t.x - sx, dy = t.y - sy;
        if (abs(dx) < 18 && abs(dy) < 18) { delay(5); continue; }
        int c = col(sx), r = row(sy);
        if (c < 0 || r < 0) { delay(5); continue; }
        int c2 = c, r2 = r;
        if (abs(dx) > abs(dy)) c2 += (dx > 0 ? 1 : -1); else r2 += (dy > 0 ? 1 : -1);
        if (c2 < 0 || c2 >= N || r2 < 0 || r2 >= N) { delay(5); continue; }

        swp(r, c, r2, c2);
        int cleared = resolve();
        if (cleared == 0) { swp(r, c, r2, c2); Sound::error(); }
        else { score += cleared; moves--; Sound::note(720, 30); }
        drawBoard(); drawHud(moves, score, accent);
      }
      delay(5);
    }

    Sound::ok();
    Ui::textCentered(M5.Display, "OUT OF MOVES", SCREEN_W / 2, SCREEN_H / 2, COL_WARN, COL_CARD, 2);
    delayUpdate(1300);
    return score;
  }

private:
  static constexpr int N = 6, K = 5, CELL = 30, GAP = 2;
  static constexpr int BX = (SCREEN_W - N * (CELL + GAP)) / 2;   // 64
  static constexpr int BY = 42;
  uint8_t _g[N][N];

  static uint16_t gem(int v) {
    static const uint16_t p[5] = {
      rgb565(240, 90, 90), rgb565(90, 220, 120), rgb565(80, 150, 255), rgb565(240, 210, 70), rgb565(170, 110, 235) };
    return p[v];
  }
  int col(int x) const { int c = (x - BX) / (CELL + GAP); return (x >= BX && c < N) ? c : -1; }
  int row(int y) const { int r = (y - BY) / (CELL + GAP); return (y >= BY && r < N) ? r : -1; }
  void swp(int r1, int c1, int r2, int c2) { uint8_t t = _g[r1][c1]; _g[r1][c1] = _g[r2][c2]; _g[r2][c2] = t; }

  void initBoard() {
    for (int r = 0; r < N; r++) for (int c = 0; c < N; c++) _g[r][c] = esp_random() % K;
    int guard = 0;
    while (clearOnce() && guard++ < 60) {}              // settle so there are no free matches
  }

  // One match pass: clear 3+ runs, collapse + refill. Returns cells cleared.
  int clearOnce() {
    bool mark[N][N];
    for (int r = 0; r < N; r++) for (int c = 0; c < N; c++) mark[r][c] = false;
    bool found = false;
    for (int r = 0; r < N; r++) for (int c = 0; c <= N - 3; c++)
      if (_g[r][c] == _g[r][c + 1] && _g[r][c] == _g[r][c + 2]) { mark[r][c] = mark[r][c + 1] = mark[r][c + 2] = true; found = true; }
    for (int c = 0; c < N; c++) for (int r = 0; r <= N - 3; r++)
      if (_g[r][c] == _g[r + 1][c] && _g[r][c] == _g[r + 2][c]) { mark[r][c] = mark[r + 1][c] = mark[r + 2][c] = true; found = true; }
    if (!found) return 0;
    int cnt = 0;
    for (int r = 0; r < N; r++) for (int c = 0; c < N; c++) if (mark[r][c]) cnt++;
    for (int c = 0; c < N; c++) {
      int write = N - 1;
      for (int r = N - 1; r >= 0; r--) if (!mark[r][c]) _g[write--][c] = _g[r][c];
      for (int r = write; r >= 0; r--) _g[r][c] = esp_random() % K;
    }
    return cnt;
  }

  // Resolve with a quick flash per cascade; returns total cells cleared.
  int resolve() {
    int total = 0;
    for (;;) {
      bool mark[N][N];
      for (int r = 0; r < N; r++) for (int c = 0; c < N; c++) mark[r][c] = false;
      bool found = false;
      for (int r = 0; r < N; r++) for (int c = 0; c <= N - 3; c++)
        if (_g[r][c] == _g[r][c + 1] && _g[r][c] == _g[r][c + 2]) { mark[r][c] = mark[r][c + 1] = mark[r][c + 2] = true; found = true; }
      for (int c = 0; c < N; c++) for (int r = 0; r <= N - 3; r++)
        if (_g[r][c] == _g[r + 1][c] && _g[r][c] == _g[r + 2][c]) { mark[r][c] = mark[r + 1][c] = mark[r + 2][c] = true; found = true; }
      if (!found) break;
      for (int r = 0; r < N; r++) for (int c = 0; c < N; c++) if (mark[r][c]) {
        total++;
        M5.Display.fillRoundRect(BX + c * (CELL + GAP), BY + r * (CELL + GAP), CELL, CELL, 5, COL_TEXT);
      }
      delayUpdate(110);
      for (int c = 0; c < N; c++) {
        int write = N - 1;
        for (int r = N - 1; r >= 0; r--) if (!mark[r][c]) _g[write--][c] = _g[r][c];
        for (int r = write; r >= 0; r--) _g[r][c] = esp_random() % K;
      }
      drawBoard();
      delayUpdate(50);
    }
    return total;
  }

  void drawBoard() {
    for (int r = 0; r < N; r++) for (int c = 0; c < N; c++)
      M5.Display.fillRoundRect(BX + c * (CELL + GAP), BY + r * (CELL + GAP), CELL, CELL, 5, gem(_g[r][c]));
  }
  void drawHud(int moves, int score, uint16_t accent) {
    M5.Display.fillRect(0, 6, SCREEN_W, 24, COL_BG);
    char b[16]; snprintf(b, sizeof(b), "SCORE  %d", score);
    Ui::textLeft(M5.Display, b, 10, 17, COL_TEXT, COL_BG, 2);
    snprintf(b, sizeof(b), "SWAPS %d", moves);
    Ui::textRight(M5.Display, b, SCREEN_W - 10, 17, moves <= 5 ? COL_BAD : accent, COL_BG, 2);
  }
};
