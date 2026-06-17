#pragma once
#include "screen/multi/StroopGame.h"

// Single-player Stroop — reuses the multiplayer game, just sets single mode.
class StroopGameSingle : public StroopGame {
public:
  StroopGameSingle() { _single = true; }
};
