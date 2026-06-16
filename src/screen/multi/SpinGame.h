#pragma once
#include <M5Unified.h>
#include <cmath>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Spin — whirl the CoreS3 around (flat, like a steering wheel) as much as you can
// in 15 seconds. Integrates the gyro's rotation; score is in tenths of a full
// turn (10 = one complete spin). An orbiting dot shows your rotation.
class SpinGame : public Game {
public:
  const char* title() const override { return "Spin"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    g.drawCircle(cx, cy, r, color);
    g.drawCircle(cx, cy, r - 1, color);
    g.fillTriangle(cx + r, cy - 5, cx + r, cy + 5, cx + r + 6, cy, color);   // arrowhead
  }

protected:
  int playRound(uint16_t accent) override {
    if (!M5.Imu.isEnabled()) {
      M5.Display.fillScreen(COL_BG);
      Ui::textCentered(M5.Display, "IMU not available", SCREEN_W / 2, SCREEN_H / 2, COL_BAD, COL_BG, 2);
      delayUpdate(1300);
      return 0;
    }

    const int CX = SCREEN_W / 2, CY = 132, R = 60;
    float total = 0, ang = 0, prev = 0;

    M5.Display.fillScreen(COL_BG);
    Ui::textCentered(M5.Display, "SPIN!", SCREEN_W / 2, 30, accent, COL_BG, 3);
    M5.Display.drawCircle(CX, CY, R, COL_CARD);
    M5.Display.fillCircle(CX, CY, 4, COL_TEXT_DIM);

    const uint32_t DUR = 15000;
    uint32_t start = millis(), last = start, lastUi = 0;
    for (;;) {
      M5.update();
      M5.Imu.update();
      uint32_t now = millis();
      if (now - start >= DUR) break;

      float gx = 0, gy = 0, gz = 0;
      M5.Imu.getGyro(&gx, &gy, &gz);
      float dt = (now - last) / 1000.0f;
      last = now;
      total += fabsf(gz) * dt;                       // total rotation magnitude (deg)
      ang   += gz * dt * 0.01745f;                   // radians, signed, for the dot

      int ox = CX + (int)(cosf(prev) * R), oy = CY + (int)(sinf(prev) * R);
      int nx = CX + (int)(cosf(ang) * R),  ny = CY + (int)(sinf(ang) * R);
      M5.Display.fillCircle(ox, oy, 8, COL_BG);
      M5.Display.drawCircle(CX, CY, R, COL_CARD);     // repair orbit if the dot clipped it
      M5.Display.fillCircle(nx, ny, 8, accent);
      prev = ang;

      if (now - lastUi > 70) { drawSpins(total); drawTimeBar(1.0f - (float)(now - start) / DUR, accent); lastUi = now; }
    }

    Sound::ok();
    return (int)(total / 36.0f);                      // tenths of a full turn
  }

private:
  void drawSpins(float deg) {
    M5.Display.fillRect(0, 200, SCREEN_W, 24, COL_BG);
    char b[24];
    snprintf(b, sizeof(b), "%d.%d spins", (int)(deg / 360), ((int)(deg / 36)) % 10);
    Ui::textCentered(M5.Display, b, SCREEN_W / 2, 212, COL_TEXT, COL_BG, 2);
  }

  void drawTimeBar(float frac, uint16_t col) {
    if (frac < 0) frac = 0;
    M5.Display.fillRect(0, 0, SCREEN_W, 4, COL_CARD);
    M5.Display.fillRect(0, 0, (int)(SCREEN_W * frac), 4, col);
  }
};
