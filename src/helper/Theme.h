#pragma once
#include <M5Unified.h>
#include <cstdint>
#include <cstdio>
#include <cmath>

// ---------------------------------------------------------------------------
// Firmware identity (shown top-left in the status bar)
// ---------------------------------------------------------------------------
#define FW_NAME    "CoreS3 Arcade"
#define FW_VERSION "0.1"

// ---------------------------------------------------------------------------
// Screen geometry (CoreS3 is 320 x 240 in landscape, rotation 1)
// ---------------------------------------------------------------------------
constexpr int SCREEN_W = 320;
constexpr int SCREEN_H = 240;
constexpr int HEADER_H = 24;          // status-bar height

// ---------------------------------------------------------------------------
// Palette
// ---------------------------------------------------------------------------
constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

constexpr uint16_t COL_BG       = rgb565( 18,  20,  28);
constexpr uint16_t COL_HEADER   = rgb565( 10,  11,  16);
constexpr uint16_t COL_CARD     = rgb565( 34,  38,  52);
constexpr uint16_t COL_CARD_HI  = rgb565( 46,  54,  82);
constexpr uint16_t COL_ACCENT   = rgb565( 80, 200, 255);   // player 1 / focus
constexpr uint16_t COL_ACCENT2  = rgb565(255, 165,  70);   // player 2
constexpr uint16_t COL_TEXT     = rgb565(236, 239, 246);
constexpr uint16_t COL_TEXT_DIM = rgb565(140, 146, 162);
constexpr uint16_t COL_GOOD     = rgb565( 90, 220, 120);
constexpr uint16_t COL_WARN     = rgb565(240, 200,  70);
constexpr uint16_t COL_BAD      = rgb565(240,  90,  90);

// Which player count is playing, picked on the home menu.
enum class Mode { Single, Multi };

// Text rotation for vertical-split duels: each player faces in from one side.
// Swap these two values if a player sees upside-down/mirrored text on hardware.
constexpr float ANG_LEFT  = 90.0f;    // faces the player on the LEFT half
constexpr float ANG_RIGHT = 270.0f;   // faces the player on the RIGHT half

// ---------------------------------------------------------------------------
// Small drawing helpers shared by every screen / game. They take a LovyanGFX&
// so the exact same code draws onto the live display or onto an off-screen
// M5Canvas (used for flicker-free scrolling).
// ---------------------------------------------------------------------------
namespace Ui {

inline void textCentered(LovyanGFX& g, const char* s, int cx, int cy,
                         uint16_t fg, uint16_t bg, uint8_t size) {
  g.setTextSize(size);
  g.setTextColor(fg, bg);
  g.setCursor(cx - g.textWidth(s) / 2, cy - g.fontHeight() / 2);
  g.print(s);
}

inline void textLeft(LovyanGFX& g, const char* s, int x, int cy,
                     uint16_t fg, uint16_t bg, uint8_t size) {
  g.setTextSize(size);
  g.setTextColor(fg, bg);
  g.setCursor(x, cy - g.fontHeight() / 2);
  g.print(s);
}

inline void textRight(LovyanGFX& g, const char* s, int xr, int cy,
                      uint16_t fg, uint16_t bg, uint8_t size) {
  g.setTextSize(size);
  g.setTextColor(fg, bg);
  g.setCursor(xr - g.textWidth(s), cy - g.fontHeight() / 2);
  g.print(s);
}

// Centered text rotated by `angle` degrees, for vertical-split duels where each
// player faces a different way. Drawn through a temporary sprite with a
// transparent background, so only the glyphs land on screen.
inline void textRot(const char* s, int cx, int cy, uint16_t fg, uint8_t size, float angle) {
  M5Canvas spr(&M5.Display);
  spr.setColorDepth(16);
  spr.setTextSize(size);
  int w = spr.textWidth(s) + 4, h = spr.fontHeight() + 4;
  if (!spr.createSprite(w, h)) return;
  spr.fillScreen(0);                  // 0 = transparent sentinel
  spr.setTextSize(size);
  spr.setTextColor(fg, 0);
  spr.setCursor((w - spr.textWidth(s)) / 2, (h - spr.fontHeight()) / 2);
  spr.print(s);
  spr.setPivot(w / 2.0f, h / 2.0f);
  M5.Display.setPivot(cx, cy);
  spr.pushRotated(angle, 0);
}

// A simple person silhouette (round head + rounded-shoulders torso).
inline void person(LovyanGFX& g, int cx, int cy, float s, uint16_t color) {
  g.fillCircle(cx, cy - (int)(14 * s), (int)(8 * s), color);
  int bw = (int)(30 * s), bh = (int)(22 * s);
  g.fillRoundRect(cx - bw / 2, cy - (int)(2 * s), bw, bh, (int)(10 * s), color);
}

// A simple gear / cog icon (settings). `hole` is the colour shown through the
// centre (use the surface the icon sits on).
inline void gear(LovyanGFX& g, int cx, int cy, int r, uint16_t color, uint16_t hole) {
  const int teeth = 8;
  for (int i = 0; i < teeth; i++) {
    float a = i * (6.2832f / teeth);
    g.fillCircle(cx + (int)(cosf(a) * r), cy + (int)(sinf(a) * r), r * 22 / 100, color);
  }
  g.fillCircle(cx, cy, r * 72 / 100, color);
  g.fillCircle(cx, cy, r * 30 / 100, hole);
}

// Battery icon + percentage, right-aligned to rightX.
inline void battery(LovyanGFX& g, int rightX, int cy) {
  int  lvl      = M5.Power.getBatteryLevel();         // 0..100, or <0 if unknown
  bool charging = ((int)M5.Power.isCharging() == 1);  // is_charging == 1

  const int bw = 24, bh = 12, nub = 2;
  int bx = rightX - bw - nub;
  int by = cy - bh / 2;

  uint16_t col = charging ? COL_ACCENT
               : (lvl < 0) ? COL_TEXT_DIM
               : (lvl >= 50) ? COL_GOOD
               : (lvl >= 20) ? COL_WARN
                             : COL_BAD;

  g.drawRoundRect(bx, by, bw, bh, 2, COL_TEXT_DIM);
  g.fillRect(bx + bw, cy - 3, nub, 6, COL_TEXT_DIM);
  int innerW = bw - 4;
  int fillW  = (lvl < 0) ? 0 : innerW * lvl / 100;
  if (fillW > 0) g.fillRect(bx + 2, by + 2, fillW, bh - 4, col);

  char buf[8];
  if (lvl < 0) snprintf(buf, sizeof(buf), "--");
  else         snprintf(buf, sizeof(buf), "%d%%", lvl);
  textRight(g, buf, bx - 5, cy, COL_TEXT, COL_HEADER, 1);
}

// Top status bar: firmware name on the left, battery on the right.
inline void statusBar(LovyanGFX& g) {
  g.fillRect(0, 0, SCREEN_W, HEADER_H, COL_HEADER);
  g.drawFastHLine(0, HEADER_H - 1, SCREEN_W, COL_CARD);
  textLeft(g, FW_NAME, 8, HEADER_H / 2, COL_TEXT, COL_HEADER, 1);
  battery(g, SCREEN_W - 8, HEADER_H / 2);
}

}  // namespace Ui
