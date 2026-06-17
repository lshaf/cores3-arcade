#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Tetris — single-player only (a long session, so no pass-and-play). Tap the LEFT
// or RIGHT third of the screen to move, the middle to rotate, swipe down to hard
// drop. Clear lines for points; it speeds up every 10 lines. Score = points,
// kept on the leaderboard. The whole frame renders into an off-screen canvas and
// blits once, so it never flickers.
class TetrisGame : public Game {
public:
  TetrisGame() { _single = true; }                 // single-only; registered in Single list

  const char* title() const override { return "Tetris"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    int bs = (r * 2) / 3, lx = cx - (3 * bs) / 2, ty = cy - bs;   // a T tetromino
    g.fillRect(lx,          ty,      bs - 1, bs - 1, color);
    g.fillRect(lx + bs,     ty,      bs - 1, bs - 1, color);
    g.fillRect(lx + 2 * bs, ty,      bs - 1, bs - 1, color);
    g.fillRect(lx + bs,     ty + bs, bs - 1, bs - 1, color);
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

    reset();
    M5.Display.fillScreen(COL_BG);

    uint32_t lastG = millis();
    bool sw = false;
    int  sx = 0, sy = 0;
    bool over = false;
    while (!over) {
      M5.update();

      // ---- input: tap thirds to move/rotate, swipe down to hard-drop ----
      auto t = M5.Touch.getDetail();
      if (t.wasPressed()) { sw = true; sx = t.x; sy = t.y; }
      else if (t.wasReleased() && sw) {
        sw = false;
        int dx = t.x - sx, dy = t.y - sy;
        if (dy > 40 && dy > abs(dx)) {                 // swipe down -> hard drop
          while (!collide(_pc, _rot, _px, _py + 1)) _py++;
          over = lockAndSpawn();
        } else if (sx < 107) {
          if (!collide(_pc, _rot, _px - 1, _py)) { _px--; Sound::tap(); }
        } else if (sx > 213) {
          if (!collide(_pc, _rot, _px + 1, _py)) { _px++; Sound::tap(); }
        } else {
          int nr = (_rot + 1) % 4;                     // rotate, with simple wall kick
          for (int k = 0; k < 5; k++) {
            int off = KICK[k];
            if (!collide(_pc, nr, _px + off, _py)) { _rot = nr; _px += off; Sound::tap(); break; }
          }
        }
      }

      // ---- gravity ----
      uint32_t step = 700 - (uint32_t)(_lines / 10) * 60;
      if (step < 120) step = 120;
      if (millis() - lastG >= step) {
        lastG = millis();
        if (!collide(_pc, _rot, _px, _py + 1)) _py++;
        else over = lockAndSpawn();
      }

      drawFrame(cv, accent);
      delay(8);
    }

    Sound::error();
    Ui::textCentered(M5.Display, "GAME OVER", SCREEN_W / 2, SCREEN_H / 2, COL_BAD, COL_CARD, 3);
    delayUpdate(1300);
    return _score;
  }

private:
  static constexpr int ROWS = 20, COLS = 10;
  static constexpr int CELL = 11, BX = (SCREEN_W - COLS * CELL) / 2, BY = 10;   // centred well
  static constexpr int KICK[5] = { 0, -1, 1, -2, 2 };

  // 7 tetrominoes x 4 rotations, each a 4x4 bitmask (bit r*4+c, r=0 top).
  static constexpr uint16_t PIECES[7][4] = {
    { 0x00F0, 0x4444, 0x0F00, 0x2222 },   // I
    { 0x0066, 0x0066, 0x0066, 0x0066 },   // O
    { 0x0072, 0x0262, 0x0270, 0x0232 },   // T
    { 0x0036, 0x0462, 0x0360, 0x0231 },   // S
    { 0x0063, 0x0264, 0x0630, 0x0132 },   // Z
    { 0x0071, 0x0226, 0x0470, 0x0322 },   // J
    { 0x0074, 0x0622, 0x0170, 0x0223 },   // L
  };

  uint8_t _bd[ROWS][COLS];
  int _pc, _npc, _rot, _px, _py, _score, _lines;

  static int rnd7() { return esp_random() % 7; }

  void reset() {
    for (int r = 0; r < ROWS; r++)
      for (int c = 0; c < COLS; c++) _bd[r][c] = 0;
    _score = 0; _lines = 0;
    _npc = rnd7();
    spawn();
  }

  bool spawn() {                                       // returns true if it can't fit (game over)
    _pc = _npc; _npc = rnd7();
    _rot = 0; _px = 3; _py = 0;
    return collide(_pc, _rot, _px, _py);
  }

