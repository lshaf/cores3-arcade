#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Quick Order (multiplayer base). Nine numbers are scattered on a 3x3 grid — tap
// them in order 1..9 as fast as you can; clearing the board reshuffles it. Score
// = numbers tapped in 30s. Both modes; the single variant just sets single.
class QuickOrderGame : public Game {
public:
  const char* title() const override { return "Quick Order"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    int q = (2 * r) / 3;
    g.drawRoundRect(cx - r, cy - r, q - 1, q - 1, 2, color);
    g.fillRoundRect(cx + 1, cy - r, q - 1, q - 1, 2, color);
    g.drawRoundRect(cx - r, cy + 1, q - 1, q - 1, 2, color);
    g.fillRoundRect(cx + 1, cy + 1, q - 1, q - 1, 2, color);
  }

protected:
  int playRound(uint16_t accent) override {
    const uint32_t DURATION = 30000;
    int num[9], next = 1, score = 0;
    shuffle(num);

    M5.Display.fillScreen(COL_BG);
    drawScore(score);
    drawTimeBar(1.0f, accent);
    for (int i = 0; i < 9; i++) drawCell(i, num, next, accent);

    uint32_t start = millis(), lastUi = 0;
    for (;;) {
      M5.update();
      uint32_t el = millis() - start;
      if (el >= DURATION) break;

      auto t = M5.Touch.getDetail();
      if (t.wasPressed()) {
        int c = cellAt(t.x, t.y);
        if (c >= 0) {
          if (num[c] == next) {
            Sound::note(680 + next * 40, 30); next++; score++;
            if (next > 9) { shuffle(num); next = 1; for (int i = 0; i < 9; i++) drawCell(i, num, next, accent); }
            else          { drawCell(c, num, next, accent); }
            drawScore(score);
          } else {
            Sound::error();
          }
        }
      }
      if (millis() - lastUi > 60) { drawTimeBar(1.0f - (float)el / DURATION, accent); lastUi = millis(); }
      delay(5);
    }
    return score;
  }

private:
  static constexpr int COLS = 3, CW = 86, CH = 52, GAP = 10;
  static constexpr int GX = (SCREEN_W - (COLS * CW + (COLS - 1) * GAP)) / 2;   // 21
  static constexpr int GY = 48;

  int cellX(int i) const { return GX + (i % COLS) * (CW + GAP); }
  int cellY(int i) const { return GY + (i / COLS) * (CH + GAP); }

  int cellAt(int x, int y) const {
    for (int i = 0; i < 9; i++)
      if (x >= cellX(i) && x < cellX(i) + CW && y >= cellY(i) && y < cellY(i) + CH) return i;
    return -1;
  }

  void drawCell(int i, int* num, int next, uint16_t accent) {
    int x = cellX(i), y = cellY(i);
    bool done = num[i] < next;
    uint16_t fill = done ? COL_BG : COL_CARD;
    M5.Display.fillRoundRect(x, y, CW, CH, 10, fill);
    if (!done) {
      char b[4]; snprintf(b, sizeof(b), "%d", num[i]);
      Ui::textCentered(M5.Display, b, x + CW / 2, y + CH / 2, num[i] == next ? accent : COL_TEXT, fill, 3);
    }
  }

  void shuffle(int* a) {
    for (int i = 0; i < 9; i++) a[i] = i + 1;
    for (int i = 8; i > 0; i--) { int j = esp_random() % (i + 1); int t = a[i]; a[i] = a[j]; a[j] = t; }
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
