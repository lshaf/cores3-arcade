#pragma once
#include "screen/multi/Game2048.h"

// Single-player 2048 — reuses the multiplayer game, just sets single mode.
class Game2048Single : public Game2048 {
public:
  Game2048Single() { _single = true; }
};
