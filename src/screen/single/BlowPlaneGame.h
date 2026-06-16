#pragma once
#include "screen/multi/BlowPlaneGame.h"

// Single-player Blow Plane — reuses the multiplayer game, just sets single mode.
class BlowPlaneGameSingle : public BlowPlaneGame {
public:
  BlowPlaneGameSingle() { _single = true; }
};
