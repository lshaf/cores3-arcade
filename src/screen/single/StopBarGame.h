#pragma once
#include "screen/multi/StopBarGame.h"

// Single-player Stop the Bar — reuses the multiplayer game, just sets single mode.
class StopBarGameSingle : public StopBarGame {
public:
  StopBarGameSingle() { _single = true; }
};
