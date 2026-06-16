#pragma once
#include "screen/multi/SnakeGame.h"

// Single-player Snake — reuses the multiplayer game, just sets single mode.
class SnakeGameSingle : public SnakeGame {
public:
  SnakeGameSingle() { _single = true; }
};
