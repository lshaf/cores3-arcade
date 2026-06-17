#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Stop the Bar (multiplayer base). A marker sweeps the track — tap to stop it in
// the green zone. Each hit shrinks the zone and speeds the sweep. As many hits as
// you can before the 20s timer. Score = hits. The single variant just sets the
// single attribute. Short session, so it plays in both modes.
class StopBarGame : public Game {
public:
  const char* title() const override { return "Stop Bar"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    g.drawRoundRect(cx - r, cy - 5, 2 * r, 10, 3, color);
    g.fillRect(cx + r / 4, cy - 5, r / 2, 10, COL_GOOD);   // green zone
    g.fillRect(cx - 2, cy - 8, 4, 16, color);              // marker
  }

protected:
  int playRound(uint16_t accent) override {
    const uint32_t DURATION = 20000;
    const int TX = 20, TW = SCREEN_W - 40, TY = 132, TH = 20;
    const int BANDY = TY - 18, BANDH = 56;

    M5Canvas band(&M5.Display);
    band.setPsram(true);
    bool haveBand = band.createSprite(SCREEN_W, BANDH);

    int   score = 0, zw = 60, zx = TX + (int)(esp_random() % (TW - zw));
    float mx = TX, v = 4.0f;

    M5.Display.fillScreen(COL_BG);
    drawScore(score);
    drawTimeBar(1.0f, accent);
    Ui::textCentered(M5.Display, "TAP in the green", SCREEN_W / 2, 70, COL_TEXT_DIM, COL_BG, 1);

    uint32_t start = millis(), lastUi = 0;
    for (;;) {
      M5.update();
      uint32_t el = millis() - start;
      if (el >= DURATION) break;

      mx += v;
      if (mx < TX)      { mx = TX;      v = -v; }
      if (mx > TX + TW) { mx = TX + TW; v = -v; }

      if (M5.Touch.getDetail().wasPressed()) {
        if ((int)mx >= zx && (int)mx <= zx + zw) {           // hit
          score++; Sound::note(900 + score * 15, 50); drawScore(score);
          zw = 60 - score * 3; if (zw < 16) zw = 16;
          zx = TX + (int)(esp_random() % (TW - zw));
          float sp = 4.0f + score * 0.25f; if (sp > 10) sp = 10;
          v = v > 0 ? sp : -sp;
        } else {
          Sound::error();
        }
      }

      if (haveBand) {
        band.fillScreen(COL_BG);
        band.fillRoundRect(TX, TY - BANDY, TW, TH, 6, COL_CARD);
        band.fillRoundRect(zx, TY - BANDY, zw, TH, 6, COL_GOOD);
        band.fillRect((int)mx - 2, TY - BANDY - 8, 5, TH + 16, accent);
        band.pushSprite(0, BANDY);
      }
      if (millis() - lastUi > 50) { drawTimeBar(1.0f - (float)el / DURATION, accent); lastUi = millis(); }
      delay(6);
    }
    return score;
  }

private:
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
