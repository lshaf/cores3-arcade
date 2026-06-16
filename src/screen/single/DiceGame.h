#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include <cmath>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Shake Dice — shake the CoreS3 to roll three six-sided dice. A toy: single-player
// only, no score / leaderboard (overrides run(), ranked() == false). Tap to exit.
class DiceGame : public Game {
public:
  const char* title() const override { return "Dice"; }
  bool ranked() const override { return false; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    g.fillRoundRect(cx - r, cy - r, 2 * r, 2 * r, 4, color);
    g.fillCircle(cx - r / 2, cy - r / 2, 2, COL_BG);
    g.fillCircle(cx + r / 2, cy + r / 2, 2, COL_BG);
    g.fillCircle(cx, cy, 2, COL_BG);
  }

  void run() override {
    if (!M5.Imu.isEnabled()) {
      M5.Display.fillScreen(COL_BG);
      Ui::textCentered(M5.Display, "IMU not available", SCREEN_W / 2, SCREEN_H / 2, COL_BAD, COL_BG, 2);
      delayUpdate(1500);
      return;
    }

    int d[3] = { 1, 4, 6 };
    M5.Display.fillScreen(COL_BG);
    Ui::textCentered(M5.Display, "SHAKE DICE", SCREEN_W / 2, 24, COL_ACCENT, COL_BG, 2);
    Ui::textCentered(M5.Display, "shake to roll    tap to exit", SCREEN_W / 2, SCREEN_H - 16, COL_TEXT_DIM, COL_BG, 1);
    drawDice(d);

    float pax = 0, pay = 0, paz = 0;
    bool have = false;
    uint32_t cooldown = 0;
    delay(160);   // let the launch tap lift

    for (;;) {
      M5.update();
      M5.Imu.update();
      if (M5.Touch.getDetail().wasReleased()) return;     // exit

      float ax = 0, ay = 0, az = 0;
      M5.Imu.getAccel(&ax, &ay, &az);
      float jerk = 0;
      if (have) { float dx = ax - pax, dy = ay - pay, dz = az - paz; jerk = sqrtf(dx * dx + dy * dy + dz * dz); }
      pax = ax; pay = ay; paz = az; have = true;

      if (jerk > 1.2f && millis() > cooldown) {            // a sharp shake -> roll
        roll(d);
        cooldown = millis() + 700;
      }
      delay(8);
    }
  }

protected:
  int playRound(uint16_t) override { return 0; }   // unused; run() is overridden

private:
  void roll(int* d) {
    uint32_t t0 = millis();
    while (millis() - t0 < 600) {                          // tumble
      M5.update();
      for (int i = 0; i < 3; i++) d[i] = 1 + esp_random() % 6;
      drawDice(d);
      delay(60);
    }
    for (int i = 0; i < 3; i++) d[i] = 1 + esp_random() % 6;
    drawDice(d);
    Sound::ok();
  }

  void drawDice(int* d) {
    const int s = 72, gap = 14;
    int x0 = (SCREEN_W - (3 * s + 2 * gap)) / 2;
    for (int i = 0; i < 3; i++) drawDie(x0 + i * (s + gap), 64, s, d[i]);

    M5.Display.fillRect(0, 158, SCREEN_W, 34, COL_BG);
    char b[24];
    snprintf(b, sizeof(b), "TOTAL  %d", d[0] + d[1] + d[2]);
    Ui::textCentered(M5.Display, b, SCREEN_W / 2, 174, COL_TEXT, COL_BG, 3);
  }

  void drawDie(int x, int y, int s, int v) {
    M5.Display.fillRoundRect(x, y, s, s, 10, COL_TEXT);
    const int o = s / 4, pr = 6;
    const uint16_t pip = COL_BG;
    int L = x + o, R = x + s - o, Cx = x + s / 2, T = y + o, B = y + s - o, Cy = y + s / 2;
    if (v == 1 || v == 3 || v == 5) M5.Display.fillCircle(Cx, Cy, pr, pip);
    if (v >= 2) { M5.Display.fillCircle(L, T, pr, pip); M5.Display.fillCircle(R, B, pr, pip); }
    if (v >= 4) { M5.Display.fillCircle(R, T, pr, pip); M5.Display.fillCircle(L, B, pr, pip); }
    if (v == 6) { M5.Display.fillCircle(L, Cy, pr, pip); M5.Display.fillCircle(R, Cy, pr, pip); }
  }
};
