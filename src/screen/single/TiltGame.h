#pragma once
#include "screen/multi/TiltGame.h"

// Single-player Tilt — reuses the multiplayer game, just sets single mode.
class TiltGameSingle : public TiltGame {
public:
  TiltGameSingle() { _single = true; }
};
