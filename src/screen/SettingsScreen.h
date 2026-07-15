#pragma once
#include <M5Unified.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "helper/Led.h"
#include "core/Screen.h"
#include "core/Settings.h"

// Settings: two tap/drag sliders — speaker volume and screen brightness. Changes
// apply live (and persist for the session). Volume gives an audible preview.
// Each row is rendered into an off-screen canvas and blitted in one shot, so
// dragging the slider never flickers.
class SettingsScreen : public Screen {
public:
  void onEnter() override {
    ensureRowCanvas();
    _drag = -1;
    _ledOn = false;
    draw();
    _lastBat = millis();
  }

  Nav update() override {
    M5.update();
    if (millis() - _lastBat > 4000) { Ui::statusBar(M5.Display); _lastBat = millis(); }
    if (Led::ENABLED && _ledOn && millis() - _lastLed > 30) { Led::rainbow(_phase); _phase += 800; _lastLed = millis(); }

    auto t = M5.Touch.getDetail();
    if (t.wasPressed()) {
      if (inBack(t.x, t.y)) { Sound::tap(); stopLed(); return Nav::toMenu(); }
      if (Led::ENABLED && inLedBtn(t.x, t.y)) {  // rainbow runs until you stop it
        _ledOn = !_ledOn;
        Sound::tap();
        if (!_ledOn) Led::off();
        drawLedButton();
        return Nav::none();
      }
      int r = rowAt(t.y);
      if (r >= 0) { _drag = r; _beepDecile = -1; applyFromX(r, t.x); }
    }
    if (_drag >= 0 && t.isPressed()) applyFromX(_drag, t.x);
    if (t.wasReleased() && _drag >= 0) {
      if (_drag == 0) { Sound::select(); Settings::setVolume(M5.Speaker.getVolume()); }
      else            { Settings::setBrightness(M5.Display.getBrightness()); }
      _drag = -1;                        // persist once, on release
    }
    return Nav::none();
  }

private:
  static constexpr int SUB    = 24;
  static constexpr int VTOP   = HEADER_H + SUB;          // 48
  static constexpr int TX = 30, TW = SCREEN_W - 60, TH = 12;
  static constexpr int VOL_LY = 80,  VOL_TY = 110;
  static constexpr int BRI_LY = 154, BRI_TY = 184;
  static constexpr int ROW_H  = 72;                      // canvas band height per row
  static constexpr int BTN_W = 150, BTN_H = 28, BTN_Y = 206;
  static constexpr int BTN_X = (SCREEN_W - BTN_W) / 2;

  M5Canvas _row{&M5.Display};
  bool     _rowReady = false;
  int      _drag = -1, _beepDecile = -1, _lastV[2] = { -1, -1 };
  uint32_t _lastBat = 0;
  bool     _ledOn = false;
  uint16_t _phase = 0;
  uint32_t _lastLed = 0;

  bool inLedBtn(int x, int y) const { return x >= BTN_X && x < BTN_X + BTN_W && y >= BTN_Y && y < BTN_Y + BTN_H; }
  void stopLed() { if (_ledOn) { _ledOn = false; Led::off(); } }

  void drawLedButton() {
    uint16_t fill = _ledOn ? COL_ACCENT : COL_CARD;
    uint16_t fg   = _ledOn ? COL_BG : COL_TEXT;
    M5.Display.fillRoundRect(BTN_X, BTN_Y, BTN_W, BTN_H, 8, fill);
    Ui::textCentered(M5.Display, _ledOn ? "STOP LED" : "TEST LED",
                     BTN_X + BTN_W / 2, BTN_Y + BTN_H / 2, fg, fill, 2);
  }

  void ensureRowCanvas() {
    if (_rowReady) return;
    _row.setColorDepth(16);
    _row.setPsram(true);
    if (_row.createSprite(SCREEN_W, ROW_H)) _rowReady = true;
  }

