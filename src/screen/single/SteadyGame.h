#pragma once
#include "screen/multi/SteadyGame.h"

// Single-player Steady Hand — reuses the multiplayer game, just sets single mode.
class SteadyGameSingle : public SteadyGame {
public:
  SteadyGameSingle() { _single = true; }
};
