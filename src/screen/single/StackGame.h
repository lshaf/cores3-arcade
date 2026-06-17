#pragma once
#include "screen/multi/StackGame.h"

// Single-player Stack — reuses the multiplayer game, just sets single mode.
class StackGameSingle : public StackGame {
public:
  StackGameSingle() { _single = true; }
};
