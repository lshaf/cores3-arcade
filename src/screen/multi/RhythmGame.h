#pragma once
#include <M5Unified.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Rhythm Tap (multiplayer base). The speaker plays a steady beat that quickens —
// tap in time. PERFECT/GOOD/MISS by how close your tap lands. 24 beats, then it
// ends. Score = timing points. Short session, so it plays in both modes.
class RhythmGame : public Game {
public:
  const char* title() const override { return "Rhythm Tap"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    g.drawCircle(cx, cy, r, color);
    g.drawCircle(cx, cy, r * 2 / 3, color);
    g.fillCircle(cx, cy, r / 3, color);
  }

protected:
  int playRound(uint16_t accent) override {
    const int BEATS = 24, CX = SCREEN_W / 2, CY = 132;
    int score = 0, beatIdx = 0;
    float interval = 680.0f;
    uint32_t start = millis();
    uint32_t nextBeat = start + 1000, prevBeat = 0, pulseAt = 0, fbUntil = 0;
    const char* fb = "";
    uint16_t fbc = COL_TEXT_DIM;

    M5.Display.fillScreen(COL_BG);
    Ui::textCentered(M5.Display, "TAP to the beat", SCREEN_W / 2, 44, COL_TEXT_DIM, COL_BG, 1);
    drawScore(score);

    for (;;) {
      M5.update();
      uint32_t now = millis();
      if (beatIdx >= BEATS && now > nextBeat) break;

      if (now >= nextBeat && beatIdx < BEATS) {
        Sound::note(880, 40);
        prevBeat = nextBeat; pulseAt = now; beatIdx++;
        interval *= 0.97f; if (interval < 320) interval = 320;
        nextBeat = now + (uint32_t)interval;
      }

      if (M5.Touch.getDetail().wasPressed()) {
        long d1 = (long)now - (long)prevBeat; if (d1 < 0) d1 = -d1;
        long d2 = (long)now - (long)nextBeat; if (d2 < 0) d2 = -d2;
        long err = d1 < d2 ? d1 : d2;
        if      (err < 110) { score += 2; fb = "PERFECT"; fbc = COL_GOOD; Sound::note(1300, 40); }
        else if (err < 230) { score += 1; fb = "GOOD";    fbc = COL_WARN; Sound::tap(); }
        else                {             fb = "MISS";    fbc = COL_BAD;  Sound::error(); }
        fbUntil = now + 350;
        drawScore(score);
      }

      // pulse ring: a disc that swells on each beat then settles
      int age = (int)(now - pulseAt);
      int rr  = (age >= 0 && age < 200) ? 58 - age * 36 / 200 : 22;
      M5.Display.fillRect(CX - 64, CY - 64, 128, 128, COL_BG);
      M5.Display.drawCircle(CX, CY, 58, COL_CARD);
      M5.Display.fillCircle(CX, CY, rr, accent);

      if (now < fbUntil) Ui::textCentered(M5.Display, fb, SCREEN_W / 2, 210, fbc, COL_BG, 2);
      else               M5.Display.fillRect(0, 198, SCREEN_W, 24, COL_BG);
      delay(8);
    }
    return score;
  }

private:
  void drawScore(int s) {
    M5.Display.fillRect(0, 9, 160, 24, COL_BG);
    char b[24]; snprintf(b, sizeof(b), "SCORE  %d", s);
    Ui::textLeft(M5.Display, b, 10, 21, COL_TEXT, COL_BG, 2);
  }
};
