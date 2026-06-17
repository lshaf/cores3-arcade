#pragma once
#include "screen/multi/OddOneGame.h"

// Single-player Odd One Out — reuses the multiplayer game, just sets single mode.
class OddOneGameSingle : public OddOneGame {
public:
  OddOneGameSingle() { _single = true; }
};
