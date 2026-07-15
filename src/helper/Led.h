#pragma once
#include <Adafruit_NeoPixel.h>

// The M5GO3 Bottom carries 10 WS2812 RGB LEDs (5 a side); its data line is wired
// to GPIO 5. Everything goes through one lazily-built strip so any screen or game
// can flash the bar without owning the driver.
namespace Led {

constexpr int PIN = 5, COUNT = 10;

inline Adafruit_NeoPixel& strip() {
  static Adafruit_NeoPixel s(COUNT, PIN, NEO_GRB + NEO_KHZ800);
  return s;
}

inline void begin() {
  strip().begin();
  strip().setBrightness(60);          // 10 LEDs at full white would pull ~600mA
  strip().clear();
  strip().show();
}

inline void off() { strip().clear(); strip().show(); }

inline void solid(uint8_t r, uint8_t g, uint8_t b) {
  for (int i = 0; i < COUNT; i++) strip().setPixelColor(i, strip().Color(r, g, b));
  strip().show();
}

inline void win()  { solid(0, 210, 60); }      // player 1 took it
inline void lose() { solid(220, 30, 30); }
inline void tie()  { solid(190, 150, 0); }

// One frame of a rolling rainbow — call repeatedly with an advancing phase.
inline void rainbow(uint16_t phase) {
  for (int i = 0; i < COUNT; i++)
    strip().setPixelColor(i, Adafruit_NeoPixel::ColorHSV((uint16_t)(phase + (uint32_t)i * 65536 / COUNT)));
  strip().show();
}

}  // namespace Led
