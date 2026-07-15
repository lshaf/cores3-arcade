#pragma once
#include <M5Unified.h>
#include "helper/Theme.h"
#include "helper/Led.h"
#include "core/ScoreBoard.h"

// Base class for a game.
//
// A game is authored as its MULTIPLAYER form in screen/multi/. To also support
// single player, a tiny subclass in screen/single/ extends it and sets the
// `_single` attribute — nothing else. run() reads that attribute and either
// plays one round (single) or runs the pass-and-play hand-off (multi). The
// shared session screens (countdown / hand-off / results) live here so every
// game gets them for free.
class Game {
public:
  int best = 0;   // best score so far this session

  virtual ~Game() {}

  virtual const char* title() const = 0;
  virtual void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const = 0;
  virtual bool ready() const { return true; }    // false => "coming soon" placeholder
  virtual bool ranked() const { return true; }    // false => toy, kept off the leaderboard

  // Run a full session for this game's configured mode. Virtual so a game with a
  // fundamentally different flow (e.g. a simultaneous split-screen duel) can
  // override it instead of using the single / hand-off model.
  virtual void run() { _single ? runSingle() : runMulti(); }

protected:
  bool _single = false;   // the "single attribute" — set true by the single-player subclass
  bool _newBest = false;  // did the last solo round beat the session best? (drives the LED bar)

  // Report player 1's outcome on the LED bar. w: 1 = P1 won, 2 = P2 won, 0 = tie.
  void ledWinner(int w) { if (w == 1) Led::win(); else if (w == 2) Led::lose(); else Led::tie(); }

  // One player's round (a blocking sub-loop). Implemented by the concrete game.
  virtual int playRound(uint16_t accent) = 0;

  void runSingle() {
    countdown(COL_ACCENT, "GET READY");
    int s = playRound(COL_ACCENT);
    _newBest = (s > best);
    if (_newBest) best = s;
    ScoreBoard::record(Mode::Single, title(), s);
    resultSingle(s);
  }

  void runMulti() {
    handoff("PLAYER 1", "Your turn - tap to start", COL_ACCENT);
    countdown(COL_ACCENT, "PLAYER 1");
    int s1 = playRound(COL_ACCENT);

    handoff("PASS THE DEVICE", "Give it to Player 2, then tap", COL_ACCENT2);
    countdown(COL_ACCENT2, "PLAYER 2");
    int s2 = playRound(COL_ACCENT2);

    ScoreBoard::record(Mode::Multi, title(), s1, s2);   // store both, rank by sum
    resultVersus(s1, s2);
  }

  // --- shared session screens ----------------------------------------------
  // Wait until the screen has been free of touches for `ms`, so a leftover tap
  // from the previous activity (e.g. a player still tapping) can't dismiss the
  // screen that just appeared.
  void waitQuiet(uint32_t ms) {
    uint32_t quiet = millis();
    while (millis() - quiet < ms) {
      M5.update();
      if (M5.Touch.getDetail().isPressed()) quiet = millis();   // reset while touched
      delay(5);
    }
  }

  // Settle, then wait for a fresh deliberate tap. Used by result screens so a
  // player still tapping at the end of a round can't skip straight past them.
  void waitTap() {
    waitQuiet(300);
    for (;;) {
      M5.update();
      if (M5.Touch.getDetail().wasPressed()) return;
      delay(5);
    }
  }

  // Require a deliberate press-and-hold to continue, with a filling bar. Immune
  // to leftover taps. Returns only once the device has actually been handed over
  // (the screen went quiet) and the new player held the button long enough.
  void holdToStart(uint16_t col) {
    const int      BX = 50, BY = 198, BW = SCREEN_W - 100, BH = 18;
    const int      INNER = BW - 4;
    const uint32_t HOLD_MS = 800;

    waitQuiet(450);   // the previous player's tapping must stop first

    Ui::textCentered(M5.Display, "HOLD TO START", SCREEN_W / 2, 176, COL_TEXT_DIM, COL_BG, 1);
    M5.Display.drawRoundRect(BX, BY, BW, BH, BH / 2, COL_TEXT_DIM);

    uint32_t holdStart = 0;
    int prevFill = 0;
    for (;;) {
      M5.update();
      bool down = M5.Touch.getDetail().isPressed();
      if (down && holdStart == 0) holdStart = millis();
      if (!down) holdStart = 0;

      uint32_t held = (holdStart == 0) ? 0 : (millis() - holdStart);
      if (held > HOLD_MS) held = HOLD_MS;
      int fill = (int)(INNER * held / HOLD_MS);

      if (fill != prevFill) {
        // Rounded fill. It grows over itself (no clear) so there's no flicker;
        // only when it shrinks (finger lifted) do we wipe the inner first.
        if (fill < prevFill) M5.Display.fillRect(BX + 2, BY + 2, INNER, BH - 4, COL_BG);
        if (fill > 0) M5.Display.fillRoundRect(BX + 2, BY + 2, fill, BH - 4, (BH - 4) / 2, col);
        prevFill = fill;
      }

      if (held >= HOLD_MS) return;
      delay(5);
    }
  }

