#pragma once
#include <M5Unified.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Screen.h"
#include "core/GameRegistry.h"
#include "core/ScoreBoard.h"

// Leaderboard. Two internal states so it scales to many games:
//   PICK   - a scrollable list of games (swipe to scroll); tap one to open it.
//   DETAIL - the selected game's top 5 for Single and Multi side by side.
//            Multi shows each player (P1 / P2); the sum is used only to order.
// The scrollable list is drawn into an off-screen canvas and blitted in one shot
// so scrolling never flickers.
class LeaderboardScreen : public Screen {
public:
  void onEnter() override {
    buildList();
    ensureCanvas();
    layout();
    if (_scrollY > _maxScroll) _scrollY = _maxScroll;
    _state = PICK;
    _dragging = false;
    _lastBat = millis();
    drawPick();
  }

  Nav update() override {
    M5.update();
    if (millis() - _lastBat > 4000) { Ui::statusBar(M5.Display); _lastBat = millis(); }
    auto t = M5.Touch.getDetail();

    if (_state == DETAIL) {
      if (t.wasReleased() && inBack(t.x, t.y)) { Sound::tap(); _state = PICK; drawPick(); }
      return Nav::none();
    }

    // PICK ---------------------------------------------------------------
    if (t.wasPressed()) {
      if (t.y < VTOP) {
        if (inBack(t.x, t.y)) { Sound::tap(); return Nav::toMenu(); }
        _dragging = false;
      } else {
        _dragging = true; _moved = false;
        _startY = t.y; _startScroll = _scrollY;
      }
    }
    if (_dragging && t.isPressed()) {
      int dy = t.y - _startY;
      if (dy > 6 || dy < -6) _moved = true;
      int ns = _startScroll - dy;
      if (ns < 0) ns = 0;
      if (ns > _maxScroll) ns = _maxScroll;
      if (ns != _scrollY) { _scrollY = ns; renderList(); }
    }
    if (t.wasReleased() && _dragging) {
      _dragging = false;
      if (!_moved) {
        int i = rowAt(t.x, t.y);
        if (i >= 0) { Sound::select(); _sel = i; _state = DETAIL; drawDetail(); }
      }
    }
    return Nav::none();
  }

private:
  enum State { PICK, DETAIL };

  static constexpr int SUB    = 24;
  static constexpr int VTOP   = HEADER_H + SUB;        // 48
  static constexpr int VH     = SCREEN_H - VTOP;       // 192
  static constexpr int TOPPAD = 8, ROW_H = 46;
  static constexpr int MAXL   = 32;
  // detail columns
  static constexpr int DHDR_Y = 70, DROW0 = 96, DSTRIDE = 24;

  Game*    _list[MAXL];
  int      _nlist = 0;
  M5Canvas _canvas{&M5.Display};
  bool     _canvasReady = false;

  State    _state = PICK;
  int      _sel = 0;
  int      _scrollY = 0, _maxScroll = 0, _contentH = 0;
  bool     _dragging = false, _moved = false;
  int      _startY = 0, _startScroll = 0;
  uint32_t _lastBat = 0;

  void buildList() {
    _nlist = 0;
    int c;
    Game** a = Games::forMode(Mode::Single, c);          // one entry per game
    for (int i = 0; i < c && _nlist < MAXL; i++)
      if (a[i]->ready() && a[i]->ranked()) _list[_nlist++] = a[i];
  }

  void ensureCanvas() {
    if (_canvasReady) return;
    _canvas.setColorDepth(16);
    _canvas.setPsram(true);
    if (_canvas.createSprite(SCREEN_W, VH)) _canvasReady = true;
  }

  void layout() {
    _contentH  = TOPPAD + _nlist * ROW_H;
    _maxScroll = _contentH - VH;
    if (_maxScroll < 0) _maxScroll = 0;
  }

  bool inBack(int x, int y) const { return y >= HEADER_H && y < VTOP && x < 90; }
  int  rowTop(int i) const { return TOPPAD + i * ROW_H; }   // content space

  int rowAt(int sx, int sy) const {
    if (sy < VTOP) return -1;
    int cy = sy - VTOP + _scrollY - TOPPAD;
    if (cy < 0) return -1;
    int i = cy / ROW_H;
    if (i >= _nlist) return -1;
    if (cy - i * ROW_H >= ROW_H - 8) return -1;            // tapped the gap
    return i;
  }

  // PICK drawing -------------------------------------------------------------
  void drawPick() {
    M5.Display.fillScreen(COL_BG);
    Ui::statusBar(M5.Display);
    M5.Display.fillRect(0, HEADER_H, SCREEN_W, SUB, COL_BG);
    Ui::textLeft(M5.Display, "< BACK", 8, HEADER_H + SUB / 2, COL_ACCENT, COL_BG, 1);
    Ui::textRight(M5.Display, "LEADERBOARD", SCREEN_W - 8, HEADER_H + SUB / 2, COL_TEXT_DIM, COL_BG, 1);
    renderList();
  }

