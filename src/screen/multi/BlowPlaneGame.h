#pragma once
#include <M5Unified.h>
#include <esp_random.h>
#include "helper/Theme.h"
#include "helper/Sound.h"
#include "core/Game.h"

// Blow Plane — fly by BLOWING into the CoreS3 microphone. Loud breath = thrust
// up, silence = glide down. Thread the gaps. Score = gaps passed. The mic and
// speaker share I2S, so the speaker is muted during play (restored after).
// Playfield is a full off-screen canvas blitted once per frame -> no flicker.
class BlowPlaneGame : public Game {
public:
  const char* title() const override { return "Blow Plane"; }

  void drawIcon(LovyanGFX& g, int cx, int cy, int r, uint16_t color) const override {
    g.fillTriangle(cx + r, cy, cx - r, cy - r + 2, cx - r, cy + r - 2, color);
    g.fillRect(cx - r, cy - 2, r, 4, color);
  }

protected:
  int playRound(uint16_t /*accent*/) override {
    const int HUDH = 24;
    const int W = SCREEN_W, H = SCREEN_H - HUDH;
    const int PX = 60, R = 10;
    const int PW = 40, GAP = 92, SPACING = 160;
    const float G = 0.42f, SPD = 2.4f;

    M5Canvas cv(&M5.Display);
    cv.setPsram(true);
    if (!cv.createSprite(W, H)) {
      M5.Display.fillScreen(COL_BG);
      Ui::textCentered(M5.Display, "out of memory", SCREEN_W / 2, SCREEN_H / 2, COL_BAD, COL_BG, 2);
      delayUpdate(1200);
      return 0;
    }

    // Switch audio path to the microphone.
    M5.Speaker.end();
    bool mic = M5.Mic.begin();
    static int16_t buf[256];
    if (mic) M5.Mic.record(buf, 256, 16000);
    float loud = 0;

    if (!mic) {
      M5.Speaker.begin();
      M5.Display.fillScreen(COL_BG);
      Ui::textCentered(M5.Display, "mic not available", SCREEN_W / 2, SCREEN_H / 2, COL_BAD, COL_BG, 2);
      delayUpdate(1300);
      return 0;
    }

    struct Pipe { float x; int gap; bool passed; };
    Pipe pipes[6];
    int np = 0;
    pipes[np++] = { (float)(W + 20),           rndi(GAP / 2 + 16, H - GAP / 2 - 16), false };
    pipes[np++] = { (float)(W + 20 + SPACING), rndi(GAP / 2 + 16, H - GAP / 2 - 16), false };

    float py = H / 2.0f, vy = 0;
    int   score = 0;
    M5.Display.fillScreen(COL_BG);
    drawScore(score);
    Ui::textRight(M5.Display, "blow!", SCREEN_W - 10, 13, COL_TEXT_DIM, COL_BG, 1);

    for (;;) {
      M5.update();

      // mic loudness (non-blocking, DC-removed mean absolute deviation)
      if (!M5.Mic.isRecording()) {
        long sum = 0;
        for (int i = 0; i < 256; i++) sum += buf[i];
        int mean = (int)(sum / 256);
        long ad = 0;
        for (int i = 0; i < 256; i++) { int v = buf[i] - mean; ad += (v < 0) ? -v : v; }
        loud = ad / 256.0f;
        M5.Mic.record(buf, 256, 16000);
      }

      float blow = loud - 700.0f;               // threshold (tune to your mic)
      bool blowing = blow > 0;
      if (blowing) vy -= blow * 0.0018f;        // thrust proportional to loudness
      vy += G;
      if (vy < -7) vy = -7;
      if (vy > 7) vy = 7;
      py += vy;

      for (int i = 0; i < np; i++) pipes[i].x -= SPD;
      float rightmost = -1000;
      for (int i = 0; i < np; i++) if (pipes[i].x > rightmost) rightmost = pipes[i].x;
      if (rightmost < W - SPACING && np < 6)
        pipes[np++] = { rightmost + SPACING, rndi(GAP / 2 + 16, H - GAP / 2 - 16), false };
      int k = 0;
      for (int i = 0; i < np; i++) if (pipes[i].x > -PW) pipes[k++] = pipes[i];
      np = k;

      bool dead = false;
      if (py + R >= H) { py = H - R; dead = true; }
      if (py - R < 0)  { py = R; vy = 0; }
      for (int i = 0; i < np; i++) {
        int gt = pipes[i].gap - GAP / 2, gb = pipes[i].gap + GAP / 2;
        if (PX + R > pipes[i].x && PX - R < pipes[i].x + PW && (py - R < gt || py + R > gb)) dead = true;
        if (!pipes[i].passed && pipes[i].x + PW < PX) { pipes[i].passed = true; score++; drawScore(score); }
      }

      cv.fillScreen(COL_BG);
      for (int i = 0; i < np; i++) {
        int gt = pipes[i].gap - GAP / 2, gb = pipes[i].gap + GAP / 2;
        cv.fillRect((int)pipes[i].x, 0,  PW, gt,     COL_GOOD);
        cv.fillRect((int)pipes[i].x, gb, PW, H - gb, COL_GOOD);
      }
      if (blowing) cv.fillTriangle(PX - R, (int)py - 5, PX - R, (int)py + 5, PX - R - 12, (int)py, COL_BAD);  // thrust flame
      cv.fillTriangle(PX + R, (int)py, PX - R, (int)py - R + 2, PX - R, (int)py + R - 2, COL_WARN);            // plane
      cv.pushSprite(0, HUDH);

      if (dead) break;
      delay(8);
    }

    M5.Mic.end();
    M5.Speaker.begin();
    Sound::error();
    delayUpdate(650);
    return score;
  }

private:
  static int rndi(int lo, int hi) { return lo + (int)(esp_random() % (uint32_t)(hi - lo)); }

  void drawScore(int s) {
    M5.Display.fillRect(0, 4, 180, 18, COL_BG);
    char b[16];
    snprintf(b, sizeof(b), "SCORE  %d", s);
    Ui::textLeft(M5.Display, b, 10, 13, COL_TEXT, COL_BG, 2);
  }
};
