#pragma once
#include "screen/multi/RhythmGame.h"

// Single-player Rhythm Tap — reuses the multiplayer game, just sets single mode.
class RhythmGameSingle : public RhythmGame {
public:
  RhythmGameSingle() { _single = true; }
};
