#pragma once
#include "helper/Theme.h"

// A navigation request returned by a screen's update() each tick. Screens stay
// decoupled from the router: they describe where to go, main.cpp performs it.
struct Nav {
  enum Action { None, ToMenu, ToSelect, ToSettings, ToLeaderboard, Play };

  Action action    = None;
  Mode   mode      = Mode::Single;   // for ToSelect
  int    gameIndex = -1;             // for Play

  static Nav none()            { return {}; }
  static Nav toMenu()          { Nav n; n.action = ToMenu; return n; }
  static Nav toSelect(Mode m)  { Nav n; n.action = ToSelect; n.mode = m; return n; }
  static Nav toSettings()      { Nav n; n.action = ToSettings; return n; }
  static Nav toLeaderboard()   { Nav n; n.action = ToLeaderboard; return n; }
  static Nav play(int i)       { Nav n; n.action = Play; n.gameIndex = i; return n; }
};

// Base class for a full, navigable screen. onEnter() draws it once; update() is
// called every loop tick to handle touch and return a navigation request.
class Screen {
public:
  virtual ~Screen() {}
  virtual void onEnter() = 0;
  virtual Nav  update()  = 0;
};
