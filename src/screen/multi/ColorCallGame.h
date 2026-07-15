#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Color Call — split-screen, multiplayer only. A colour word shows on both halves
// (rotated to face each player). Tap your side only when the INK matches what the
// word says; tap on a mismatch and the point goes to your rival. First to 5.
class ColorCallGame : public Game {
public:
  const char* title() const override { return "Color Call"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t) const override {
    g.fillRect(cx - r, cy - r, r, 2 * r, COL_ACCENT);
    g.fillRect(cx, cy - r, r, 2 * r, COL_ACCENT2);
    g.fillRect(cx - r / 2, cy - 3, r, 6, rgb565(90, 220, 120));     // a colour swatch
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
    static const uint16_t COLS[4] = { rgb565(240, 90, 90), rgb565(90, 220, 120), rgb565(80, 150, 255), rgb565(240, 210, 70) };
    static const char*    NAMES[4] = { "RED", "GREEN", "BLUE", "YELLOW" };

    M5.Display.fillScreen(COL_BG);
    M5.Display.fillRect(0, 0, MID, SCREEN_H, BG1);
    M5.Display.fillRect(MID, 0, SCREEN_W - MID, SCREEN_H, BG2);
    drawScore(1, s1); drawScore(2, s2);

    int word, ink; bool match;
    newWord(word, ink, match);
    showWord(NAMES[word], COLS[ink]);

    for (;;) {
      M5.update();
      int n = M5.Touch.getCount();
      int who = 0;
      for (int i = 0; i < n; i++) { auto d = M5.Touch.getDetail(i); if (d.wasPressed()) { who = d.x < MID ? 1 : 2; break; } }
      if (who) {
        if (match) { if (who == 1) s1++; else s2++; Sound::note(who == 1 ? 900 : 620, 40); }
        else       { if (who == 1) s2++; else s1++; Sound::error(); }
        drawScore(1, s1); drawScore(2, s2);
        if (s1 >= GOAL || s2 >= GOAL) return;
        clearWord();
        newWord(word, ink, match); showWord(NAMES[word], COLS[ink]);
      }
      delay(4);
    }
  }

  void newWord(int& word, int& ink, bool& match) {
    word = esp_random() % 4;
    match = (esp_random() % 2 == 0);
    if (match) ink = word;
    else { do { ink = esp_random() % 4; } while (ink == word); }
  }

  void showWord(const char* s, uint16_t ink) {
    Ui::textRot(s, SCREEN_W / 4,     SCREEN_H / 2, ink, 3, ANG_LEFT);
    Ui::textRot(s, SCREEN_W * 3 / 4, SCREEN_H / 2, ink, 3, ANG_RIGHT);
  }
  void clearWord() {
    M5.Display.fillRect(SCREEN_W / 4 - 22,     16, 44, SCREEN_H - 32, BG1);
    M5.Display.fillRect(SCREEN_W * 3 / 4 - 22, 16, 44, SCREEN_H - 32, BG2);
  }

  void drawScore(int who, int s) {
    char b[8]; snprintf(b, sizeof(b), "%d", s);
    if (who == 1) { M5.Display.fillRect(0, 20, 26, 44, BG1); Ui::textRot(b, 13, 40, COL_ACCENT, 2, ANG_LEFT); }
    else          { M5.Display.fillRect(SCREEN_W - 26, 20, 26, 44, BG2); Ui::textRot(b, SCREEN_W - 13, 40, COL_ACCENT2, 2, ANG_RIGHT); }
  }

  void intro() {
    M5.Display.fillScreen(COL_BG);
    Ui::textCentered(M5.Display, "COLOR CALL", SCREEN_W / 2, 48, COL_TEXT, COL_BG, 3);
    Ui::textCentered(M5.Display, "Tap only if the ink matches the word", SCREEN_W / 2, 110, COL_TEXT, COL_BG, 1);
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
