#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Odd Duel — split-screen, multiplayer only. Each half hides one odd-shade tile;
// the first to tap THEIR odd tile scores, then both halves reshuffle. First to 7.
class OddDuelGame : public Game {
public:
  const char* title() const override { return "Odd Duel"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t) const override {
    g.fillRect(cx - r, cy - r, r - 1, 2 * r, COL_ACCENT);
    g.fillRect(cx + 1, cy - r, r - 1, 2 * r, COL_ACCENT2);
    g.fillCircle(cx - r / 2, cy + r / 2, 2, COL_BG);
    g.fillCircle(cx + r / 2, cy - r / 2, 2, COL_BG);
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
  static constexpr int MID = SCREEN_W / 2, COLS = 2, ROWS = 3, TILES = COLS * ROWS, GOAL = 7;
  static constexpr int TW = 56, TH = 56, GAP = 8, GY = 28;
  static constexpr uint16_t BG1 = rgb565(18, 26, 34), BG2 = rgb565(34, 26, 18);
  int _odd1 = 0, _odd2 = 0;
  uint16_t _base1 = 0, _oc1 = 0, _base2 = 0, _oc2 = 0;

  void play(int& s1, int& s2) {
    M5.Display.fillScreen(COL_BG);
    M5.Display.fillRect(0, 0, MID, SCREEN_H, BG1);
    M5.Display.fillRect(MID, 0, SCREEN_W - MID, SCREEN_H, BG2);
    newHalf(1); newHalf(2);
    drawHalf(1); drawHalf(2);
    drawScore(1, s1); drawScore(2, s2);

    for (;;) {
      M5.update();
      int n = M5.Touch.getCount();
      for (int i = 0; i < n; i++) {
        auto d = M5.Touch.getDetail(i);
        if (!d.wasPressed()) continue;
        if (d.x < MID) {
          if (tileAt(1, d.x, d.y) == _odd1) { s1++; Sound::note(900, 30); newHalf(1); drawHalf(1); drawScore(1, s1); }
        } else {
          if (tileAt(2, d.x, d.y) == _odd2) { s2++; Sound::note(620, 30); newHalf(2); drawHalf(2); drawScore(2, s2); }
        }
      }
      if (s1 >= GOAL || s2 >= GOAL) return;
      delay(4);
    }
  }

  int gx(int half) const { int gw = COLS * TW + (COLS - 1) * GAP; return half == 1 ? (MID - gw) / 2 : MID + (MID - gw) / 2; }
  int tileX(int half, int i) const { return gx(half) + (i % COLS) * (TW + GAP); }
  int tileY(int i) const { return GY + (i / COLS) * (TH + GAP); }

  int tileAt(int half, int x, int y) const {
    for (int i = 0; i < TILES; i++) {
      int tx = tileX(half, i), ty = tileY(i);
      if (x >= tx && x < tx + TW && y >= ty && y < ty + TH) return i;
    }
    return -1;
  }

  void newHalf(int half) {
    int r = 70 + esp_random() % 110, g = 70 + esp_random() % 110, b = 70 + esp_random() % 110;
    int d = 40;
    int rr = r, gg = g, bb = b;
    switch (esp_random() % 3) {
      case 0:  rr = (r + d > 230) ? r - d : r + d; break;
      case 1:  gg = (g + d > 230) ? g - d : g + d; break;
      default: bb = (b + d > 230) ? b - d : b + d; break;
    }
    if (half == 1) { _base1 = rgb565(r, g, b); _oc1 = rgb565(rr, gg, bb); _odd1 = esp_random() % TILES; }
    else           { _base2 = rgb565(r, g, b); _oc2 = rgb565(rr, gg, bb); _odd2 = esp_random() % TILES; }
  }

  void drawHalf(int half) {
    int odd = half == 1 ? _odd1 : _odd2;
    uint16_t base = half == 1 ? _base1 : _base2, oc = half == 1 ? _oc1 : _oc2;
    for (int i = 0; i < TILES; i++)
      M5.Display.fillRoundRect(tileX(half, i), tileY(i), TW, TH, 8, i == odd ? oc : base);
  }

  void drawScore(int who, int s) {
    char b[8]; snprintf(b, sizeof(b), "%d", s);
    if (who == 1) { M5.Display.fillRect(0, SCREEN_H / 2 - 26, 18, 52, BG1); Ui::textRot(b, 10, SCREEN_H / 2, COL_ACCENT, 2, ANG_LEFT); }
    else          { M5.Display.fillRect(SCREEN_W - 18, SCREEN_H / 2 - 26, 18, 52, BG2); Ui::textRot(b, SCREEN_W - 10, SCREEN_H / 2, COL_ACCENT2, 2, ANG_RIGHT); }
  }

  void intro() {
    M5.Display.fillScreen(COL_BG);
    Ui::textCentered(M5.Display, "ODD DUEL", SCREEN_W / 2, 48, COL_TEXT, COL_BG, 3);
    Ui::textCentered(M5.Display, "Tap the odd-coloured tile first", SCREEN_W / 2, 110, COL_TEXT, COL_BG, 1);
    Ui::textCentered(M5.Display, "first to 7   P1 left   P2 right", SCREEN_W / 2, 142, COL_TEXT_DIM, COL_BG, 1);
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
