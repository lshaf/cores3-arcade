#pragma once
#include "screen/multi/LongBreathGame.h"

// Single-player Long Breath — reuses the multiplayer game, just sets single mode.
class LongBreathGameSingle : public LongBreathGame {
public:
  LongBreathGameSingle() { _single = true; }
};
