#pragma once
#include "screen/multi/HigherLowerGame.h"

// Single-player Higher or Lower — reuses the multiplayer game, just sets single mode.
class HigherLowerGameSingle : public HigherLowerGame {
public:
  HigherLowerGameSingle() { _single = true; }
};
