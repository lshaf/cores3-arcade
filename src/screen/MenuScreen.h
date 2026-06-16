#pragma once
#include <M5Unified.h>
#include <LittleFS.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Screen.h"

// Home screen: a 2x2 grid of cards — Single, Multi, Leaders, Settings. Tapping a
// card focuses it; releasing on it activates that choice.
class MenuScreen : public Screen {
public:
  void onEnter() override { draw(); }

  Nav update() override {
    M5.update();
    if (millis() - _lastBat > 4000) { Ui::statusBar(M5.Display); _lastBat = millis(); }

    auto t = M5.Touch.getDetail();
    if (t.wasPressed()) {
      int h = hit(t.x, t.y);
      if (h >= 0 && h != _focus) { _focus = h; Sound::tap(); drawCards(); }
    }
    if (t.wasReleased()) {
      switch (hit(t.x, t.y)) {
        case 0: Sound::select(); return Nav::toSelect(Mode::Single);
        case 1: Sound::select(); return Nav::toSelect(Mode::Multi);
        case 2: Sound::select(); return Nav::toLeaderboard();
        case 3: Sound::select(); return Nav::toSettings();
      }
    }
    return Nav::none();
  }

private:
  static constexpr int COLS = 2, N = 4;
  static constexpr int CW = 138, CH = 84, GX = 14, GY = 16;
  static constexpr int X0 = (SCREEN_W - (CW * COLS + GX)) / 2;   // 15 -> centred
  static constexpr int Y0 = 50;

  int      _focus   = 0;
  uint32_t _lastBat = 0;

  int cardX(int i) const { return X0 + (i % COLS) * (CW + GX); }
  int cardY(int i) const { return Y0 + (i / COLS) * (CH + GY); }

  int hit(int x, int y) const {
    for (int i = 0; i < N; i++) {
      int cx = cardX(i), cy = cardY(i);
      if (x >= cx && x < cx + CW && y >= cy && y < cy + CH) return i;
    }
    return -1;
  }

  void draw() {
    // Use /menu.jpg from the filesystem as a background image if present
    // (read into RAM and drawn from memory); otherwise the plain drawn menu.
    bool img = drawBackgroundImage();
    if (!img) M5.Display.fillScreen(COL_BG);
    Ui::statusBar(M5.Display);
    if (!img) Ui::textCentered(M5.Display, "MAIN MENU", SCREEN_W / 2, 38, COL_TEXT_DIM, COL_BG, 1);
    drawCards();
  }

  bool drawBackgroundImage() {
    if (!LittleFS.exists("/menu.jpg")) return false;
    File f = LittleFS.open("/menu.jpg", "r");
    if (!f) return false;
    size_t sz = f.size();
    uint8_t* buf = (uint8_t*)malloc(sz);
    bool ok = false;
    if (buf && f.read(buf, sz) == (int)sz) ok = M5.Display.drawJpg(buf, sz, 0, 0);
    if (buf) free(buf);
    f.close();
    return ok;
  }

  void drawCards() { for (int i = 0; i < N; i++) drawCard(i); }

  void drawCard(int i) {
    int x = cardX(i), y = cardY(i);
    bool f = (i == _focus);
    uint16_t fill = f ? COL_CARD_HI : COL_CARD;
    uint16_t ic   = f ? COL_ACCENT  : COL_TEXT;
    uint16_t lc   = f ? COL_TEXT    : COL_TEXT_DIM;

    M5.Display.fillRoundRect(x, y, CW, CH, 14, fill);
    if (f) {
      M5.Display.drawRoundRect(x,     y,     CW,     CH,     14, COL_ACCENT);
      M5.Display.drawRoundRect(x + 1, y + 1, CW - 2, CH - 2, 13, COL_ACCENT);
    }

    int cx = x + CW / 2, iy = y + 28;
    const char* label;
    switch (i) {
      case 0:
        Ui::person(M5.Display, cx, iy, 1.0f, ic);
        label = "Single";
        break;
      case 1:
        Ui::person(M5.Display, cx - 12, iy - 2, 0.8f, ic);
        Ui::person(M5.Display, cx + 12, iy + 2, 0.95f, ic);
        label = "Multi";
        break;
      case 2:
        drawBars(cx, iy, ic);
        label = "Leaders";
        break;
      default:
        Ui::gear(M5.Display, cx, iy, 18, ic, fill);
        label = "Settings";
        break;
    }
    Ui::textCentered(M5.Display, label, cx, y + CH - 16, lc, fill, 2);
  }

  // Ascending bar-chart icon for the leaderboard.
  void drawBars(int cx, int cy, uint16_t col) {
    const int bw = 9, gap = 5;
    const int h[3] = { 10, 18, 26 };
    int baseX = cx - (3 * bw + 2 * gap) / 2;
    int baseY = cy + 13;
    for (int k = 0; k < 3; k++)
      M5.Display.fillRoundRect(baseX + k * (bw + gap), baseY - h[k], bw, h[k], 2, col);
  }
};
