#pragma once
#include "screen/multi/BalloonGame.h"

// Single-player Balloon — reuses the multiplayer game, just sets single mode.
class BalloonGameSingle : public BalloonGame {
public:
  BalloonGameSingle() { _single = true; }
};
