#pragma once
#include "screen/multi/GoNoGoGame.h"

// Single-player Go / No-Go — reuses the multiplayer game, just sets single mode.
class GoNoGoGameSingle : public GoNoGoGame {
public:
  GoNoGoGameSingle() { _single = true; }
};
