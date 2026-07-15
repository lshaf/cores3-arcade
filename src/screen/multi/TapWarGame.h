#pragma once
#include <M5Unified.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Tap War — split-screen, multiplayer only. Vertical split: P1 taps the LEFT
// half, P2 the RIGHT half. Every tap pushes the dividing line toward the
// opponent; first to push it off their edge wins. Reads both fingers at once.
// Each player's text is rotated to face them. run() is overridden (no score).
class TapWarGame : public Game {
public:
  const char* title() const override { return "Tap War"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t /*color*/) const override {
    g.fillRect(cx - r, cy - r, r, 2 * r, COL_ACCENT);        // left
    g.fillRect(cx, cy - r, r, 2 * r, COL_ACCENT2);           // right
    g.drawFastVLine(cx, cy - r, 2 * r, COL_BG);
  }

  void run() override {
    M5.Display.fillScreen(COL_BG);
    Ui::textCentered(M5.Display, "TAP WAR", SCREEN_W / 2, 54, COL_TEXT, COL_BG, 4);
    Ui::textCentered(M5.Display, "P1 taps LEFT   P2 taps RIGHT", SCREEN_W / 2, 120, COL_TEXT, COL_BG, 1);
    Ui::textCentered(M5.Display, "push the line across to win", SCREEN_W / 2, 150, COL_TEXT_DIM, COL_BG, 1);
    waitTap();

    countdown(COL_TEXT, "READY");
    int winner = play();
    showWinner(winner);
  }

protected:
  int playRound(uint16_t) override { return 0; }

private:
  static constexpr int MID = SCREEN_W / 2;

  int play() {
    const int STEP = 4;
    int divX = MID;

    M5.Display.fillRect(0, 0, divX, SCREEN_H, COL_ACCENT);
    M5.Display.fillRect(divX, 0, SCREEN_W - divX, SCREEN_H, COL_ACCENT2);
    Ui::textRot("P1", 22, SCREEN_H / 2, COL_BG, 2, ANG_LEFT);
    Ui::textRot("P2", SCREEN_W - 22, SCREEN_H / 2, COL_BG, 2, ANG_RIGHT);

    for (;;) {
      M5.update();
      int n = M5.Touch.getCount();
      for (int i = 0; i < n; i++) {
        auto d = M5.Touch.getDetail(i);
        if (!d.wasPressed()) continue;
        if (d.x < MID) {                                   // P1 pushes right
          int nd = divX + STEP; if (nd > SCREEN_W) nd = SCREEN_W;
          M5.Display.fillRect(divX, 0, nd - divX, SCREEN_H, COL_ACCENT);
          divX = nd; Sound::note(900, 16);
          if (divX >= SCREEN_W) return 1;
        } else {                                           // P2 pushes left
          int nd = divX - STEP; if (nd < 0) nd = 0;
          M5.Display.fillRect(nd, 0, divX - nd, SCREEN_H, COL_ACCENT2);
          divX = nd; Sound::note(520, 16);
          if (divX <= 0) return 2;
        }
      }
      delay(3);
    }
  }

  void showWinner(int w) {
    uint16_t col = (w == 1) ? COL_ACCENT : COL_ACCENT2;
    M5.Display.fillScreen(col);
    char b[20];
    snprintf(b, sizeof(b), "PLAYER %d WINS", w);
    int cx = (w == 1) ? SCREEN_W / 4 : SCREEN_W * 3 / 4;
    Ui::textRot(b, cx, SCREEN_H / 2, COL_BG, 2, (w == 1) ? ANG_LEFT : ANG_RIGHT);
    ledWinner(w);
    Sound::ok();
    waitTap();
    Led::off();
  }
};
