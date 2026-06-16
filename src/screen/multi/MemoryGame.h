#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Memory (Simon). Watch the growing sequence of pad flashes, then repeat it by
// tapping the pads in order. One mistake ends the round; the score is the number
// of sequences reproduced correctly (higher is better).
class MemoryGame : public Game {
public:
  const char* title() const override { return "Memory"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t /*color*/) const override {
    int q = r - 2, gap = 4;
    int lx = cx - gap / 2 - q, rx = cx + gap / 2;
    int ty = cy - gap / 2 - q, by = cy + gap / 2;
    g.fillRoundRect(lx, ty, q, q, 3, PAD_LIT[0]);
    g.fillRoundRect(rx, ty, q, q, 3, PAD_LIT[1]);
    g.fillRoundRect(lx, by, q, q, 3, PAD_LIT[2]);
    g.fillRoundRect(rx, by, q, q, 3, PAD_LIT[3]);
  }

protected:
  int playRound(uint16_t accent) override {
    uint8_t seq[64];
    int level = 0;

    M5.Display.fillScreen(COL_BG);
    for (int i = 0; i < 4; i++) drawPad(i, false);

    while (level < 64) {
      seq[level] = (uint8_t)(esp_random() % 4);
      int len = level + 1;

      drawHud(len, accent, "WATCH");
      delayUpdate(500);
      for (int i = 0; i < len; i++) flashPad(seq[i]);

      drawHud(len, accent, "YOUR TURN");
      bool ok = true;
      for (int i = 0; i < len; i++) {
        if (waitPad() != seq[i]) { ok = false; break; }
      }
      if (!ok) { Sound::error(); drawHud(len, COL_BAD, "WRONG!"); delayUpdate(900); break; }

      level++;
      delayUpdate(350);
    }
    return level;
  }

private:
  static constexpr uint16_t PAD_DIM[4] = {
    rgb565(90, 30, 30), rgb565(28, 80, 36), rgb565(30, 55, 95), rgb565(90, 78, 28) };
  static constexpr uint16_t PAD_LIT[4] = {
    rgb565(255, 70, 70), rgb565(70, 220, 90), rgb565(80, 150, 255), rgb565(240, 210, 70) };

  static constexpr int TOP = 44, GAP = 8;
  static constexpr int PW = (SCREEN_W - 3 * GAP) / 2;          // 148
  static constexpr int PH = (SCREEN_H - TOP - 3 * GAP) / 2;    // 86

  static int padX(int i) { return GAP + (i % 2) * (PW + GAP); }
  static int padY(int i) { return TOP + GAP + (i / 2) * (PH + GAP); }

  void drawPad(int i, bool lit) {
    M5.Display.fillRoundRect(padX(i), padY(i), PW, PH, 10, lit ? PAD_LIT[i] : PAD_DIM[i]);
  }

  void flashPad(int i) {
    static const float NOTE[4] = { 330.0f, 392.0f, 494.0f, 587.0f };   // a chord, one per pad
    Sound::note(NOTE[i], 240);
    drawPad(i, true);  delayUpdate(280);
    drawPad(i, false); delayUpdate(130);
  }

  int padAt(int x, int y) {
    for (int i = 0; i < 4; i++) {
      int px = padX(i), py = padY(i);
      if (x >= px && x < px + PW && y >= py && y < py + PH) return i;
    }
    return -1;
  }

  int waitPad() {
    for (;;) {
      M5.update();
      auto t = M5.Touch.getDetail();
      if (t.wasPressed()) {
        int p = padAt(t.x, t.y);
        if (p >= 0) { flashPad(p); return p; }
      }
      delay(5);
    }
  }

  void drawHud(int level, uint16_t accent, const char* prompt) {
    M5.Display.fillRect(0, 0, SCREEN_W, TOP - 4, COL_BG);
    char b[24];
    snprintf(b, sizeof(b), "LEVEL %d", level);
    Ui::textLeft(M5.Display, b, 10, 20, COL_TEXT, COL_BG, 2);
    Ui::textRight(M5.Display, prompt, SCREEN_W - 10, 20, accent, COL_BG, 2);
  }
};
