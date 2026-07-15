#pragma once
#include <M5Unified.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Territory — split-screen, multiplayer only. Tap the cells in your half to claim
// them (they light up in your colour). Fill your half first, or hold the most when
// the 15s runs out. Both halves are live at once (multi-touch).
class TerritoryGame : public Game {
public:
  const char* title() const override { return "Territory"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t) const override {
    g.fillRect(cx - r, cy - r, r - 1, r - 1, COL_ACCENT);
    g.fillRect(cx - r, cy + 1, r - 1, r - 1, COL_ACCENT);
    g.fillRect(cx + 1, cy - r, r - 1, r - 1, COL_ACCENT2);
    g.fillRect(cx + 1, cy + 1, r - 1, r - 1, COL_CARD);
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
  static constexpr int MID = SCREEN_W / 2, COLS = 3, ROWS = 4, TOTAL = COLS * ROWS;
  static constexpr int CW = 40, CH = 42, GAP = 6, GY = 30;
  static constexpr uint16_t BG1 = rgb565(18, 26, 34), BG2 = rgb565(34, 26, 18);
  bool _c1[TOTAL], _c2[TOTAL];

  void play(int& s1, int& s2) {
    for (int i = 0; i < TOTAL; i++) { _c1[i] = false; _c2[i] = false; }
    M5.Display.fillScreen(COL_BG);
    M5.Display.fillRect(0, 0, MID, SCREEN_H, BG1);
    M5.Display.fillRect(MID, 0, SCREEN_W - MID, SCREEN_H, BG2);
    for (int i = 0; i < TOTAL; i++) { drawCell(1, i, false); drawCell(2, i, false); }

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
        if (d.x < MID) { int c = cellAt(1, d.x, d.y); if (c >= 0 && !_c1[c]) { _c1[c] = true; s1++; Sound::note(900, 18); drawCell(1, c, true); } }
        else           { int c = cellAt(2, d.x, d.y); if (c >= 0 && !_c2[c]) { _c2[c] = true; s2++; Sound::note(620, 18); drawCell(2, c, true); } }
      }
      if (s1 >= TOTAL || s2 >= TOTAL) break;
      if (millis() - lastUi > 80) { drawTime(1.0f - (float)el / DUR); lastUi = millis(); }
      delay(4);
    }
  }

  int gx(int half) const { int gw = COLS * CW + (COLS - 1) * GAP; return half == 1 ? (MID - gw) / 2 : MID + (MID - gw) / 2; }
  int cellX(int half, int i) const { return gx(half) + (i % COLS) * (CW + GAP); }
  int cellY(int i) const { return GY + (i / COLS) * (CH + GAP); }

  int cellAt(int half, int x, int y) const {
    for (int i = 0; i < TOTAL; i++) {
      int cx = cellX(half, i), cy = cellY(i);
      if (x >= cx && x < cx + CW && y >= cy && y < cy + CH) return i;
    }
    return -1;
  }

  void drawCell(int half, int i, bool claimed) {
    int x = cellX(half, i), y = cellY(i);
    uint16_t col = claimed ? (half == 1 ? COL_ACCENT : COL_ACCENT2) : COL_CARD;
    M5.Display.fillRoundRect(x, y, CW, CH, 8, col);
  }

  void drawTime(float frac) {
    if (frac < 0) frac = 0;
    M5.Display.fillRect(MID - 2, 0, 4, SCREEN_H, COL_BG);
    M5.Display.fillRect(MID - 1, 0, 2, (int)(SCREEN_H * frac), COL_TEXT);
  }

  void intro() {
    M5.Display.fillScreen(COL_BG);
    Ui::textCentered(M5.Display, "TERRITORY", SCREEN_W / 2, 48, COL_TEXT, COL_BG, 3);
    Ui::textCentered(M5.Display, "Tap your cells - claim the most", SCREEN_W / 2, 110, COL_TEXT, COL_BG, 1);
    Ui::textCentered(M5.Display, "15 seconds   P1 left   P2 right", SCREEN_W / 2, 142, COL_TEXT_DIM, COL_BG, 1);
    waitTap();
  }
  void showResult(int s1, int s2) {
    int w = (s1 > s2) ? 1 : (s2 > s1 ? 2 : 0);
    uint16_t col = (w == 1) ? COL_ACCENT : (w == 2 ? COL_ACCENT2 : COL_CARD);
    M5.Display.fillScreen(col);
    char b[24];
    if (w == 0) { snprintf(b, sizeof(b), "TIE %d-%d", s1, s2); Ui::textCentered(M5.Display, b, SCREEN_W / 2, SCREEN_H / 2, COL_BG, col, 2); }
    else        { snprintf(b, sizeof(b), "P%d WINS  %d-%d", w, s1, s2); Ui::textRot(b, (w == 1) ? SCREEN_W / 4 : SCREEN_W * 3 / 4, SCREEN_H / 2, COL_BG, 2, (w == 1) ? ANG_LEFT : ANG_RIGHT); }
    ledWinner(w);
    Sound::ok(); waitTap();
    Led::off();
  }
};
