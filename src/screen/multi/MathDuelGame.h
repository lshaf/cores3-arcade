#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Math Duel — split-screen, multiplayer only. The same equation shows on both
// halves (rotated to face each player). If the sum is CORRECT, the first to tap
// their half scores; tap when it's WRONG and the point goes to your rival. First
// to 5 wins.
class MathDuelGame : public Game {
public:
  const char* title() const override { return "Math Duel"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t) const override {
    g.fillRect(cx - r, cy - r, r, 2 * r, COL_ACCENT);
    g.fillRect(cx, cy - r, r, 2 * r, COL_ACCENT2);
    g.fillRect(cx - 8, cy - 2, 16, 4, COL_BG);          // a '+' across the split
    g.fillRect(cx - 2, cy - 8, 4, 16, COL_BG);
  }

  void run() override {
    intro();
    countdown(COL_TEXT, "READY");
    int s1 = 0, s2 = 0;
    play(s1, s2);
    showResult(s1, s2);
  }

protected:
  int playRound(uint16_t) override { return 0; }

private:
  static constexpr int MID = SCREEN_W / 2, GOAL = 5;
  static constexpr uint16_t BG1 = rgb565(18, 26, 34), BG2 = rgb565(34, 26, 18);

  void play(int& s1, int& s2) {
    M5.Display.fillScreen(COL_BG);
    M5.Display.fillRect(0, 0, MID, SCREEN_H, BG1);
    M5.Display.fillRect(MID, 0, SCREEN_W - MID, SCREEN_H, BG2);
    drawScore(1, s1); drawScore(2, s2);

    int a, b, c; bool correct;
    newEq(a, b, c, correct); showEq(a, b, c);

    for (;;) {
      M5.update();
      int n = M5.Touch.getCount();
      int who = 0;
      for (int i = 0; i < n; i++) { auto d = M5.Touch.getDetail(i); if (d.wasPressed()) { who = d.x < MID ? 1 : 2; break; } }
      if (who) {
        if (correct) { if (who == 1) s1++; else s2++; Sound::note(who == 1 ? 900 : 620, 40); }
        else         { if (who == 1) s2++; else s1++; Sound::error(); }   // wrong tap -> rival point
        drawScore(1, s1); drawScore(2, s2);
        if (s1 >= GOAL || s2 >= GOAL) return;
        clearEq();
        newEq(a, b, c, correct); showEq(a, b, c);
      }
      delay(4);
    }
  }

  void newEq(int& a, int& b, int& c, bool& correct) {
    a = 2 + esp_random() % 9; b = 2 + esp_random() % 9;
    int real = a + b;
    correct = (esp_random() % 2 == 0);
    int off = (1 + esp_random() % 3) * ((esp_random() % 2) ? 1 : -1);
    c = correct ? real : real + off;
    if (c < 0) c = real + 2;
  }

  void showEq(int a, int b, int c) {
    char s[16]; snprintf(s, sizeof(s), "%d+%d=%d", a, b, c);
    Ui::textRot(s, SCREEN_W / 4,     SCREEN_H / 2, COL_TEXT, 3, ANG_LEFT);
    Ui::textRot(s, SCREEN_W * 3 / 4, SCREEN_H / 2, COL_TEXT, 3, ANG_RIGHT);
  }
  void clearEq() {
    M5.Display.fillRect(SCREEN_W / 4 - 20,     16, 40, SCREEN_H - 32, BG1);
    M5.Display.fillRect(SCREEN_W * 3 / 4 - 20, 16, 40, SCREEN_H - 32, BG2);
  }

  void drawScore(int who, int s) {
    char b[8]; snprintf(b, sizeof(b), "%d", s);
    if (who == 1) { M5.Display.fillRect(0, 20, 26, 44, BG1); Ui::textRot(b, 13, 40, COL_ACCENT, 2, ANG_LEFT); }
    else          { M5.Display.fillRect(SCREEN_W - 26, 20, 26, 44, BG2); Ui::textRot(b, SCREEN_W - 13, 40, COL_ACCENT2, 2, ANG_RIGHT); }
  }

  void intro() {
    M5.Display.fillScreen(COL_BG);
    Ui::textCentered(M5.Display, "MATH DUEL", SCREEN_W / 2, 48, COL_TEXT, COL_BG, 3);
    Ui::textCentered(M5.Display, "Tap your side if the sum is RIGHT", SCREEN_W / 2, 110, COL_TEXT, COL_BG, 1);
    Ui::textCentered(M5.Display, "wrong tap = point to rival   first to 5", SCREEN_W / 2, 142, COL_TEXT_DIM, COL_BG, 1);
    waitTap();
  }
  void showResult(int s1, int s2) {
    int w = s1 > s2 ? 1 : 2;
    uint16_t col = w == 1 ? COL_ACCENT : COL_ACCENT2;
    M5.Display.fillScreen(col);
    char b[24]; snprintf(b, sizeof(b), "P%d WINS  %d-%d", w, s1, s2);
    Ui::textRot(b, w == 1 ? SCREEN_W / 4 : SCREEN_W * 3 / 4, SCREEN_H / 2, COL_BG, 2, w == 1 ? ANG_LEFT : ANG_RIGHT);
    ledWinner(w);
    Sound::ok(); waitTap();
    Led::off();
  }
};
