#pragma once
#include <Preferences.h>

// Persistent app settings (volume, brightness) in NVS — kept separate from the
// LittleFS leaderboard files so they aren't mistaken for a game. Written on
// adjust-release (not per drag pixel) to limit flash wear.
namespace Settings {

inline Preferences& store() { static Preferences p; return p; }

inline void begin() { store().begin("cfg", false); }

inline int  volume()     { return store().getInt("vol", 128); }
inline int  brightness() { return store().getInt("bri", 160); }

inline void setVolume(int v)     { store().putInt("vol", v); }
inline void setBrightness(int v) { store().putInt("bri", v); }

}  // namespace Settings
