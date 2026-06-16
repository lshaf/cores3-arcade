#pragma once
#include "screen/multi/DodgeGame.h"

// Single-player Dodge — reuses the multiplayer game, just sets single mode.
class DodgeGameSingle : public DodgeGame {
public:
  DodgeGameSingle() { _single = true; }
};
