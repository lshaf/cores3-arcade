#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "helper/MicIn.h"
#include "core/Game.h"

// Balloon — blow into the mic to inflate the balloon; stop (go quiet) to tie it
// off and keep its size as your score. But it pops at a hidden size... push your
// luck. Score = size banked (0 if it pops).
class BalloonGame : public Game {
public:
  const char* title() const override { return "Balloon"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    g.fillCircle(cx, cy - 2, r - 2, color);
    g.fillTriangle(cx - 3, cy + r - 4, cx + 3, cy + r - 4, cx, cy + r, color);   // knot
  }

protected:
  int playRound(uint16_t accent) override {
    MicIn mic;
    if (!mic.begin()) {
      M5.Display.fillScreen(COL_BG);
      Ui::textCentered(M5.Display, "mic not available", SCREEN_W / 2, SCREEN_H / 2, COL_BAD, COL_BG, 2);
      delayUpdate(1300);
      mic.end();
      return 0;
    }

    const int CX = SCREEN_W / 2, CY = 132;
    int popR = 58 + (int)(esp_random() % 56);   // hidden pop radius 58..113
    float r = 12;

    M5.Display.fillScreen(COL_BG);
    Ui::textCentered(M5.Display, "Blow to inflate", SCREEN_W / 2, 18, COL_TEXT, COL_BG, 2);
    Ui::textCentered(M5.Display, "stop to keep it!", SCREEN_W / 2, 226, COL_TEXT_DIM, COL_BG, 1);
    drawBalloon(CX, CY, (int)r, accent);

    bool popped = false;
    uint32_t quietSince = 0;
    for (;;) {
      M5.update();
      float l = mic.loudness();
      if (l > 700) {                              // blowing -> grow
        quietSince = 0;
        float nr = r + (l - 700) * 0.0009f + 0.18f;
        if ((int)nr != (int)r) drawBalloon(CX, CY, (int)nr, accent);
        r = nr;
        if (r >= popR) { popped = true; break; }
      } else {                                    // quiet -> count toward banking
        if (quietSince == 0) quietSince = millis();
        else if (millis() - quietSince > 600) break;
      }
      delay(8);
    }

    mic.end();
    if (popped) {
      Sound::error();
      M5.Display.fillScreen(COL_BAD);
      Ui::textCentered(M5.Display, "POP!", SCREEN_W / 2, SCREEN_H / 2, COL_BG, COL_BAD, 5);
      delayUpdate(1100);
      return 0;
    }
    Sound::ok();
    M5.Display.fillScreen(COL_BG);
    char b[24];
    snprintf(b, sizeof(b), "SIZE  %d", (int)r);
    Ui::textCentered(M5.Display, b, SCREEN_W / 2, SCREEN_H / 2, COL_GOOD, COL_BG, 3);
    delayUpdate(900);
    return (int)r;
  }

private:
  void drawBalloon(int cx, int cy, int r, uint16_t col) {
    M5.Display.fillCircle(cx, cy, r, col);                      // grows over itself
    M5.Display.fillCircle(cx - r / 3, cy - r / 3, r / 6 + 1, COL_TEXT);   // highlight
  }
};
