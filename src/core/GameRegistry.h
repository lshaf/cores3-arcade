#pragma once
#include <cstring>
#include "core/Game.h"
#include "screen/multi/SpeedTapGame.h"
#include "screen/single/SpeedTapGame.h"
#include "screen/multi/MemoryGame.h"
#include "screen/single/MemoryGame.h"
#include "screen/multi/MathGame.h"
#include "screen/single/MathGame.h"
#include "screen/multi/ReactionGame.h"
#include "screen/single/ReactionGame.h"
#include "screen/multi/SwipeGame.h"
#include "screen/single/SwipeGame.h"
#include "screen/multi/StroopGame.h"
#include "screen/single/StroopGame.h"
#include "screen/multi/StopBarGame.h"
#include "screen/single/StopBarGame.h"
#include "screen/multi/RhythmGame.h"
#include "screen/single/RhythmGame.h"
#include "screen/multi/PongGame.h"
#include "screen/single/PongGame.h"
#include "screen/multi/TiltGame.h"
#include "screen/single/TiltGame.h"
#include "screen/multi/ShakeGame.h"
#include "screen/single/ShakeGame.h"
#include "screen/multi/SpinGame.h"
#include "screen/single/SpinGame.h"
#include "screen/multi/BlowPlaneGame.h"
#include "screen/single/BlowPlaneGame.h"
#include "screen/multi/ShoutGame.h"
#include "screen/single/ShoutGame.h"
#include "screen/multi/BalloonGame.h"
#include "screen/single/BalloonGame.h"
#include "screen/multi/LongBreathGame.h"
#include "screen/single/LongBreathGame.h"
// --- single-only (long / endless sessions; no pass-and-play) ---------------
#include "screen/multi/SnakeGame.h"
#include "screen/single/SnakeGame.h"
#include "screen/multi/DodgeGame.h"
#include "screen/single/DodgeGame.h"
#include "screen/multi/FlappyGame.h"
#include "screen/single/FlappyGame.h"
#include "screen/multi/MazeGame.h"
#include "screen/single/MazeGame.h"
#include "screen/multi/StackGame.h"
#include "screen/single/StackGame.h"
#include "screen/multi/Game2048.h"
#include "screen/single/Game2048.h"
#include "screen/single/BreakoutGame.h"
#include "screen/single/ClimberGame.h"
#include "screen/single/TetrisGame.h"
#include "screen/single/DiceGame.h"             // single-only toy (no leaderboard)
// --- multiplayer-only (split screen) ---------------------------------------
#include "screen/multi/TapWarGame.h"
#include "screen/multi/ReactionDuelGame.h"
#include "screen/multi/CatchDuelGame.h"
#include "screen/multi/BombPassGame.h"

// The catalogue of games, resolved per mode. Rule of thumb:
//   - split-screen duels  -> multiplayer only
//   - short timed sessions -> both modes (a game plus a thin single subclass)
//   - long / endless games -> single only (handing a long run over is no fun)
namespace Games {

inline Game** forMode(Mode m, int& count) {
  if (m == Mode::Single) {
    static SpeedTapGameSingle   speedTap;
    static MemoryGameSingle     memory;
    static MathGameSingle       math;
    static ReactionGameSingle   reaction;
    static SwipeGameSingle      swipe;
    static StroopGameSingle     stroop;
    static StopBarGameSingle    stopbar;
    static RhythmGameSingle     rhythm;
    static PongGameSingle       pong;
    static TiltGameSingle       tilt;
    static ShakeGameSingle      shake;
    static SpinGameSingle       spin;
    static SnakeGameSingle      snake;        // single-only below: endless / long
    static DodgeGameSingle      dodge;
    static FlappyGameSingle     flappy;
    static MazeGameSingle       maze;
    static StackGameSingle      stack;
    static BreakoutGame         breakout;
    static ClimberGame          climber;
    static Game2048Single       g2048;
    static TetrisGame           tetris;
    static BlowPlaneGameSingle  blow;
    static ShoutGameSingle      shout;
    static BalloonGameSingle    balloon;
    static LongBreathGameSingle longBreath;
    static DiceGame             dice;         // toy (no leaderboard)
    static Game* arr[] = { &speedTap, &memory, &math, &reaction, &swipe, &stroop, &stopbar, &rhythm,
                           &pong, &tilt, &shake, &spin,
                           &snake, &dodge, &flappy, &maze, &stack, &breakout, &climber, &g2048, &tetris,
                           &blow, &shout, &balloon, &longBreath, &dice };
    count = (int)(sizeof(arr) / sizeof(arr[0]));
    return arr;
  } else {
    static SpeedTapGame speedTap;
    static MemoryGame   memory;
    static MathGame     math;
    static ReactionGame reaction;
    static SwipeGame    swipe;
    static StroopGame   stroop;
    static StopBarGame  stopbar;
    static RhythmGame   rhythm;
    static PongGame     pong;
    static TiltGame     tilt;
    static ShakeGame    shake;
    static SpinGame     spin;
    static BlowPlaneGame   blow;
    static ShoutGame       shout;
    static BalloonGame     balloon;
    static LongBreathGame  longBreath;
    static TapWarGame       tapWar;     // split-screen, multiplayer only
    static ReactionDuelGame reactDuel;
    static CatchDuelGame    catchDuel;
    static BombPassGame     bomb;
    static Game* arr[] = { &speedTap, &memory, &math, &reaction, &swipe, &stroop, &stopbar, &rhythm,
                           &pong, &tilt, &shake, &spin,
                           &blow, &shout, &balloon, &longBreath,
                           &tapWar, &reactDuel, &catchDuel, &bomb };
    count = (int)(sizeof(arr) / sizeof(arr[0]));
    return arr;
  }
}

inline int   count(Mode m)        { int c; forMode(m, c); return c; }
inline Game* get(Mode m, int i)   { int c; Game** a = forMode(m, c); return (i >= 0 && i < c) ? a[i] : nullptr; }

// Is a game (by title) registered in the given mode? Used to tell single-only
// games (e.g. 2048, Tetris) from games that play in both.
inline bool hasMode(Mode m, const char* title) {
  int c; Game** a = forMode(m, c);
  for (int i = 0; i < c; i++)
    if (strcmp(a[i]->title(), title) == 0) return true;
  return false;
}

}  // namespace Games
