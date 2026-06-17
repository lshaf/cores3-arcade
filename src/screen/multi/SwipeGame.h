#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Swipe Rush (multiplayer base). A big arrow points up / down / left / right —
// flick that way before the 20s timer runs out and a new arrow appears. As many
// correct swipes as you can. Score = correct swipes (higher is better). The
// single-player variant in screen/single just sets the single attribute.
class SwipeGame : public Game {
public:
  const char* title() const override { return "Swipe Rush"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    drawArrow(g, cx, cy, r, 3, color);          // a right-pointing arrow
  }

protected:
  int playRound(uint16_t accent) override {
    const uint32_t DURATION = 20000;            // ms per round
    int score = 0;
    int dir = esp_random() % 4;

    M5.Display.fillScreen(COL_BG);
    drawScore(score);
    drawTimeBar(1.0f, accent);
    showArrow(dir, accent);

    uint32_t start = millis(), lastUi = 0;
    bool sw = false;
    int  sx = 0, sy = 0;
    for (;;) {
      M5.update();
      uint32_t el = millis() - start;
      if (el >= DURATION) break;

      auto t = M5.Touch.getDetail();
      if (t.wasPressed()) { sw = true; sx = t.x; sy = t.y; }
      else if (t.wasReleased() && sw) {
        sw = false;
        int dx = t.x - sx, dy = t.y - sy;
        if (abs(dx) < 30 && abs(dy) < 30) { delay(5); continue; }   // a tap, not a swipe
        int sd = (abs(dx) > abs(dy)) ? (dx > 0 ? 3 : 2) : (dy > 0 ? 1 : 0);
        if (sd == dir) {
          score++; Sound::tap(); drawScore(score);
          int nd; do { nd = esp_random() % 4; } while (nd == dir);   // always a fresh arrow
          dir = nd; showArrow(dir, accent);
        } else {
          Sound::error();
          showArrow(dir, COL_BAD);             // flash the right way in red
          delayUpdate(140);
          showArrow(dir, accent);
        }
      }
      if (millis() - lastUi > 50) { drawTimeBar(1.0f - (float)el / DURATION, accent); lastUi = millis(); }
      delay(5);
    }
    return score;
  }

private:
  static constexpr int ACX = SCREEN_W / 2, ACY = 138, AS = 62;

  // A chunky arrow centred on (cx,cy). dir: 0 up, 1 down, 2 left, 3 right.
  static void drawArrow(LovyanGFX& g, int cx, int cy, int s, int dir, uint16_t col) {
    int ux = (dir == 3) - (dir == 2);            // unit direction
    int uy = (dir == 1) - (dir == 0);
    int hl = s * 4 / 5, hw = s * 3 / 5, sw = s * 2 / 5;
    int tipx = cx + ux * s,        tipy = cy + uy * s;          // arrow tip
    int bx   = cx + ux * (s - hl), by   = cy + uy * (s - hl);   // head base centre
    int px = -uy, py = ux;                                      // perpendicular
    g.fillTriangle(tipx, tipy, bx + px * hw, by + py * hw, bx - px * hw, by - py * hw, col);
    int tailx = cx - ux * s, taily = cy - uy * s;
    if (ux == 0) {                                              // vertical shaft
      int ylo = taily < by ? taily : by, yhi = taily < by ? by : taily;
      g.fillRect(cx - sw / 2, ylo, sw, yhi - ylo, col);
    } else {                                                    // horizontal shaft
      int xlo = tailx < bx ? tailx : bx, xhi = tailx < bx ? bx : tailx;
      g.fillRect(xlo, cy - sw / 2, xhi - xlo, sw, col);
    }
  }

  void showArrow(int dir, uint16_t col) {
    M5.Display.fillRect(ACX - AS - 8, ACY - AS - 8, 2 * (AS + 8), 2 * (AS + 8), COL_BG);
    drawArrow(M5.Display, ACX, ACY, AS, dir, col);
  }

  void drawScore(int s) {
    M5.Display.fillRect(0, 9, 160, 24, COL_BG);
    char b[24];
    snprintf(b, sizeof(b), "SCORE  %d", s);
    Ui::textLeft(M5.Display, b, 10, 21, COL_TEXT, COL_BG, 2);
  }

  void drawTimeBar(float frac, uint16_t col) {
    if (frac < 0) frac = 0;
    if (frac > 1) frac = 1;
    M5.Display.fillRect(0, 0, SCREEN_W, 6, COL_CARD);
    M5.Display.fillRect(0, 0, (int)(SCREEN_W * frac), 6, col);
  }
};
