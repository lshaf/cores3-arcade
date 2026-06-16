#pragma once
#include "screen/multi/FlappyGame.h"

// Single-player Flappy — reuses the multiplayer game, just sets single mode.
class FlappyGameSingle : public FlappyGame {
public:
  FlappyGameSingle() { _single = true; }
};
