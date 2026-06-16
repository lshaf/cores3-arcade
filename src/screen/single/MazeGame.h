#pragma once
#include "screen/multi/MazeGame.h"

// Single-player Maze — reuses the multiplayer game, just sets single mode.
class MazeGameSingle : public MazeGame {
public:
  MazeGameSingle() { _single = true; }
};
