#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// 2048. Swipe to slide every tile; equal tiles that collide merge and add their
// value to the score. A new 2 (or 4) appears after each move. The round ends
// when no move is possible. Score = total merge value (higher is better).
class Game2048 : public Game {
public:
  const char* title() const override { return "2048"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    int s = r - 1;
    g.fillRoundRect(cx - r, cy - r, s, s, 2, color);
    g.fillRoundRect(cx + 1, cy - r, s, s, 2, color);
    g.fillRoundRect(cx - r, cy + 1, s, s, 2, color);
    g.fillRoundRect(cx + 1, cy + 1, s, s, 2, color);
  }

protected:
  int playRound(uint16_t accent) override {
    int g[4][4] = {{0}};
    int score = 0;
    spawn(g);
    spawn(g);

    M5.Display.fillScreen(COL_BG);
    drawBoard(g, score, accent);

    bool swActive = false;
    int  sx = 0, sy = 0;
    for (;;) {
      M5.update();
      auto t = M5.Touch.getDetail();
      if (t.wasPressed()) { swActive = true; sx = t.x; sy = t.y; }
      else if (t.wasReleased() && swActive) {
        swActive = false;
        int dx = t.x - sx, dy = t.y - sy;
        if (abs(dx) < 24 && abs(dy) < 24) { delay(5); continue; }
        int dir = (abs(dx) > abs(dy)) ? (dx > 0 ? 1 : 0) : (dy > 0 ? 3 : 2);

        int gained = 0;
        if (move(g, dir, gained)) {
          score += gained;
          Sound::tap();
          spawn(g);
          drawBoard(g, score, accent);
          if (isOver(g)) {
            Sound::error();
            Ui::textCentered(M5.Display, "GAME OVER", SCREEN_W / 2, SCREEN_H / 2, COL_BAD, COL_CARD, 3);
            delayUpdate(1300);
            break;
          }
        }
      }
      delay(5);
    }
    return score;
  }

private:
  // Board geometry
  static constexpr int TILE = 45, GAP = 8;
  static constexpr int X0 = (SCREEN_W - (4 * TILE + 3 * GAP)) / 2;   // 58
  static constexpr int Y0 = 34;

  int cellX(int c) const { return X0 + c * (TILE + GAP); }
  int cellY(int r) const { return Y0 + r * (TILE + GAP); }

  void spawn(int g[4][4]) {
    int empty = 0;
    for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) if (g[r][c] == 0) empty++;
    if (!empty) return;
    int pick = esp_random() % empty, n = 0;
    int val = (esp_random() % 10 == 0) ? 4 : 2;
    for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++)
      if (g[r][c] == 0 && n++ == pick) { g[r][c] = val; return; }
  }

  bool slideLine(int line[4], int& gained) {
    int tmp[4] = {0}, n = 0;
    for (int i = 0; i < 4; i++) if (line[i]) tmp[n++] = line[i];
    int out[4] = {0}, m = 0;
    for (int i = 0; i < n; i++) {
      if (i + 1 < n && tmp[i] == tmp[i + 1]) { out[m] = tmp[i] * 2; gained += out[m]; m++; i++; }
      else out[m++] = tmp[i];
    }
    bool changed = false;
    for (int i = 0; i < 4; i++) { if (line[i] != out[i]) changed = true; line[i] = out[i]; }
    return changed;
  }

  bool move(int g[4][4], int dir, int& gained) {   // 0=L 1=R 2=U 3=D
    bool moved = false;
    if (dir == 0 || dir == 1) {
      for (int r = 0; r < 4; r++) {
        int line[4];
        for (int c = 0; c < 4; c++) line[c] = (dir == 0) ? g[r][c] : g[r][3 - c];
        if (slideLine(line, gained)) moved = true;
        for (int c = 0; c < 4; c++) { if (dir == 0) g[r][c] = line[c]; else g[r][3 - c] = line[c]; }
      }
    } else {
      for (int c = 0; c < 4; c++) {
        int line[4];
        for (int r = 0; r < 4; r++) line[r] = (dir == 2) ? g[r][c] : g[3 - r][c];
        if (slideLine(line, gained)) moved = true;
        for (int r = 0; r < 4; r++) { if (dir == 2) g[r][c] = line[r]; else g[3 - r][c] = line[r]; }
      }
    }
    return moved;
  }

  bool isOver(int g[4][4]) {
    for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) {
      if (g[r][c] == 0) return false;
      if (c < 3 && g[r][c] == g[r][c + 1]) return false;
      if (r < 3 && g[r][c] == g[r + 1][c]) return false;
    }
    return true;
  }

  uint16_t tileColor(int v) {
    static const uint16_t pal[11] = {
      rgb565( 60, 72, 104), rgb565( 70, 96, 150), rgb565( 80,140,205), rgb565( 70,185,175),
      rgb565( 95,205,120), rgb565(180,205, 85), rgb565(225,185, 70), rgb565(232,145, 60),
      rgb565(233,100, 80), rgb565(222, 80,125), rgb565(205, 75,205) };
    int e = 0;
    while (v > 1) { v >>= 1; e++; }
    if (e < 1) e = 1;
    if (e > 11) e = 11;
    return pal[e - 1];
  }

  void drawBoard(int g[4][4], int score, uint16_t accent) {
    M5.Display.fillRect(0, 4, SCREEN_W, 24, COL_BG);
    char b[24];
    snprintf(b, sizeof(b), "SCORE  %d", score);
    Ui::textLeft(M5.Display, b, 10, 15, COL_TEXT, COL_BG, 2);
    Ui::textRight(M5.Display, "2048", SCREEN_W - 10, 15, accent, COL_BG, 2);

    for (int r = 0; r < 4; r++)
      for (int c = 0; c < 4; c++) drawCell(r, c, g[r][c]);
  }

  void drawCell(int r, int c, int v) {
    int x = cellX(c), y = cellY(r);
    if (v == 0) { M5.Display.fillRoundRect(x, y, TILE, TILE, 6, COL_CARD); return; }
    uint16_t fill = tileColor(v);
    M5.Display.fillRoundRect(x, y, TILE, TILE, 6, fill);
    char b[8];
    snprintf(b, sizeof(b), "%d", v);
    uint16_t tc = (v >= 64) ? COL_BG : COL_TEXT;
    Ui::textCentered(M5.Display, b, x + TILE / 2, y + TILE / 2, tc, fill, (v < 100) ? 3 : 2);
  }
};
