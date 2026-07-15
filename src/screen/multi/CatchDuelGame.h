#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Catch Duel — split-screen, multiplayer only. Vertical split (P1 left, P2
// right). Each player has their own target dot in their half; tap it to score
// and it jumps. Most hits in 15 seconds wins. Scores are rotated to face each
// player; both halves are live at once (multi-touch).
class CatchDuelGame : public Game {
public:
  const char* title() const override { return "Catch Duel"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t /*color*/) const override {
    g.fillRect(cx - r, cy - r, r, 2 * r, COL_ACCENT);
    g.fillRect(cx, cy - r, r, 2 * r, COL_ACCENT2);
    g.fillCircle(cx - r / 2, cy, 3, COL_BG);
    g.fillCircle(cx + r / 2, cy, 3, COL_BG);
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
  static constexpr int MID = SCREEN_W / 2;
  static constexpr int R = 15;
  static constexpr uint16_t BG1 = rgb565(18, 26, 34);
  static constexpr uint16_t BG2 = rgb565(34, 26, 18);

  int t1x = 0, t1y = 0, t2x = 0, t2y = 0;

  void play(int& s1, int& s2) {
    M5.Display.fillScreen(COL_BG);
    M5.Display.fillRect(0, 0, MID, SCREEN_H, BG1);
    M5.Display.fillRect(MID, 0, SCREEN_W - MID, SCREEN_H, BG2);
    moveT1(); moveT2();
    drawTarget(t1x, t1y, COL_ACCENT, BG1);
    drawTarget(t2x, t2y, COL_ACCENT2, BG2);
    drawScore(1, s1);
    drawScore(2, s2);

    const uint32_t DUR = 15000;
    uint32_t start = millis(), lastUi = 0;
    for (;;) {
      M5.update();
      uint32_t el = millis() - start;
      if (el >= DUR) break;

      int n = M5.Touch.getCount();
      for (int i = 0; i < n; i++) {
        auto d = M5.Touch.getDetail(i);
        if (!d.wasPressed()) continue;
        if (d.x < MID) {
          int dx = d.x - t1x, dy = d.y - t1y;
          if (dx * dx + dy * dy <= R * R) {
            s1++; Sound::note(900, 25);
            drawTarget(t1x, t1y, BG1, BG1);
            moveT1();
            drawTarget(t1x, t1y, COL_ACCENT, BG1);
            drawScore(1, s1);
          }
        } else {
          int dx = d.x - t2x, dy = d.y - t2y;
          if (dx * dx + dy * dy <= R * R) {
            s2++; Sound::note(620, 25);
            drawTarget(t2x, t2y, BG2, BG2);
            moveT2();
            drawTarget(t2x, t2y, COL_ACCENT2, BG2);
            drawScore(2, s2);
          }
        }
      }
      if (millis() - lastUi > 80) { drawTime(1.0f - (float)el / DUR); lastUi = millis(); }
      delay(4);
    }
  }

  void moveT1() { t1x = rnd(34,        MID - R - 2);     t1y = rnd(R + 6, SCREEN_H - R - 6); }
  void moveT2() { t2x = rnd(MID + R + 2, SCREEN_W - 34); t2y = rnd(R + 6, SCREEN_H - R - 6); }

  void drawTarget(int x, int y, uint16_t col, uint16_t bg) {
    M5.Display.fillCircle(x, y, R, col);
    M5.Display.fillCircle(x, y, R - 5, bg);
    M5.Display.fillCircle(x, y, R - 9, col);
  }

  void drawScore(int who, int s) {
    char b[8];
    snprintf(b, sizeof(b), "%d", s);
    if (who == 1) { M5.Display.fillRect(0, SCREEN_H / 2 - 26, 30, 52, BG1); Ui::textRot(b, 16, SCREEN_H / 2, COL_ACCENT, 2, ANG_LEFT); }
    else          { M5.Display.fillRect(SCREEN_W - 30, SCREEN_H / 2 - 26, 30, 52, BG2); Ui::textRot(b, SCREEN_W - 16, SCREEN_H / 2, COL_ACCENT2, 2, ANG_RIGHT); }
  }

  void drawTime(float frac) {
    if (frac < 0) frac = 0;
    M5.Display.fillRect(MID - 2, 0, 4, SCREEN_H, COL_BG);
    M5.Display.fillRect(MID - 1, 0, 2, (int)(SCREEN_H * frac), COL_TEXT);
  }

  void intro() {
    M5.Display.fillScreen(COL_BG);
    Ui::textCentered(M5.Display, "CATCH DUEL", SCREEN_W / 2, 56, COL_TEXT, COL_BG, 3);
    Ui::textCentered(M5.Display, "Tap your dot - most hits wins", SCREEN_W / 2, 116, COL_TEXT, COL_BG, 1);
    Ui::textCentered(M5.Display, "15 seconds   P1 left   P2 right", SCREEN_W / 2, 150, COL_TEXT_DIM, COL_BG, 1);
    waitTap();
  }

  void showResult(int s1, int s2) {
    int w = (s1 > s2) ? 1 : (s2 > s1 ? 2 : 0);
    uint16_t col = (w == 1) ? COL_ACCENT : (w == 2 ? COL_ACCENT2 : COL_CARD);
    M5.Display.fillScreen(col);
    char b[24];
    if (w == 0) snprintf(b, sizeof(b), "TIE %d-%d", s1, s2);
    else        snprintf(b, sizeof(b), "P%d WINS  %d-%d", w, s1, s2);
    if (w == 0) Ui::textCentered(M5.Display, b, SCREEN_W / 2, SCREEN_H / 2, COL_BG, col, 2);
    else        Ui::textRot(b, (w == 1) ? SCREEN_W / 4 : SCREEN_W * 3 / 4, SCREEN_H / 2, COL_BG, 2, (w == 1) ? ANG_LEFT : ANG_RIGHT);
    ledWinner(w);
    Sound::ok();
    waitTap();
    Led::off();
  }

  static int rnd(int lo, int hi) { return lo + (int)(esp_random() % (uint32_t)(hi - lo)); }
};
