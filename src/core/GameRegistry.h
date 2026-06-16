#pragma once
#include "core/Game.h"
#include "screen/multi/SpeedTapGame.h"
#include "screen/single/SpeedTapGame.h"
#include "screen/multi/MemoryGame.h"
#include "screen/single/MemoryGame.h"
#include "screen/multi/MathGame.h"
#include "screen/single/MathGame.h"
#include "screen/multi/ReactionGame.h"
#include "screen/single/ReactionGame.h"
#include "screen/multi/SnakeGame.h"
#include "screen/single/SnakeGame.h"
#include "screen/multi/PongGame.h"
#include "screen/single/PongGame.h"
#include "screen/multi/TiltGame.h"
#include "screen/single/TiltGame.h"
#include "screen/multi/Game2048.h"
#include "screen/single/Game2048.h"
#include "screen/multi/FlappyGame.h"
#include "screen/single/FlappyGame.h"
#include "screen/multi/DodgeGame.h"
#include "screen/single/DodgeGame.h"
#include "screen/multi/ShakeGame.h"
#include "screen/single/ShakeGame.h"
#include "screen/multi/SpinGame.h"
#include "screen/single/SpinGame.h"
#include "screen/multi/MazeGame.h"
#include "screen/single/MazeGame.h"
#include "screen/single/DiceGame.h"   // single-only toy (no leaderboard)
#include "screen/multi/BlowPlaneGame.h"
#include "screen/single/BlowPlaneGame.h"
#include "screen/multi/ShoutGame.h"
#include "screen/single/ShoutGame.h"
#include "screen/multi/BalloonGame.h"
#include "screen/single/BalloonGame.h"
#include "screen/multi/LongBreathGame.h"
#include "screen/single/LongBreathGame.h"
#include "screen/multi/TapWarGame.h"          // multiplayer-only (split screen)
#include "screen/multi/ReactionDuelGame.h"    // multiplayer-only (split screen)
#include "screen/multi/CatchDuelGame.h"       // multiplayer-only (split screen)
#include "screen/multi/BombPassGame.h"        // multiplayer-only (split screen)

// The catalogue of games, resolved per mode. A game that supports both modes
// supplies a multiplayer instance and a single-player instance (the latter just
// extends the former). To add a game: drop its class in screen/multi (and a
// thin screen/single subclass), then list it below.
namespace Games {

inline Game** forMode(Mode m, int& count) {
  if (m == Mode::Single) {
    static SpeedTapGameSingle speedTap;
    static MemoryGameSingle   memory;
    static MathGameSingle     math;
    static ReactionGameSingle reaction;
    static SnakeGameSingle    snake;
    static PongGameSingle     pong;
    static TiltGameSingle     tilt;
    static Game2048Single     g2048;
    static FlappyGameSingle   flappy;
    static DodgeGameSingle    dodge;
    static ShakeGameSingle    shake;
    static SpinGameSingle     spin;
    static MazeGameSingle     maze;
    static BlowPlaneGameSingle blow;
    static ShoutGameSingle      shout;
    static BalloonGameSingle    balloon;
    static LongBreathGameSingle longBreath;
    static DiceGame             dice;          // single-only toy
    static Game* arr[] = { &speedTap, &memory, &math, &reaction, &snake,
                           &pong, &tilt, &dodge, &shake, &spin, &maze, &g2048, &flappy,
                           &blow, &shout, &balloon, &longBreath, &dice };
    count = (int)(sizeof(arr) / sizeof(arr[0]));
    return arr;
  } else {
    static SpeedTapGame speedTap;
    static MemoryGame   memory;
    static MathGame     math;
    static ReactionGame reaction;
    static SnakeGame    snake;
    static PongGame     pong;
    static TiltGame     tilt;
    static Game2048     g2048;
    static FlappyGame   flappy;
    static DodgeGame    dodge;
    static ShakeGame    shake;
    static SpinGame     spin;
    static MazeGame     maze;
    static BlowPlaneGame   blow;
    static ShoutGame       shout;
    static BalloonGame     balloon;
    static LongBreathGame  longBreath;
    static TapWarGame       tapWar;     // split-screen, multiplayer only
    static ReactionDuelGame reactDuel;
    static CatchDuelGame    catchDuel;
    static BombPassGame     bomb;
    static Game* arr[] = { &speedTap, &memory, &math, &reaction, &snake,
                           &pong, &tilt, &dodge, &shake, &spin, &maze, &g2048, &flappy,
                           &blow, &shout, &balloon, &longBreath,
                           &tapWar, &reactDuel, &catchDuel, &bomb };
    count = (int)(sizeof(arr) / sizeof(arr[0]));
    return arr;
  }
}

inline int   count(Mode m)        { int c; forMode(m, c); return c; }
inline Game* get(Mode m, int i)   { int c; Game** a = forMode(m, c); return (i >= 0 && i < c) ? a[i] : nullptr; }

}  // namespace Games
