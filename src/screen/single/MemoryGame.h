#pragma once
#include "screen/multi/MemoryGame.h"

// Single-player Memory. Reuses the whole multiplayer game and only sets the
// single attribute, so run() plays one round instead of the two-player hand-off.
class MemoryGameSingle : public MemoryGame {
public:
  MemoryGameSingle() { _single = true; }
};
