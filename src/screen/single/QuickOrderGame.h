#pragma once
#include "screen/multi/QuickOrderGame.h"

// Single-player Quick Order — reuses the multiplayer game, just sets single mode.
class QuickOrderGameSingle : public QuickOrderGame {
public:
  QuickOrderGameSingle() { _single = true; }
};
