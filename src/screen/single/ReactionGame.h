#pragma once
#include "screen/multi/ReactionGame.h"

// Single-player Reaction — reuses the multiplayer game, just sets single mode.
class ReactionGameSingle : public ReactionGame {
public:
  ReactionGameSingle() { _single = true; }
};
