#pragma once
#include "screen/multi/TiltCatchGame.h"

// Single-player Tilt Catch — reuses the multiplayer game, just sets single mode.
class TiltCatchGameSingle : public TiltCatchGame {
public:
  TiltCatchGameSingle() { _single = true; }
};
