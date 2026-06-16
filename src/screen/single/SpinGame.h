#pragma once
#include "screen/multi/SpinGame.h"

// Single-player Spin — reuses the multiplayer game, just sets single mode.
class SpinGameSingle : public SpinGame {
public:
  SpinGameSingle() { _single = true; }
};
