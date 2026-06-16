#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Math Blitz. Solve as many multiple-choice arithmetic problems as you can in
// 20 seconds; the score is the number answered correctly (higher is better).
class MathGame : public Game {
public:
  const char* title() const override { return "Math Blitz"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    int t = r / 3;                                                   // bar thickness -> a "+"
    g.fillRoundRect(cx - r, cy - t / 2, 2 * r, t, t / 2, color);     // horizontal
    g.fillRoundRect(cx - t / 2, cy - r, t, 2 * r, t / 2, color);     // vertical
  }

protected:
  int playRound(uint16_t accent) override {
    const uint32_t DURATION = 20000;
    int  opts[4], correct;
    char q[16];
    int  score = 0;

    newQuestion(q, opts, correct);
    M5.Display.fillScreen(COL_BG);
    drawScore(score);
    drawTimeBar(1.0f, accent);
    drawQuestion(q, opts, accent);

    uint32_t start = millis(), lastUi = 0;
    for (;;) {
      M5.update();
      uint32_t el = millis() - start;
      if (el >= DURATION) break;

      auto t = M5.Touch.getDetail();
      if (t.wasPressed()) {
        int b = btnAt(t.x, t.y);
        if (b >= 0) {
          if (b == correct) { score++; Sound::ok();    flashBtn(b, COL_GOOD); }
          else              {          Sound::error(); flashBtn(b, COL_BAD);  }
          newQuestion(q, opts, correct);
          drawQuestion(q, opts, accent);
          drawScore(score);
        }
      }
      if (millis() - lastUi > 50) { drawTimeBar(1.0f - (float)el / DURATION, accent); lastUi = millis(); }
      delay(5);
    }
    return score;
  }

private:
  static constexpr int Q_Y   = 66;
  static constexpr int B_TOP = 100;
  static constexpr int OUTER = 12, GAP = 12;
  static constexpr int BW = (SCREEN_W - 2 * OUTER - GAP) / 2;      // 142
  static constexpr int BH = (SCREEN_H - B_TOP - 8 - GAP) / 2;      // 60

  static int btnX(int i) { return OUTER + (i % 2) * (BW + GAP); }
  static int btnY(int i) { return B_TOP + (i / 2) * (BH + GAP); }

  void newQuestion(char* q, int* opts, int& correct) {
    int op = esp_random() % 3, a, b, ans;
    if (op == 0)      { a = 1 + esp_random() % 20; b = 1 + esp_random() % 20; ans = a + b; snprintf(q, 16, "%d + %d", a, b); }
    else if (op == 1) { a = 1 + esp_random() % 20; b = 1 + esp_random() % a;  ans = a - b; snprintf(q, 16, "%d - %d", a, b); }
    else              { a = 2 + esp_random() % 9;  b = 2 + esp_random() % 9;  ans = a * b; snprintf(q, 16, "%d x %d", a, b); }

    opts[0] = ans;
    int n = 1;
    while (n < 4) {
      int d = ans + (int)(esp_random() % 9) - 4;
      if (d < 0) d = ans + 1 + (int)(esp_random() % 5);
      bool dup = false;
      for (int k = 0; k < n; k++) if (opts[k] == d) dup = true;
      if (!dup) opts[n++] = d;
    }
    for (int i = 3; i > 0; i--) {                 // Fisher-Yates shuffle
      int j = esp_random() % (i + 1);
      int tmp = opts[i]; opts[i] = opts[j]; opts[j] = tmp;
    }
    correct = 0;
    for (int i = 0; i < 4; i++) if (opts[i] == ans) { correct = i; break; }
  }

  void drawQuestion(const char* q, const int* opts, uint16_t accent) {
    M5.Display.fillRect(0, 34, SCREEN_W, B_TOP - 34, COL_BG);
    Ui::textCentered(M5.Display, q, SCREEN_W / 2, Q_Y, accent, COL_BG, 4);
    for (int i = 0; i < 4; i++) drawBtn(i, opts[i], COL_CARD);
  }

  void drawBtn(int i, int value, uint16_t fill) {
    M5.Display.fillRoundRect(btnX(i), btnY(i), BW, BH, 12, fill);
    char b[12];
    snprintf(b, sizeof(b), "%d", value);
    Ui::textCentered(M5.Display, b, btnX(i) + BW / 2, btnY(i) + BH / 2, COL_TEXT, fill, 3);
  }

  void flashBtn(int i, uint16_t col) {
    M5.Display.fillRoundRect(btnX(i), btnY(i), BW, BH, 12, col);
    delayUpdate(160);
  }

  int btnAt(int x, int y) {
    for (int i = 0; i < 4; i++) {
      int bx = btnX(i), by = btnY(i);
      if (x >= bx && x < bx + BW && y >= by && y < by + BH) return i;
    }
    return -1;
  }

  void drawScore(int s) {
    M5.Display.fillRect(0, 9, 160, 24, COL_BG);
    char b[24];
    snprintf(b, sizeof(b), "SCORE  %d", s);
    Ui::textLeft(M5.Display, b, 10, 21, COL_TEXT, COL_BG, 2);
  }

  void drawTimeBar(float frac, uint16_t col) {
    if (frac < 0) frac = 0;
    if (frac > 1) frac = 1;
    M5.Display.fillRect(0, 0, SCREEN_W, 6, COL_CARD);
    M5.Display.fillRect(0, 0, (int)(SCREEN_W * frac), 6, col);
  }
};
