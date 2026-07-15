#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Reaction Duel — split-screen, multiplayer only. Vertical split (P1 left, P2
// right). Both wait; when the screen turns GREEN the first to tap their half
// wins the round (tapping early hands it to the opponent). Best of 3. Each
// player's prompt is rotated to face them. Reads both fingers via multi-touch.
class ReactionDuelGame : public Game {
public:
  const char* title() const override { return "Reaction Duel"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t /*color*/) const override {
    g.fillRect(cx - r, cy - r, r, 2 * r, COL_ACCENT);
    g.fillRect(cx, cy - r, r, 2 * r, COL_ACCENT2);
    g.fillCircle(cx, cy, 4, COL_GOOD);
  }

  void run() override {
    intro();
    int p1 = 0, p2 = 0;
    while (p1 < 2 && p2 < 2) {
      int w = playRoundDuel();
      if (w == 1) p1++; else p2++;
      tally(w, p1, p2);
    }
    showWinner(p1 > p2 ? 1 : 2);
  }

protected:
  int playRound(uint16_t) override { return 0; }

private:
  static constexpr int MID = SCREEN_W / 2;

  int playRoundDuel() {
    // WAIT
    M5.Display.fillScreen(COL_BG);
    M5.Display.fillRect(0, 0, MID, SCREEN_H, COL_CARD);
    M5.Display.fillRect(MID, 0, SCREEN_W - MID, SCREEN_H, COL_CARD);
    M5.Display.drawFastVLine(MID, 0, SCREEN_H, COL_BG);
    Ui::textRot("WAIT", MID / 2, SCREEN_H / 2, COL_TEXT_DIM, 3, ANG_LEFT);
    Ui::textRot("WAIT", MID + MID / 2, SCREEN_H / 2, COL_TEXT_DIM, 3, ANG_RIGHT);

    uint32_t wait = 1200 + (esp_random() % 2200);
    uint32_t t0 = millis();
    while (millis() - t0 < wait) {
      M5.update();
      int n = M5.Touch.getCount();
      for (int i = 0; i < n; i++) {
        auto d = M5.Touch.getDetail(i);
        if (d.wasPressed()) { Sound::error(); return (d.x < MID) ? 2 : 1; }   // false start
      }
      delay(3);
    }

    // GREEN
    M5.Display.fillScreen(COL_GOOD);
    Ui::textRot("TAP!", MID / 2, SCREEN_H / 2, COL_BG, 4, ANG_LEFT);
    Ui::textRot("TAP!", MID + MID / 2, SCREEN_H / 2, COL_BG, 4, ANG_RIGHT);
    for (;;) {
      M5.update();
      int n = M5.Touch.getCount();
      for (int i = 0; i < n; i++) {
        auto d = M5.Touch.getDetail(i);
        if (d.wasPressed()) { Sound::ok(); return (d.x < MID) ? 1 : 2; }
      }
      delay(2);
    }
  }

  void tally(int w, int p1, int p2) {
    M5.Display.fillScreen(COL_BG);
    char b[24];
    snprintf(b, sizeof(b), "P%d wins the round", w);
    Ui::textCentered(M5.Display, b, SCREEN_W / 2, 90, (w == 1) ? COL_ACCENT : COL_ACCENT2, COL_BG, 2);
    snprintf(b, sizeof(b), "%d  -  %d", p1, p2);
    Ui::textCentered(M5.Display, b, SCREEN_W / 2, 140, COL_TEXT, COL_BG, 3);
    delayUpdate(1300);
  }

  void intro() {
    M5.Display.fillScreen(COL_BG);
    Ui::textCentered(M5.Display, "REACTION DUEL", SCREEN_W / 2, 56, COL_TEXT, COL_BG, 3);
    Ui::textCentered(M5.Display, "Tap when it turns GREEN", SCREEN_W / 2, 116, COL_GOOD, COL_BG, 2);
    Ui::textCentered(M5.Display, "first to tap wins - best of 3", SCREEN_W / 2, 150, COL_TEXT_DIM, COL_BG, 1);
    Ui::textCentered(M5.Display, "P1 left    P2 right", SCREEN_W / 2, 186, COL_TEXT_DIM, COL_BG, 1);
    waitTap();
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
