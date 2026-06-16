#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include <cmath>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Maze — tilt the CoreS3 to roll the ball to the green goal before the timer runs
// out. Clearing a maze resets the clock and spawns a fresh one; the more you
// clear, the bigger the maze and the less time you get. Score = mazes cleared.
// Sub-stepped physics (fast ball can't tunnel) + off-screen canvas (no flicker).
class MazeGame : public Game {
public:
  const char* title() const override { return "Maze"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    g.drawRect(cx - r, cy - r, 2 * r, 2 * r, color);
    g.drawLine(cx - r, cy - r / 3, cx + r / 3, cy - r / 3, color);
    g.drawLine(cx - r / 3, cy + r / 3, cx + r, cy + r / 3, color);
    g.fillCircle(cx + r - 4, cy + r - 4, 2, COL_GOOD);
  }

protected:
  int playRound(uint16_t accent) override {
    if (!M5.Imu.isEnabled()) {
      M5.Display.fillScreen(COL_BG);
      Ui::textCentered(M5.Display, "IMU not available", SCREEN_W / 2, SCREEN_H / 2, COL_BAD, COL_BG, 2);
      delayUpdate(1300);
      return 0;
    }

    const int HUDH = 24;
    const int W = SCREEN_W, H = SCREEN_H - HUDH;

    M5Canvas cv(&M5.Display);
    cv.setPsram(true);
    if (!cv.createSprite(W, H)) {
      M5.Display.fillScreen(COL_BG);
      Ui::textCentered(M5.Display, "out of memory", SCREEN_W / 2, SCREEN_H / 2, COL_BAD, COL_BG, 2);
      delayUpdate(1200);
      return 0;
    }

    int score = 0, OX, OY, CELL, BALLR;
    newMaze(W, H, score, OX, OY, CELL, BALLR);
    float bx = OX + CELL / 2.0f, by = OY + CELL / 2.0f, vx = 0, vy = 0;

    M5.Display.fillScreen(COL_BG);
    drawScore(score);

    uint32_t mazeStart = millis(), limit = limitFor(score), lastUi = 0;
    for (;;) {
      M5.update();
      M5.Imu.update();
      uint32_t el = millis() - mazeStart;
      if (el >= limit) { Sound::error(); break; }            // time up -> game over

      float ax = 0, ay = 0, az = 0;
      M5.Imu.getAccel(&ax, &ay, &az);
      vx += -ax * 2.0f; vy += ay * 2.0f;
      vx *= 0.90f; vy *= 0.90f;
      if (vx > 9) vx = 9; if (vx < -9) vx = -9;
      if (vy > 9) vy = 9; if (vy < -9) vy = -9;

      float spd = fabsf(vx) > fabsf(vy) ? fabsf(vx) : fabsf(vy);
      int steps = (int)(spd / 2.0f) + 1;
      for (int s = 0; s < steps; s++) {
        float ox = bx; bx += vx / steps; if (blocked(bx, by, BALLR)) { bx = ox; vx *= -0.3f; }
        float oy = by; by += vy / steps; if (blocked(bx, by, BALLR)) { by = oy; vy *= -0.3f; }
      }

      int gcx = OX + (_cols - 1) * CELL, gcy = OY + (_rows - 1) * CELL;
      if (bx > gcx && by > gcy) {                            // cleared -> reset clock, harder maze
        score++; Sound::note(900, 70); drawScore(score);
        newMaze(W, H, score, OX, OY, CELL, BALLR);
        bx = OX + CELL / 2.0f; by = OY + CELL / 2.0f; vx = vy = 0;
        mazeStart = millis(); limit = limitFor(score);
        el = 0;
      }

      gcx = OX + (_cols - 1) * CELL; gcy = OY + (_rows - 1) * CELL;
      cv.fillScreen(COL_BG);
      for (int i = 0; i < _nwalls; i++) cv.fillRect(_walls[i].x, _walls[i].y, _walls[i].w, _walls[i].h, COL_CARD_HI);
      cv.fillRoundRect(gcx + T, gcy + T, CELL - 2 * T, CELL - 2 * T, 4, COL_GOOD);
      cv.fillCircle((int)bx, (int)by, BALLR, accent);
      cv.pushSprite(0, HUDH);

      if (millis() - lastUi > 60) { drawTimeBar(1.0f - (float)el / limit, accent); lastUi = millis(); }
      delay(4);
    }

    return score;
  }

private:
  static constexpr int MAXR = 8, MAXC = 12, T = 4;

  int  _rows = 5, _cols = 8;
  bool _vert[MAXR][MAXC];
  bool _horiz[MAXR][MAXC];
  struct WRect { int16_t x, y, w, h; };
  WRect _walls[MAXR * MAXC * 2 + 8];
  int   _nwalls = 0;

