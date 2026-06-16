#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Snake. Swipe to steer; eat the red food to grow. Hitting a wall or yourself
// ends the round. Score = food eaten (higher is better). Only the head, the
// vacated tail and the food are redrawn each step, so it never flickers.
class SnakeGame : public Game {
public:
  const char* title() const override { return "Snake"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    g.fillRoundRect(cx - r,     cy + 2, 8, 8, 2, color);
    g.fillRoundRect(cx - r + 8, cy + 2, 8, 8, 2, color);
    g.fillRoundRect(cx - r + 8, cy - 6, 8, 8, 2, color);
    g.fillCircle(cx + r - 3, cy - r + 4, 3, COL_BAD);          // food
  }

protected:
  int playRound(uint16_t accent) override {
    const int CELL = 12, COLS = 26, ROWS = 17;
    const int GX = (SCREEN_W - COLS * CELL) / 2;               // 4
    const int GY = 30;
    const int MAXLEN = COLS * ROWS;

    static int bx[26 * 17], by[26 * 17];                      // body: [0]=tail .. [len-1]=head
    int len = 3;
    bx[0] = COLS / 2 - 2; by[0] = ROWS / 2;
    bx[1] = COLS / 2 - 1; by[1] = ROWS / 2;
    bx[2] = COLS / 2;     by[2] = ROWS / 2;
    int pendDx = 1, pendDy = 0;
    int fx = 0, fy = 0, score = 0;

    M5.Display.fillScreen(COL_BG);
    drawScore(score);
    M5.Display.drawRect(GX - 1, GY - 1, COLS * CELL + 2, ROWS * CELL + 2, COL_CARD);
    for (int i = 0; i < len; i++) drawCell(GX, GY, CELL, bx[i], by[i], accent);
    placeFood(bx, by, len, COLS, ROWS, fx, fy);
    drawCell(GX, GY, CELL, fx, fy, COL_BAD);

    bool swActive = false;
    int  swx = 0, swy = 0;
    uint32_t lastMove = millis();
    const uint32_t STEP = 140;

    for (;;) {
      M5.update();

      auto t = M5.Touch.getDetail();
      if (t.wasPressed()) { swActive = true; swx = t.x; swy = t.y; }
      else if (swActive && t.isPressed()) {
        int ddx = t.x - swx, ddy = t.y - swy;
        if (abs(ddx) > 22 || abs(ddy) > 22) {                 // a swipe -> new heading
          int curDx = bx[len - 1] - bx[len - 2];
          if (abs(ddx) > abs(ddy)) { if (curDx == 0) { pendDx = ddx > 0 ? 1 : -1; pendDy = 0; } }
          else                     { int curDy = by[len-1]-by[len-2]; if (curDy == 0) { pendDy = ddy > 0 ? 1 : -1; pendDx = 0; } }
          swActive = false;
        }
      }
      if (t.wasReleased()) swActive = false;

      if (millis() - lastMove < STEP) { delay(4); continue; }
      lastMove = millis();

      int nhx = bx[len - 1] + pendDx, nhy = by[len - 1] + pendDy;

      if (nhx < 0 || nhx >= COLS || nhy < 0 || nhy >= ROWS) { Sound::error(); break; }  // wall

      bool grow = (nhx == fx && nhy == fy);
      bool hit  = false;
      for (int i = (grow ? 0 : 1); i < len; i++)              // tail vacates when not growing
        if (bx[i] == nhx && by[i] == nhy) { hit = true; break; }
      if (hit) { Sound::error(); break; }                    // self

      if (grow && len < MAXLEN) {
        bx[len] = nhx; by[len] = nhy; len++;
        drawCell(GX, GY, CELL, nhx, nhy, accent);
        score++;
        Sound::note(660, 40);
        drawScore(score);
        placeFood(bx, by, len, COLS, ROWS, fx, fy);
        drawCell(GX, GY, CELL, fx, fy, COL_BAD);
      } else {
        drawCell(GX, GY, CELL, bx[0], by[0], COL_BG);         // erase tail
        for (int i = 1; i < len; i++) { bx[i - 1] = bx[i]; by[i - 1] = by[i]; }
        bx[len - 1] = nhx; by[len - 1] = nhy;
        drawCell(GX, GY, CELL, nhx, nhy, accent);             // draw head
      }
    }
    return score;
  }

private:
  void drawCell(int GX, int GY, int CELL, int cx, int cy, uint16_t color) {
    M5.Display.fillRoundRect(GX + cx * CELL, GY + cy * CELL, CELL - 1, CELL - 1, 2, color);
  }

  void drawScore(int s) {
    M5.Display.fillRect(0, 6, 200, 20, COL_BG);
    char b[24];
    snprintf(b, sizeof(b), "SCORE  %d", s);
    Ui::textLeft(M5.Display, b, 10, 16, COL_TEXT, COL_BG, 2);
  }

  void placeFood(int* bx, int* by, int len, int COLS, int ROWS, int& fx, int& fy) {
    for (;;) {
      int x = esp_random() % COLS, y = esp_random() % ROWS;
      bool on = false;
      for (int i = 0; i < len; i++) if (bx[i] == x && by[i] == y) { on = true; break; }
      if (!on) { fx = x; fy = y; return; }
    }
  }
};
