#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Go / No-Go (multiplayer base). A circle pops up — tap it if it's GREEN, leave it
// if it's RED. Greens score; tapping a red costs you. They come faster as you go.
// 20s. Score = net hits. Both modes; the single variant sets single.
class GoNoGoGame : public Game {
public:
  const char* title() const override { return "Go No-Go"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    g.fillCircle(cx - r / 2, cy, r / 2, COL_GOOD);
    g.fillCircle(cx + r / 2, cy, r / 2, COL_BAD);
  }

protected:
  int playRound(uint16_t accent) override {
    const uint32_t DURATION = 20000;
    const int R = 30, TOP = 44;
    int score = 0;
    int tx = 0, ty = 0; bool green = true;
    uint32_t born = 0, life = 1100;

    M5.Display.fillScreen(COL_BG);
    drawScore(score);
    drawTimeBar(1.0f, accent);
    Ui::textCentered(M5.Display, "tap GREEN, skip RED", SCREEN_W / 2, 30, COL_TEXT_DIM, COL_BG, 1);
    spawn(tx, ty, green, R, TOP); born = millis();

    uint32_t start = millis(), lastUi = 0;
    for (;;) {
      M5.update();
      uint32_t now = millis(), el = now - start;
      if (el >= DURATION) break;

      auto t = M5.Touch.getDetail();
      if (t.wasPressed() && t.y >= TOP) {
        int dx = t.x - tx, dy = t.y - ty;
        if (dx * dx + dy * dy <= R * R) {
          if (green) { score++; Sound::note(950, 25); }
          else       { score = score > 2 ? score - 2 : 0; Sound::error(); }
          erase(tx, ty, R);
          spawn(tx, ty, green, R, TOP); born = now;
          drawScore(score);
        }
      }

      life = 1100 - (uint32_t)(el / 200) * 8; if (life < 480) life = 480;
      if (now - born > life) {                    // timed out -> next (skipping red is correct)
        erase(tx, ty, R);
        spawn(tx, ty, green, R, TOP); born = now;
      }
      if (millis() - lastUi > 60) { drawTimeBar(1.0f - (float)el / DURATION, accent); lastUi = millis(); }
      delay(5);
    }
    return score;
  }

private:
  void spawn(int& tx, int& ty, bool& green, int R, int TOP) {
    tx = R + 6 + esp_random() % (SCREEN_W - 2 * (R + 6));
    ty = TOP + R + esp_random() % (SCREEN_H - TOP - 2 * R);
    green = (esp_random() % 100) < 60;             // 60% go, 40% no-go
    uint16_t c = green ? COL_GOOD : COL_BAD;
    M5.Display.fillCircle(tx, ty, R, c);
    M5.Display.fillCircle(tx, ty, R - 7, COL_BG);
    M5.Display.fillCircle(tx, ty, R - 13, c);
  }
  void erase(int tx, int ty, int R) { M5.Display.fillCircle(tx, ty, R + 1, COL_BG); }

  void drawScore(int s) {
    M5.Display.fillRect(0, 9, 160, 24, COL_BG);
    char b[24]; snprintf(b, sizeof(b), "SCORE  %d", s);
    Ui::textLeft(M5.Display, b, 10, 21, COL_TEXT, COL_BG, 2);
  }
  void drawTimeBar(float f, uint16_t c) {
    if (f < 0) f = 0; if (f > 1) f = 1;
    M5.Display.fillRect(0, 0, SCREEN_W, 6, COL_CARD);
    M5.Display.fillRect(0, 0, (int)(SCREEN_W * f), 6, c);
  }
};
