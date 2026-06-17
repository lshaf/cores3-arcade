#pragma once
#include "screen/multi/SwipeGame.h"

// Single-player Swipe Rush — reuses the multiplayer game, just sets single mode.
class SwipeGameSingle : public SwipeGame {
public:
  SwipeGameSingle() { _single = true; }
};
