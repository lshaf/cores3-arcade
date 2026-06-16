#pragma once
#include "screen/multi/ShoutGame.h"

// Single-player Shout — reuses the multiplayer game, just sets single mode.
class ShoutGameSingle : public ShoutGame {
public:
  ShoutGameSingle() { _single = true; }
};
