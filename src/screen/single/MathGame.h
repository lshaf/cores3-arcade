#pragma once
#include "screen/multi/MathGame.h"

// Single-player Math Blitz. Reuses the whole multiplayer game and only sets the
// single attribute, so run() plays one round instead of the two-player hand-off.
class MathGameSingle : public MathGame {
public:
  MathGameSingle() { _single = true; }
};
