#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Odd One Out (multiplayer base). A grid of identical tiles hides one in a
// slightly different shade — tap it. Each find packs in more tiles and shrinks
// the difference. Score = finds in 30s. Both modes; single variant sets single.
class OddOneGame : public Game {
public:
  const char* title() const override { return "Odd One Out"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    g.fillRoundRect(cx - r, cy - r, r - 1, r - 1, 2, COL_CARD_HI);
    g.fillRoundRect(cx + 1, cy - r, r - 1, r - 1, 2, COL_CARD_HI);
    g.fillRoundRect(cx - r, cy + 1, r - 1, r - 1, 2, color);          // the odd one
    g.fillRoundRect(cx + 1, cy + 1, r - 1, r - 1, 2, COL_CARD_HI);
  }

protected:
  int playRound(uint16_t accent) override {
    const uint32_t DURATION = 30000;
    int score = 0, cols, rows, odd;
    uint16_t base, oddc;
    newPuzzle(score, cols, rows, odd, base, oddc);

    M5.Display.fillScreen(COL_BG);
    drawScore(score);
    drawTimeBar(1.0f, accent);
    drawGrid(cols, rows, odd, base, oddc);

    uint32_t start = millis(), lastUi = 0;
    for (;;) {
      M5.update();
      uint32_t el = millis() - start;
      if (el >= DURATION) break;

      auto t = M5.Touch.getDetail();
      if (t.wasPressed() && t.y >= TOP) {
        int i = tileAt(t.x, t.y, cols, rows);
        if (i == odd) {
          score++; Sound::note(900, 30);
          newPuzzle(score, cols, rows, odd, base, oddc);
          M5.Display.fillRect(0, TOP, SCREEN_W, SCREEN_H - TOP, COL_BG);
          drawGrid(cols, rows, odd, base, oddc);
          drawScore(score);
        } else if (i >= 0) {
          Sound::error();
        }
      }
      if (millis() - lastUi > 60) { drawTimeBar(1.0f - (float)el / DURATION, accent); lastUi = millis(); }
      delay(5);
    }
    return score;
  }

private:
  static constexpr int TOP = 40, PAD = 10;

  void newPuzzle(int score, int& cols, int& rows, int& odd, uint16_t& base, uint16_t& oddc) {
    cols = 2 + score / 3; if (cols > 7) cols = 7;          // keep growing the grid as it ramps
    rows = cols;
    odd = esp_random() % (cols * rows);
    int r = 70 + esp_random() % 120, g = 70 + esp_random() % 120, b = 70 + esp_random() % 120;
    base = rgb565(r, g, b);
    int delta = 72 - score * 3; if (delta < 36) delta = 36;   // ...but never let the shade vanish
    int rr = r, gg = g, bb = b;
    switch (esp_random() % 3) {
      case 0:  rr = (r + delta > 240) ? r - delta : r + delta; break;
      case 1:  gg = (g + delta > 240) ? g - delta : g + delta; break;
      default: bb = (b + delta > 240) ? b - delta : b + delta; break;
    }
    oddc = rgb565(rr, gg, bb);
  }

  void drawGrid(int cols, int rows, int odd, uint16_t base, uint16_t oddc) {
    int tw = (SCREEN_W - 2 * PAD) / cols, th = (SCREEN_H - TOP - PAD) / rows;
    for (int i = 0; i < cols * rows; i++) {
      int x = PAD + (i % cols) * tw, y = TOP + (i / cols) * th;
      M5.Display.fillRoundRect(x + 2, y + 2, tw - 4, th - 4, 6, i == odd ? oddc : base);
    }
  }

  int tileAt(int x, int y, int cols, int rows) {
    int tw = (SCREEN_W - 2 * PAD) / cols, th = (SCREEN_H - TOP - PAD) / rows;
    int c = (x - PAD) / tw, r = (y - TOP) / th;
    if (c < 0 || c >= cols || r < 0 || r >= rows) return -1;
    return r * cols + c;
  }

  void drawScore(int s) {
    M5.Display.fillRect(0, 9, 160, 24, COL_BG);
    char b[24]; snprintf(b, sizeof(b), "FOUND  %d", s);
    Ui::textLeft(M5.Display, b, 10, 21, COL_TEXT, COL_BG, 2);
  }
  void drawTimeBar(float f, uint16_t c) {
    if (f < 0) f = 0; if (f > 1) f = 1;
    M5.Display.fillRect(0, 0, SCREEN_W, 6, COL_CARD);
    M5.Display.fillRect(0, 0, (int)(SCREEN_W * f), 6, c);
  }
};
