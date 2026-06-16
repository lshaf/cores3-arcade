#pragma once
#include <M5Unified.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Screen.h"
#include "core/Game.h"
#include "core/GameRegistry.h"

// Scrollable list of games for the chosen mode (swipe to scroll, tap to play).
// The list is drawn into an off-screen canvas and blitted in one shot so
// scrolling never flickers.
class GameSelectScreen : public Screen {
public:
  void setMode(Mode m) { _mode = m; }
  Mode mode() const    { return _mode; }

  void onEnter() override {
    _count = Games::count(_mode);
    ensureCanvas();
    layout();
    if (_scrollY > _maxScroll) _scrollY = _maxScroll;
    _dragging = false;
    _lastBat  = millis();
    drawAll();
  }

  Nav update() override {
    M5.update();
    if (millis() - _lastBat > 4000) { Ui::statusBar(M5.Display); _lastBat = millis(); }

    auto t = M5.Touch.getDetail();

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
        if (i >= 0) { Sound::select(); return Nav::play(i); }
      }
    }
    return Nav::none();
  }

private:
  static constexpr int SUB    = 24;
  static constexpr int VTOP   = HEADER_H + SUB;        // 48
  static constexpr int VH     = SCREEN_H - VTOP;       // 192
  static constexpr int TOPPAD = 8, ROW_H = 46;

  Mode     _mode = Mode::Single;
  M5Canvas _canvas{&M5.Display};
  bool     _canvasReady = false;

  int  _count = 0, _scrollY = 0, _maxScroll = 0, _contentH = 0;
  bool _dragging = false, _moved = false;
  int  _startY = 0, _startScroll = 0;
  uint32_t _lastBat = 0;

  void ensureCanvas() {
    if (_canvasReady) return;
    _canvas.setColorDepth(16);
    _canvas.setPsram(true);
    if (_canvas.createSprite(SCREEN_W, VH)) _canvasReady = true;
  }

  void layout() {
    _contentH  = TOPPAD + _count * ROW_H;
    _maxScroll = _contentH - VH;
    if (_maxScroll < 0) _maxScroll = 0;
  }

  bool inBack(int x, int y) const { return y >= HEADER_H && y < VTOP && x < 90; }
  int  rowTop(int i) const { return TOPPAD + i * ROW_H; }

  int rowAt(int sx, int sy) const {
    if (sy < VTOP) return -1;
    int cy = sy - VTOP + _scrollY - TOPPAD;
    if (cy < 0) return -1;
    int i = cy / ROW_H;
    if (i >= _count) return -1;
    if (cy - i * ROW_H >= ROW_H - 8) return -1;   // tapped the gap
    return i;
  }

  void drawAll() {
    M5.Display.fillScreen(COL_BG);
    Ui::statusBar(M5.Display);
    M5.Display.fillRect(0, HEADER_H, SCREEN_W, SUB, COL_BG);
    Ui::textLeft(M5.Display, "< BACK", 8, HEADER_H + SUB / 2, COL_ACCENT, COL_BG, 1);
    const char* m = (_mode == Mode::Single) ? "SINGLE PLAYER" : "MULTIPLAYER";
    Ui::textRight(M5.Display, m, SCREEN_W - 8, HEADER_H + SUB / 2, COL_TEXT_DIM, COL_BG, 1);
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
      for (int i = 0; i < _count; i++) {
        int y = rowTop(i) - _scrollY;
        if (y > VH || y + ROW_H < 0) continue;
        drawRow(_canvas, y, Games::get(_mode, i));
      }
      _canvas.pushSprite(0, VTOP);
    } else {
      M5.Display.setClipRect(0, VTOP, SCREEN_W, VH);
      M5.Display.fillRect(0, VTOP, SCREEN_W, VH, COL_BG);
      for (int i = 0; i < _count; i++)
        drawRow(M5.Display, VTOP + rowTop(i) - _scrollY, Games::get(_mode, i));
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
};
