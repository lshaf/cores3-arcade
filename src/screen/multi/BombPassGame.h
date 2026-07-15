#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Bomb Pass — split-screen, multiplayer only. Vertical split (P1 left, P2
// right). Hot potato: tap your half to pass the bomb across. A hidden timer ends
// the round with an explosion — whoever holds the bomb loses. Multi-touch; the
// labels are rotated to face each player.
class BombPassGame : public Game {
public:
  const char* title() const override { return "Bomb Pass"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t /*color*/) const override {
    g.fillRect(cx - r, cy - r, r, 2 * r, COL_ACCENT);
    g.fillRect(cx, cy - r, r, 2 * r, COL_ACCENT2);
    g.fillCircle(cx, cy, r / 2 + 1, rgb565(20, 20, 26));
    g.fillCircle(cx, cy - r / 2, 2, COL_BAD);
  }

  void run() override {
    intro();
    int loser = play();
    showLoser(loser);
  }

protected:
  int playRound(uint16_t) override { return 0; }

private:
  static constexpr int MID = SCREEN_W / 2;
  static constexpr uint16_t BG1 = rgb565(18, 26, 34);
  static constexpr uint16_t BG2 = rgb565(34, 26, 18);

  int play() {
    int      holder = (esp_random() & 1) ? 1 : 2;
    uint32_t boom   = millis() + 4000 + (esp_random() % 9000);

    M5.Display.fillScreen(COL_BG);
    M5.Display.fillRect(0, 0, MID, SCREEN_H, BG1);
    M5.Display.fillRect(MID, 0, SCREEN_W - MID, SCREEN_H, BG2);
    M5.Display.drawFastVLine(MID, 0, SCREEN_H, COL_TEXT_DIM);
    Ui::textRot("P1", 16, SCREEN_H / 2, COL_ACCENT, 2, ANG_LEFT);
    Ui::textRot("P2", SCREEN_W - 16, SCREEN_H / 2, COL_ACCENT2, 2, ANG_RIGHT);
    drawBomb(holder);

    for (;;) {
      M5.update();
      if (millis() >= boom) return holder;          // explodes on the holder

      int n = M5.Touch.getCount();
      for (int i = 0; i < n; i++) {
        auto d = M5.Touch.getDetail(i);
        if (!d.wasPressed()) continue;
        int side = (d.x < MID) ? 1 : 2;
        if (side == holder) {
          eraseBomb(holder);
          holder = (holder == 1) ? 2 : 1;
          drawBomb(holder);
          Sound::note(700, 22);
        }
      }
      delay(4);
    }
  }

  int bombCx(int h) const { return (h == 1) ? MID / 2 : MID + MID / 2; }

  void drawBomb(int h) {
    int cx = bombCx(h), cy = SCREEN_H / 2;
    M5.Display.fillCircle(cx, cy, 26, rgb565(20, 20, 26));
    M5.Display.fillRect(cx - 3, cy - 34, 6, 10, rgb565(60, 60, 70));   // fuse
    M5.Display.fillCircle(cx, cy - 36, 4, COL_BAD);                    // spark
    M5.Display.fillCircle(cx, cy - 36, 2, COL_WARN);
  }

  void eraseBomb(int h) {
    uint16_t bg = (h == 1) ? BG1 : BG2;
    M5.Display.fillCircle(bombCx(h), SCREEN_H / 2, 28, bg);
    M5.Display.fillRect(bombCx(h) - 5, SCREEN_H / 2 - 42, 10, 14, bg);
  }

  void intro() {
    M5.Display.fillScreen(COL_BG);
    Ui::textCentered(M5.Display, "BOMB PASS", SCREEN_W / 2, 56, COL_TEXT, COL_BG, 3);
    Ui::textCentered(M5.Display, "Tap your half to pass the bomb", SCREEN_W / 2, 116, COL_TEXT, COL_BG, 1);
    Ui::textCentered(M5.Display, "don't hold it when it blows!", SCREEN_W / 2, 146, COL_BAD, COL_BG, 1);
    Ui::textCentered(M5.Display, "P1 left    P2 right", SCREEN_W / 2, 182, COL_TEXT_DIM, COL_BG, 1);
    waitTap();
  }

  void showLoser(int loser) {
    Sound::error();
    if (loser == 1) M5.Display.fillRect(0, 0, MID, SCREEN_H, COL_BAD);
    else            M5.Display.fillRect(MID, 0, SCREEN_W - MID, SCREEN_H, COL_BAD);
    Ui::textRot("BOOM!", bombCx(loser), SCREEN_H / 2, COL_BG, 3, (loser == 1) ? ANG_LEFT : ANG_RIGHT);
    delayUpdate(1300);

    int w = (loser == 1) ? 2 : 1;
    uint16_t col = (w == 1) ? COL_ACCENT : COL_ACCENT2;
    M5.Display.fillScreen(col);
    char b[20];
    snprintf(b, sizeof(b), "PLAYER %d WINS", w);
    Ui::textRot(b, (w == 1) ? SCREEN_W / 4 : SCREEN_W * 3 / 4, SCREEN_H / 2, COL_BG, 2, (w == 1) ? ANG_LEFT : ANG_RIGHT);
    ledWinner(w);
    Sound::ok();
    waitTap();
    Led::off();
  }
};