  int  labelY(int r) const { return r == 0 ? VOL_LY : BRI_LY; }
  int  trackY(int r) const { return r == 0 ? VOL_TY : BRI_TY; }
  int  rowTop(int r) const { return labelY(r) - 16; }
  bool inBack(int x, int y) const { return y >= HEADER_H && y < VTOP && x < 90; }

  int rowAt(int y) const {
    if (y >= VOL_LY - 16 && y < VOL_TY + 26) return 0;
    if (y >= BRI_LY - 16 && y < BRI_TY + 26) return 1;
    return -1;
  }

  int valueOf(int r) const {
    return r == 0 ? M5.Speaker.getVolume() : M5.Display.getBrightness();
  }

  void setValue(int r, int v) {
    if (v < 0) v = 0;
    if (v > 255) v = 255;
    if (r == 0) M5.Speaker.setVolume((uint8_t)v);
    else        M5.Display.setBrightness((uint8_t)(v < 12 ? 12 : v));   // never fully dark
  }

  void applyFromX(int r, int x) {
    if (x < TX) x = TX;
    if (x > TX + TW) x = TX + TW;
    setValue(r, (x - TX) * 255 / TW);
    if (valueOf(r) == _lastV[r]) return;            // nothing visibly changed -> no redraw
    _lastV[r] = valueOf(r);
    drawRow(r);
    if (r == 0) {                                   // volume: audible preview, throttled
      int dec = valueOf(0) * 100 / 255 / 10;
      if (dec != _beepDecile) { _beepDecile = dec; M5.Speaker.tone(1200, 30); }
    }
  }

  void draw() {
    M5.Display.fillScreen(COL_BG);
    Ui::statusBar(M5.Display);
    M5.Display.fillRect(0, HEADER_H, SCREEN_W, SUB, COL_BG);
    Ui::textLeft(M5.Display, "< BACK", 8, HEADER_H + SUB / 2, COL_ACCENT, COL_BG, 1);
    Ui::textRight(M5.Display, "SETTINGS", SCREEN_W - 8, HEADER_H + SUB / 2, COL_TEXT_DIM, COL_BG, 1);
    _lastV[0] = valueOf(0);
    _lastV[1] = valueOf(1);
    drawRow(0);
    drawRow(1);
    if (Led::ENABLED) drawLedButton();          // no RGB base -> no test button
    else Ui::textCentered(M5.Display, "tap or drag to adjust", SCREEN_W / 2, 224, COL_TEXT_DIM, COL_BG, 1);
  }

  // Render a row (label + value + slider) flicker-free via an off-screen canvas.
  void drawRow(int r) {
    int top  = rowTop(r);
    int v    = valueOf(r), pct = v * 100 / 255, fill = TW * v / 255;
    int lyL  = labelY(r) - top, tyL = trackY(r) - top;   // row-local y
    char b[8];
    snprintf(b, sizeof(b), "%d%%", pct);

    LovyanGFX& g  = _rowReady ? static_cast<LovyanGFX&>(_row) : static_cast<LovyanGFX&>(M5.Display);
    int        oy = _rowReady ? 0 : top;                 // canvas is row-local; display is absolute

    if (_rowReady) _row.fillScreen(COL_BG);
    else           M5.Display.fillRect(0, top, SCREEN_W, ROW_H, COL_BG);

    Ui::textLeft (g, r == 0 ? "VOLUME" : "BRIGHTNESS", 24, lyL + oy, COL_TEXT, COL_BG, 2);
    Ui::textRight(g, b, SCREEN_W - 24, lyL + oy, COL_ACCENT, COL_BG, 2);
    g.fillRoundRect(TX, tyL + oy, TW, TH, TH / 2, COL_CARD);
    if (fill > 0) g.fillRoundRect(TX, tyL + oy, fill, TH, TH / 2, COL_ACCENT);
    g.fillCircle(TX + fill, tyL + oy + TH / 2, 11, COL_TEXT);

    if (_rowReady) _row.pushSprite(0, top);
  }
};
