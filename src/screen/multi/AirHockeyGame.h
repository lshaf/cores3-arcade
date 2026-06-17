#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include <cmath>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Air Hockey — split-screen, multiplayer only. Drag your mallet in your half;
// knock the puck past your rival's edge to score. First to 7 wins. Both mallets
// move at once (multi-touch); scores face each player.
class AirHockeyGame : public Game {
public:
  const char* title() const override { return "Air Hockey"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t) const override {
    g.fillRect(cx - r, cy - r, r, 2 * r, COL_ACCENT);
    g.fillRect(cx, cy - r, r, 2 * r, COL_ACCENT2);
    g.fillCircle(cx, cy, 3, COL_TEXT);                  // the puck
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
  static constexpr int MID = SCREEN_W / 2, PR = 7, PAD = 19, GOAL = 7;
  static constexpr uint16_t BG1 = rgb565(18, 26, 34), BG2 = rgb565(34, 26, 18);

  void play(int& s1, int& s2) {
    float px = MID, py = SCREEN_H / 2.0f;
    float vx = (esp_random() % 2 ? 3.4f : -3.4f), vy = (esp_random() % 2 ? 2.2f : -2.2f);
    float p1x = 46, p1y = SCREEN_H / 2.0f, p2x = SCREEN_W - 46, p2y = SCREEN_H / 2.0f;
    int opx = (int)px, opy = (int)py, o1x = (int)p1x, o1y = (int)p1y, o2x = (int)p2x, o2y = (int)p2y;

    drawField();
    drawScore(1, s1); drawScore(2, s2);

    for (;;) {
      M5.update();
      int n = M5.Touch.getCount();
      for (int i = 0; i < n; i++) {
        auto d = M5.Touch.getDetail(i);
        if (!d.isPressed()) continue;
        if (d.x < MID) { p1x = clampf(d.x, PAD, MID - PAD);          p1y = clampf(d.y, PAD, SCREEN_H - PAD); }
        else           { p2x = clampf(d.x, MID + PAD, SCREEN_W - PAD); p2y = clampf(d.y, PAD, SCREEN_H - PAD); }
      }

      px += vx; py += vy;
      if (py < PR)            { py = PR;            vy = -vy; }
      if (py > SCREEN_H - PR) { py = SCREEN_H - PR; vy = -vy; }
      bounce(px, py, vx, vy, p1x, p1y);
      bounce(px, py, vx, vy, p2x, p2y);

      bool goal = false;
      if (px < PR)            { s2++; goal = true; serve(px, py, vx, vy, -1); }
      else if (px > SCREEN_W - PR) { s1++; goal = true; serve(px, py, vx, vy, +1); }

      M5.Display.fillCircle(opx, opy, PR + 1, opx < MID ? BG1 : BG2);   // erase puck + mallets
      M5.Display.fillCircle(o1x, o1y, PAD + 1, BG1);
      M5.Display.fillCircle(o2x, o2y, PAD + 1, BG2);
      M5.Display.fillRect(MID - 1, 0, 2, SCREEN_H, COL_CARD);            // divider
      M5.Display.fillCircle((int)p1x, (int)p1y, PAD, COL_ACCENT);
      M5.Display.fillCircle((int)p2x, (int)p2y, PAD, COL_ACCENT2);
      M5.Display.fillCircle((int)px, (int)py, PR, COL_TEXT);
      opx = (int)px; opy = (int)py; o1x = (int)p1x; o1y = (int)p1y; o2x = (int)p2x; o2y = (int)p2y;

      if (goal) {
        Sound::note(px < MID ? 500 : 900, 120);
        drawScore(1, s1); drawScore(2, s2);
        if (s1 >= GOAL || s2 >= GOAL) return;
        delayUpdate(450);
        drawField();
        drawScore(1, s1); drawScore(2, s2);
      }
      delay(6);
    }
  }

  static float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

  void bounce(float& px, float& py, float& vx, float& vy, float cx, float cy) {
    float dx = px - cx, dy = py - cy, d2 = dx * dx + dy * dy;
    float md = PR + PAD;
    if (d2 < md * md && d2 > 0.1f) {
      float d = sqrtf(d2), nx = dx / d, ny = dy / d;
      px = cx + nx * md; py = cy + ny * md;
      float sp = sqrtf(vx * vx + vy * vy); sp = sp < 4.6f ? 4.6f : (sp > 9 ? 9 : sp + 0.3f);
      vx = nx * sp; vy = ny * sp;
      Sound::tap();
    }
  }

  void serve(float& px, float& py, float& vx, float& vy, int dir) {
    px = MID; py = SCREEN_H / 2.0f;
    vx = dir * 3.4f; vy = (esp_random() % 2 ? 2.0f : -2.0f);
  }

  void drawField() {
    M5.Display.fillScreen(COL_BG);
    M5.Display.fillRect(0, 0, MID, SCREEN_H, BG1);
    M5.Display.fillRect(MID, 0, SCREEN_W - MID, SCREEN_H, BG2);
    M5.Display.fillRect(0, SCREEN_H / 2 - 34, 4, 68, COL_ACCENT);          // goals
    M5.Display.fillRect(SCREEN_W - 4, SCREEN_H / 2 - 34, 4, 68, COL_ACCENT2);
    M5.Display.fillRect(MID - 1, 0, 2, SCREEN_H, COL_CARD);
  }

  void drawScore(int who, int s) {
    char b[8]; snprintf(b, sizeof(b), "%d", s);
    if (who == 1) { M5.Display.fillRect(6, 18, 26, 44, BG1); Ui::textRot(b, 19, 40, COL_ACCENT, 2, ANG_LEFT); }
    else          { M5.Display.fillRect(SCREEN_W - 32, 18, 26, 44, BG2); Ui::textRot(b, SCREEN_W - 19, 40, COL_ACCENT2, 2, ANG_RIGHT); }
  }

  void intro() {
    M5.Display.fillScreen(COL_BG);
    Ui::textCentered(M5.Display, "AIR HOCKEY", SCREEN_W / 2, 48, COL_TEXT, COL_BG, 3);
    Ui::textCentered(M5.Display, "Drag your mallet - score past the edge", SCREEN_W / 2, 110, COL_TEXT, COL_BG, 1);
    Ui::textCentered(M5.Display, "first to 7   P1 left   P2 right", SCREEN_W / 2, 142, COL_TEXT_DIM, COL_BG, 1);
    waitTap();
  }
  void showResult(int s1, int s2) {
    int w = s1 > s2 ? 1 : 2;
    uint16_t col = w == 1 ? COL_ACCENT : COL_ACCENT2;
    M5.Display.fillScreen(col);
    char b[24]; snprintf(b, sizeof(b), "P%d WINS  %d-%d", w, s1, s2);
    Ui::textRot(b, w == 1 ? SCREEN_W / 4 : SCREEN_W * 3 / 4, SCREEN_H / 2, COL_BG, 2, w == 1 ? ANG_LEFT : ANG_RIGHT);
    Sound::ok(); waitTap();
  }
};