  bool collide(int pc, int rot, int px, int py) const {
    uint16_t m = PIECES[pc][rot];
    for (int r = 0; r < 4; r++)
      for (int c = 0; c < 4; c++) {
        if (!(m & (1 << (r * 4 + c)))) continue;
        int R = py + r, C = px + c;
        if (C < 0 || C >= COLS || R >= ROWS) return true;
        if (R >= 0 && _bd[R][C]) return true;
      }
    return false;
  }

  // Lock the active piece, clear full lines, score, spawn the next. -> game over?
  bool lockAndSpawn() {
    uint16_t m = PIECES[_pc][_rot];
    for (int r = 0; r < 4; r++)
      for (int c = 0; c < 4; c++)
        if (m & (1 << (r * 4 + c))) {
          int R = _py + r, C = _px + c;
          if (R >= 0) _bd[R][C] = _pc + 1;
        }

    int cleared = 0;
    for (int r = ROWS - 1; r >= 0; ) {
      bool full = true;
      for (int c = 0; c < COLS; c++) if (!_bd[r][c]) { full = false; break; }
      if (!full) { r--; continue; }
      for (int rr = r; rr > 0; rr--)
        for (int c = 0; c < COLS; c++) _bd[rr][c] = _bd[rr - 1][c];
      for (int c = 0; c < COLS; c++) _bd[0][c] = 0;
      cleared++;                                       // re-test the same row
    }

    if (cleared) {
      static const int LINE_PTS[5] = { 0, 40, 100, 300, 1200 };   // NES scoring
      _score += LINE_PTS[cleared] * (_lines / 10 + 1);
      _lines += cleared;
      Sound::note(700 + cleared * 120, 60);
    } else {
      Sound::tap();
    }
    return spawn();
  }

  static uint16_t pieceColor(int pc) {
    static const uint16_t pal[7] = {
      rgb565( 80, 200, 255), rgb565(240, 210,  70), rgb565(170, 110, 235),
      rgb565( 90, 220, 120), rgb565(233, 100,  80), rgb565( 80, 150, 255),
      rgb565(240, 165,  70) };
    return pal[pc % 7];
  }

  void cell(M5Canvas& cv, int x, int y, uint16_t col) {
    cv.fillRect(x, y, CELL - 1, CELL - 1, col);
  }

  void drawFrame(M5Canvas& cv, uint16_t accent) {
    cv.fillScreen(COL_BG);
    cv.fillRect(BX - 2, BY - 2, COLS * CELL + 4, ROWS * CELL + 4, COL_HEADER);   // the well

    for (int r = 0; r < ROWS; r++)
      for (int c = 0; c < COLS; c++)
        if (_bd[r][c]) cell(cv, BX + c * CELL, BY + r * CELL, pieceColor(_bd[r][c] - 1));

    uint16_t m = PIECES[_pc][_rot];                    // the falling piece
    for (int r = 0; r < 4; r++)
      for (int c = 0; c < 4; c++)
        if (m & (1 << (r * 4 + c))) {
          int R = _py + r;
          if (R >= 0) cell(cv, BX + (_px + c) * CELL, BY + R * CELL, pieceColor(_pc));
        }

    char b[16];
    const int lx = 8, rx = BX + COLS * CELL + 8;       // info in the two side margins
    Ui::textLeft(cv, "SCORE", lx, 28, COL_TEXT_DIM, COL_BG, 1);
    snprintf(b, sizeof(b), "%d", _score);
    Ui::textLeft(cv, b, lx, 48, COL_TEXT, COL_BG, 2);
    Ui::textLeft(cv, "LINES", lx, 82, COL_TEXT_DIM, COL_BG, 1);
    snprintf(b, sizeof(b), "%d", _lines);
    Ui::textLeft(cv, b, lx, 102, accent, COL_BG, 2);

    Ui::textLeft(cv, "NEXT", rx, 28, COL_TEXT_DIM, COL_BG, 1);
    uint16_t nm = PIECES[_npc][0];
    for (int r = 0; r < 4; r++)
      for (int c = 0; c < 4; c++)
        if (nm & (1 << (r * 4 + c)))
          cv.fillRect(rx + c * 10, 44 + r * 10, 9, 9, pieceColor(_npc));

    Ui::textLeft(cv, "sides move", rx, 192, COL_TEXT_DIM, COL_BG, 1);
    Ui::textLeft(cv, "mid rotate", rx, 208, COL_TEXT_DIM, COL_BG, 1);
    Ui::textLeft(cv, "swipe drop", rx, 224, COL_TEXT_DIM, COL_BG, 1);
    cv.pushSprite(0, 0);
  }
};