  // Block for `ms` while keeping M5 (touch / power) serviced.
  void delayUpdate(uint32_t ms) {
    uint32_t t0 = millis();
    while (millis() - t0 < ms) { M5.update(); delay(4); }
  }

  void countdown(uint16_t col, const char* who) {
    M5.Display.fillScreen(COL_BG);                                  // clear ONCE
    Ui::textCentered(M5.Display, who, SCREEN_W / 2, 60, col, COL_BG, 3);
    for (int n = 3; n >= 1; n--) {
      char b[4];
      snprintf(b, sizeof(b), "%d", n);
      // Same size/position each time, so the bg-filled glyph paints over the
      // previous digit in place — no full-screen clear, no flicker.
      Ui::textCentered(M5.Display, b, SCREEN_W / 2, 142, COL_TEXT, COL_BG, 8);
      uint32_t t0 = millis();
      while (millis() - t0 < 650) { M5.update(); delay(5); }
    }
  }

  void handoff(const char* heading, const char* sub, uint16_t col) {
    M5.Display.fillScreen(COL_BG);
    M5.Display.fillRect(0, 56, SCREEN_W, 4, col);
    Ui::textCentered(M5.Display, heading, SCREEN_W / 2, 96, col, COL_BG, 3);
    Ui::textCentered(M5.Display, sub, SCREEN_W / 2, 140, COL_TEXT, COL_BG, 1);
    holdToStart(col);   // settle + press-and-hold, so a stray tap can't skip it
  }

  void resultSingle(int score) {
    M5.Display.fillScreen(COL_BG);
    Ui::textCentered(M5.Display, title(), SCREEN_W / 2, 34, COL_ACCENT, COL_BG, 2);
    Ui::textCentered(M5.Display, "SCORE", SCREEN_W / 2, 84, COL_TEXT_DIM, COL_BG, 2);
    char b[16];
    snprintf(b, sizeof(b), "%d", score);
    Ui::textCentered(M5.Display, b, SCREEN_W / 2, 134, COL_TEXT, COL_BG, 7);
    char bb[24];
    snprintf(bb, sizeof(bb), "BEST  %d", best);
    Ui::textCentered(M5.Display, bb, SCREEN_W / 2, 192, COL_GOOD, COL_BG, 2);
    Ui::textCentered(M5.Display, "tap to continue", SCREEN_W / 2, 224, COL_TEXT_DIM, COL_BG, 1);
    if (_newBest) Led::win(); else Led::lose();     // solo: a new best is the win
    waitTap();
    Led::off();
  }

  void resultVersus(int s1, int s2) {
    M5.Display.fillScreen(COL_BG);
    Ui::textCentered(M5.Display, title(), SCREEN_W / 2, 26, COL_TEXT_DIM, COL_BG, 2);

    int lx = SCREEN_W / 4, rx = SCREEN_W * 3 / 4;
    M5.Display.drawFastVLine(SCREEN_W / 2, 56, 110, COL_CARD);
    Ui::textCentered(M5.Display, "P1", lx, 70, COL_ACCENT,  COL_BG, 2);
    Ui::textCentered(M5.Display, "P2", rx, 70, COL_ACCENT2, COL_BG, 2);

    char a[12], b[12];
    snprintf(a, sizeof(a), "%d", s1);
    snprintf(b, sizeof(b), "%d", s2);
    Ui::textCentered(M5.Display, a, lx, 122, COL_TEXT, COL_BG, 6);
    Ui::textCentered(M5.Display, b, rx, 122, COL_TEXT, COL_BG, 6);

    const char* msg;
    uint16_t mc;
    if      (s1 > s2) { msg = "PLAYER 1 WINS"; mc = COL_ACCENT;  }
    else if (s2 > s1) { msg = "PLAYER 2 WINS"; mc = COL_ACCENT2; }
    else              { msg = "IT'S A TIE";    mc = COL_TEXT;    }
    Ui::textCentered(M5.Display, msg, SCREEN_W / 2, 190, mc, COL_BG, 2);
    Ui::textCentered(M5.Display, "tap to continue", SCREEN_W / 2, 224, COL_TEXT_DIM, COL_BG, 1);
    if      (s1 > s2) Led::win();                  // the bar always reports player 1
    else if (s2 > s1) Led::lose();
    else              Led::tie();
    waitTap();
    Led::off();
  }
};