  void drawRow(LovyanGFX& g, int yLocal, Game* gm) {
    int x = 8, w = SCREEN_W - 16, h = ROW_H - 8;
    g.fillRoundRect(x, yLocal, w, h, 10, COL_CARD);
    gm->drawIcon(g, x + 26, yLocal + h / 2, 14, COL_ACCENT);
    Ui::textLeft(g, gm->title(), x + 54, yLocal + h / 2, COL_TEXT, COL_CARD, 2);
    Ui::textRight(g, ">", x + w - 16, yLocal + h / 2, COL_TEXT_DIM, COL_CARD, 2);
  }

  void renderList() {
    if (_canvasReady) {
      _canvas.fillScreen(COL_BG);
      for (int i = 0; i < _nlist; i++) {
        int y = rowTop(i) - _scrollY;
        if (y > VH || y + ROW_H < 0) continue;
        drawRow(_canvas, y, _list[i]);
      }
      _canvas.pushSprite(0, VTOP);
    } else {
      M5.Display.setClipRect(0, VTOP, SCREEN_W, VH);
      M5.Display.fillRect(0, VTOP, SCREEN_W, VH, COL_BG);
      for (int i = 0; i < _nlist; i++)
        drawRow(M5.Display, VTOP + rowTop(i) - _scrollY, _list[i]);
      M5.Display.clearClipRect();
    }
    if (_maxScroll > 0) {
      int x = SCREEN_W - 4;
      M5.Display.fillRect(x, VTOP, 3, VH, COL_CARD);
      int th = VH * VH / _contentH; if (th < 20) th = 20;
      int ty = VTOP + (VH - th) * _scrollY / _maxScroll;
      M5.Display.fillRect(x, ty, 3, th, COL_ACCENT);
    }
  }

  // DETAIL drawing -----------------------------------------------------------
  void drawDetail() {
    Game* g = _list[_sel];
    M5.Display.fillScreen(COL_BG);
    Ui::statusBar(M5.Display);
    M5.Display.fillRect(0, HEADER_H, SCREEN_W, SUB, COL_BG);
    Ui::textLeft(M5.Display, "< BACK", 8, HEADER_H + SUB / 2, COL_ACCENT, COL_BG, 1);
    Ui::textRight(M5.Display, g->title(), SCREEN_W - 8, HEADER_H + SUB / 2, COL_TEXT, COL_BG, 1);

    if (Games::hasMode(Mode::Multi, g->title())) {        // both modes -> two columns
      M5.Display.drawFastVLine(SCREEN_W / 2, DHDR_Y - 6, SCREEN_H - DHDR_Y - 16, COL_CARD);
      drawColumn(Mode::Single, 0,            SCREEN_W / 2, "SINGLE", COL_ACCENT,  g->title());
      drawColumn(Mode::Multi,  SCREEN_W / 2, SCREEN_W / 2, "MULTI",  COL_ACCENT2, g->title());
      Ui::textCentered(M5.Display, "Multi shows each player (P1 / P2)",
                       SCREEN_W / 2, 226, COL_TEXT_DIM, COL_BG, 1);
    } else {                                              // single-only -> one full-width column
      drawColumn(Mode::Single, 0, SCREEN_W, "TOP SCORES", COL_ACCENT, g->title());
      Ui::textCentered(M5.Display, "single-player game",
                       SCREEN_W / 2, 226, COL_TEXT_DIM, COL_BG, 1);
    }
  }

  void drawColumn(Mode m, int x0, int colW, const char* hdr, uint16_t hc, const char* game) {
    Ui::textCentered(M5.Display, hdr, x0 + colW / 2, DHDR_Y, hc, COL_BG, 2);

    ScoreEntry s[ScoreBoard::TOP];
    int n = ScoreBoard::topForGame(game, m, s);
    if (n == 0) {
      Ui::textCentered(M5.Display, "no scores", x0 + colW / 2, DROW0 + 20, COL_TEXT_DIM, COL_BG, 1);
      return;
    }
    int inner = colW > 220 ? 220 : colW;                  // keep rank/value tight even full-width
    int ix    = x0 + (colW - inner) / 2;
    for (int i = 0; i < n; i++) {
      int y = DROW0 + i * DSTRIDE;
      char rank[6];
      snprintf(rank, sizeof(rank), "%d.", i + 1);
      Ui::textLeft(M5.Display, rank, ix + 14, y, i == 0 ? COL_TEXT : COL_TEXT_DIM, COL_BG, 1);

      char val[16];
      if (m == Mode::Single) snprintf(val, sizeof(val), "%d", s[i].total());
      else                   snprintf(val, sizeof(val), "%d / %d", s[i].s1, s[i].s2);
      Ui::textRight(M5.Display, val, ix + inner - 14, y, hc, COL_BG, 1);
    }
  }
};
