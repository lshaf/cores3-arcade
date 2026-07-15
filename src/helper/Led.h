#pragma once
#include <cstdint>

// RGB LED bar — the M5GO3 Bottom fits 10 x WS2812 (5 a side) on GPIO 5.
//
// Not every unit has that base, so the driver sits behind USE_RGB_LED, which
// platformio.ini defines by default. Drop that flag (and the Adafruit NeoPixel
// lib_dep) and every call below compiles away to nothing — no game or screen
// needs an #ifdef of its own. Override RGB_LED_PIN / RGB_LED_COUNT to suit a
// different addon.
#ifndef USE_RGB_LED
#define USE_RGB_LED 0
#endif
#ifndef RGB_LED_PIN
#define RGB_LED_PIN 5
#endif
#ifndef RGB_LED_COUNT
#define RGB_LED_COUNT 10
#endif

#if USE_RGB_LED
#include <Adafruit_NeoPixel.h>
#endif

namespace Led {

#if USE_RGB_LED

constexpr bool ENABLED = true;
constexpr int  PIN = RGB_LED_PIN, COUNT = RGB_LED_COUNT;

inline Adafruit_NeoPixel& strip() {
  static Adafruit_NeoPixel s(COUNT, PIN, NEO_GRB + NEO_KHZ800);
  return s;
}

inline void begin() {
  strip().begin();
  strip().setBrightness(60);          // the whole bar at full white would pull ~600mA
  strip().clear();
  strip().show();
}

inline void off() { strip().clear(); strip().show(); }

inline void solid(uint8_t r, uint8_t g, uint8_t b) {
  for (int i = 0; i < COUNT; i++) strip().setPixelColor(i, strip().Color(r, g, b));
  strip().show();
}

// One frame of a rolling rainbow — call repeatedly with an advancing phase.
inline void rainbow(uint16_t phase) {
  for (int i = 0; i < COUNT; i++)
    strip().setPixelColor(i, Adafruit_NeoPixel::ColorHSV((uint16_t)(phase + (uint32_t)i * 65536 / COUNT)));
  strip().show();
}

#else   // ---- no RGB base fitted: every entry point is a no-op ----------------

constexpr bool ENABLED = false;

inline void begin() {}
inline void off() {}
inline void solid(uint8_t, uint8_t, uint8_t) {}
inline void rainbow(uint16_t) {}

#endif

inline void win()  { solid(0, 210, 60); }      // player 1 took it
inline void lose() { solid(220, 30, 30); }
inline void tie()  { solid(190, 150, 0); }

}  // namespace Led
