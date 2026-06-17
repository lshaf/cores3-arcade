#pragma once
#include <M5Unified.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Stack (multiplayer base). A block slides across the top of the tower — tap to
// drop it. Only the part overlapping the block below survives, so each floor can
// get narrower; a perfect drop wins a little width back. Miss the stack entirely
// and it's over. It speeds up as you climb. Score = floors stacked. The whole
// frame is drawn into an off-screen canvas and blitted once, so it never
// flickers. The single-player variant just sets the single attribute.
class StackGame : public Game {
public:
  const char* title() const override { return "Stack"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    int hb = (2 * r) / 3;                              // three stacked bars
    g.fillRect(cx - r,     cy + r - hb, 2 * r,      hb - 1, color);
    g.fillRect(cx - r + 3, cy - 4,      2 * r - 6,  hb - 1, COL_ACCENT2);
    g.fillRect(cx - r + 6, cy - r,      2 * r - 12, hb - 1, COL_GOOD);
  }

protected:
  int playRound(uint16_t accent) override {
    const int BH = 14, BOTTOM = 4, PERFECT = 4;        // shorter blocks

    M5Canvas cv(&M5.Display);
    cv.setPsram(true);
    if (!cv.createSprite(SCREEN_W, SCREEN_H)) {
      M5.Display.fillScreen(COL_BG);
      Ui::textCentered(M5.Display, "out of memory", SCREEN_W / 2, SCREEN_H / 2, COL_BAD, COL_BG, 2);
      delayUpdate(1200);
      return 0;
    }

    _rn = 0;
    int topW = 120, topX = (SCREEN_W - topW) / 2;
    pushBlock(topX, topW, 0);                          // the base block
    int stacked = 0, colorIdx = 1;
    float ax = 0, vx = 3.4f;

    M5.Display.fillScreen(COL_BG);
    for (;;) {
      M5.update();

      ax += vx;                                        // slide the active block
      if (ax < 0)                       { ax = 0;                 vx = -vx; }
      if (ax + topW > SCREEN_W)         { ax = SCREEN_W - topW;   vx = -vx; }

      bool over = false;
      if (M5.Touch.getDetail().wasPressed()) {
        int off  = (int)ax - topX;
        int aoff = off < 0 ? -off : off;               // misalignment vs block below
        if (aoff >= topW) {
          over = true;                                 // no overlap -> game over
        } else if (aoff <= PERFECT) {
          topW = topW + 6 > 150 ? 150 : topW + 6;      // perfect: keep x, win a little width back
          Sound::note(1100 + stacked * 8, 50);
          pushBlock(topX, topW, colorIdx);
          colorIdx++; stacked++;
        } else {
          topX = (int)ax > topX ? (int)ax : topX;      // trim the overhang
          topW = topW - aoff;
          Sound::tap();
          pushBlock(topX, topW, colorIdx);
          colorIdx++; stacked++;
        }
        if (!over) {
          float spd = 3.4f + (stacked / 5) * 0.8f;     // a touch faster, +a step every 5 floors
          ax = 0; vx = spd > 11 ? 11 : spd;
        }
      }

      // ---- render: floor pinned to the bottom, only the last few blocks shown ----
      cv.fillScreen(COL_BG);
      char hud[24];
      snprintf(hud, sizeof(hud), "FLOORS  %d", stacked);
      Ui::textLeft(cv, hud, 10, 16, COL_TEXT, COL_BG, 2);
      for (int k = 0; k < _rn; k++) {                  // k=0 newest (on top) .. oldest (bottom)
        int idx = _rn - 1 - k;
        int y = SCREEN_H - BOTTOM - BH * (_rn - k);     // oldest visible block sits on the bottom
        cv.fillRect(_rx[idx], y, _rw[idx], BH - 2, blockColor(_rc[idx]));
      }
      int activeY = SCREEN_H - BOTTOM - BH * (_rn + 1); // the moving block rides on top
      cv.fillRect((int)ax, activeY, topW, BH - 2, blockColor(colorIdx));
      cv.pushSprite(0, 0);

      if (over) {
        Sound::error();
        Ui::textCentered(M5.Display, "GAME OVER", SCREEN_W / 2, SCREEN_H / 2, COL_BAD, COL_CARD, 3);
        delayUpdate(1200);
        break;
      }
      delay(8);
    }
    return stacked;
  }

private:
  static constexpr int VIS = 4;                        // only the last 4 blocks are shown
  int16_t _rx[VIS], _rw[VIS];
  uint8_t _rc[VIS];
  int     _rn = 0;

  void pushBlock(int x, int w, int idx) {
    if (_rn < VIS) { _rx[_rn] = x; _rw[_rn] = w; _rc[_rn] = idx; _rn++; return; }
    for (int i = 1; i < VIS; i++) { _rx[i - 1] = _rx[i]; _rw[i - 1] = _rw[i]; _rc[i - 1] = _rc[i]; }
    _rx[VIS - 1] = x; _rw[VIS - 1] = w; _rc[VIS - 1] = idx;
  }

  static uint16_t blockColor(int idx) {
    static const uint16_t pal[6] = {
      rgb565( 80, 200, 255), rgb565( 90, 220, 120), rgb565(240, 200,  70),
      rgb565(255, 165,  70), rgb565(233, 100,  80), rgb565(150, 120, 240) };
    return pal[idx % 6];
  }
};