  static uint32_t limitFor(int score) {
    int ms = 16000 - score * 1000;
    return ms < 6000 ? 6000 : ms;          // shrinks with each clear (min 6s)
  }

  // Pick the maze size for this score, generate it, and report geometry.
  void newMaze(int W, int H, int score, int& OX, int& OY, int& CELL, int& BALLR) {
    _cols = 8 + score / 2; if (_cols > MAXC) _cols = MAXC;
    _rows = 5 + score / 3; if (_rows > MAXR) _rows = MAXR;
    CELL = (W / _cols < H / _rows) ? W / _cols : H / _rows;
    if (CELL > 44) CELL = 44;
    OX = (W - _cols * CELL) / 2;
    OY = (H - _rows * CELL) / 2;
    BALLR = CELL / 5 + 2;
    generate();
    buildWalls(OX, OY, CELL);
  }

  void generate() {
    for (int r = 0; r < _rows; r++)
      for (int c = 0; c < _cols; c++) { _vert[r][c] = true; _horiz[r][c] = true; }

    bool vis[MAXR][MAXC];
    for (int r = 0; r < _rows; r++) for (int c = 0; c < _cols; c++) vis[r][c] = false;

    uint8_t sr[MAXR * MAXC], sc[MAXR * MAXC];
    int sp = 0;
    sr[sp] = 0; sc[sp] = 0; sp++; vis[0][0] = true;

    while (sp > 0) {
      int r = sr[sp - 1], c = sc[sp - 1];
      int dir[4], nd = 0;
      if (r > 0         && !vis[r - 1][c]) dir[nd++] = 0;
      if (r < _rows - 1 && !vis[r + 1][c]) dir[nd++] = 1;
      if (c > 0         && !vis[r][c - 1]) dir[nd++] = 2;
      if (c < _cols - 1 && !vis[r][c + 1]) dir[nd++] = 3;
      if (nd == 0) { sp--; continue; }
      int d = dir[esp_random() % nd];
      int nr = r, nc = c;
      switch (d) {
        case 0: nr = r - 1; _horiz[r - 1][c] = false; break;
        case 1: nr = r + 1; _horiz[r][c]     = false; break;
        case 2: nc = c - 1; _vert[r][c - 1]  = false; break;
        case 3: nc = c + 1; _vert[r][c]      = false; break;
      }
      vis[nr][nc] = true; sr[sp] = nr; sc[sp] = nc; sp++;
    }
  }

  void buildWalls(int ox, int oy, int cell) {
    _nwalls = 0;
    int MW = _cols * cell, MH = _rows * cell;
    _walls[_nwalls++] = { (int16_t)ox,            (int16_t)oy,            (int16_t)MW, (int16_t)T };
    _walls[_nwalls++] = { (int16_t)ox,            (int16_t)(oy + MH - T), (int16_t)MW, (int16_t)T };
    _walls[_nwalls++] = { (int16_t)ox,            (int16_t)oy,            (int16_t)T,  (int16_t)MH };
    _walls[_nwalls++] = { (int16_t)(ox + MW - T), (int16_t)oy,            (int16_t)T,  (int16_t)MH };
    for (int r = 0; r < _rows; r++)
      for (int c = 0; c < _cols; c++) {
        if (c < _cols - 1 && _vert[r][c])
          _walls[_nwalls++] = { (int16_t)(ox + (c + 1) * cell - T / 2), (int16_t)(oy + r * cell), (int16_t)T, (int16_t)(cell + T) };
        if (r < _rows - 1 && _horiz[r][c])
          _walls[_nwalls++] = { (int16_t)(ox + c * cell), (int16_t)(oy + (r + 1) * cell - T / 2), (int16_t)(cell + T), (int16_t)T };
      }
  }

  bool blocked(float bx, float by, int r) {
    for (int i = 0; i < _nwalls; i++) {
      const WRect& w = _walls[i];
      float cx = bx < w.x ? w.x : (bx > w.x + w.w ? w.x + w.w : bx);
      float cy = by < w.y ? w.y : (by > w.y + w.h ? w.y + w.h : by);
      float dx = bx - cx, dy = by - cy;
      if (dx * dx + dy * dy < (float)r * r) return true;
    }
    return false;
  }

  void drawScore(int s) {
    M5.Display.fillRect(0, 4, 180, 18, COL_BG);
    char b[16];
    snprintf(b, sizeof(b), "MAZES  %d", s);
    Ui::textLeft(M5.Display, b, 10, 13, COL_TEXT, COL_BG, 2);
  }

  void drawTimeBar(float frac, uint16_t col) {
    if (frac < 0) frac = 0;
    M5.Display.fillRect(0, 0, SCREEN_W, 4, COL_CARD);
    M5.Display.fillRect(0, 0, (int)(SCREEN_W * frac), 4, col);
  }
};
