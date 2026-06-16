#pragma once
#include <M5Unified.h>

// Centralised UI sound effects. M5.Speaker.tone() is non-blocking (it plays via
// an I2S DMA buffer), so these are safe to call from draw/update code. The
// master volume is set in Settings, so muting there silences all of these.
namespace Sound {

inline void tap()    { M5.Speaker.tone(1800, 25); }   // light UI click
inline void select() { M5.Speaker.tone(1200, 45); }   // confirm / open
inline void ok()     { M5.Speaker.tone(1760, 90); }   // correct answer
inline void error()  { M5.Speaker.tone( 180, 170); }  // wrong / blocked

inline void note(float freq, uint32_t ms = 200) { M5.Speaker.tone(freq, ms); }

}  // namespace Sound
