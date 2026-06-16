#pragma once
#include "screen/multi/SpeedTapGame.h"

// Single-player Speed Tap. Reuses the entire multiplayer game and only sets the
// single attribute, so run() plays one round instead of the two-player hand-off.
class SpeedTapGameSingle : public SpeedTapGame {
public:
  SpeedTapGameSingle() { _single = true; }
};
