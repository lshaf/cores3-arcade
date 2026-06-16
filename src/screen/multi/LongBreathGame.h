#pragma once
#include <M5Unified.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "helper/MicIn.h"
#include "core/Game.h"

// Long Breath — make one continuous sound (hum or blow) and hold it as long as
// you can on a single breath. The timer runs while you stay loud; it ends when
// you go quiet. Score = tenths of a second held.
class LongBreathGame : public Game {
public:
  const char* title() const override { return "Long Breath"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    g.drawCircle(cx, cy, r, color);
    g.drawCircle(cx, cy, r * 2 / 3, color);
    g.fillCircle(cx, cy, 2, color);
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

    M5.Display.fillScreen(COL_BG);
    Ui::textCentered(M5.Display, "Hold one long sound!", SCREEN_W / 2, 40, COL_TEXT, COL_BG, 2);
    Ui::textCentered(M5.Display, "make a sound to start", SCREEN_W / 2, SCREEN_H / 2, COL_TEXT_DIM, COL_BG, 1);

    // Wait for them to start (with a 6s timeout so it can't get stuck).
    uint32_t t0 = millis();
    while (mic.loudness() <= 700) {
      M5.update();
      if (millis() - t0 > 6000) { mic.end(); return 0; }
      delay(8);
    }

    M5.Display.fillRect(0, SCREEN_H / 2 - 40, SCREEN_W, 90, COL_BG);
    uint32_t start = millis(), quietSince = 0;
    int lastShown = -1;
    for (;;) {
      M5.update();
      float l = mic.loudness();
      if (l > 500) quietSince = 0;
      else {
        if (quietSince == 0) quietSince = millis();
        else if (millis() - quietSince > 400) break;
      }
      uint32_t held = millis() - start;
      if (held > 60000) break;                 // safety cap

      int tenths = held / 100;
      if (tenths != lastShown) { drawTime(tenths, accent); lastShown = tenths; }
      delay(15);
    }

    mic.end();
    Sound::ok();
    return (int)((millis() - start) / 100);
  }

private:
  void drawTime(int tenths, uint16_t accent) {
    M5.Display.fillRect(0, 90, SCREEN_W, 90, COL_BG);
    char b[16];
    snprintf(b, sizeof(b), "%d.%ds", tenths / 10, tenths % 10);
    Ui::textCentered(M5.Display, b, SCREEN_W / 2, 135, accent, COL_BG, 6);
  }
};
