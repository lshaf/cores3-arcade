#pragma once
#include "screen/multi/ShakeGame.h"

// Single-player Shake — reuses the multiplayer game, just sets single mode.
class ShakeGameSingle : public ShakeGame {
public:
  ShakeGameSingle() { _single = true; }
};
