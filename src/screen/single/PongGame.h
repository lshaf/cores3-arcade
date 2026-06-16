#pragma once
#include "screen/multi/PongGame.h"

// Single-player Pong — reuses the multiplayer game, just sets single mode.
class PongGameSingle : public PongGame {
public:
  PongGameSingle() { _single = true; }
};
