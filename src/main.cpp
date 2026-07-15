#include <M5Unified.h>
#include "helper/Theme.h"
#include "helper/Led.h"
#include "core/Screen.h"
#include "core/Game.h"
#include "core/GameRegistry.h"
#include "core/ScoreBoard.h"
#include "core/Settings.h"
#include "screen/MenuScreen.h"
#include "screen/GameSelectScreen.h"
#include "screen/SettingsScreen.h"
#include "screen/LeaderboardScreen.h"

// Screens are long-lived; the router points at the current screen and acts on
// the Nav it returns each tick. A game is launched by calling its run(), which
// knows its own mode (single vs multiplayer hand-off).
static MenuScreen        menuScreen;
static GameSelectScreen  selectScreen;
static SettingsScreen    settingsScreen;
static LeaderboardScreen leaderboardScreen;
static Screen*           current = nullptr;

static void show(Screen* s) {
  current = s;
  s->onEnter();
}

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  M5.Display.setRotation(1);          // landscape, 320 x 240
  M5.Display.setTextWrap(false);
  Settings::begin();                  // NVS-backed volume / brightness
  M5.Display.setBrightness(Settings::brightness());
  M5.Speaker.setVolume(Settings::volume());
  Led::begin();                       // M5GO3 Bottom RGB bar on GPIO 5
  ScoreBoard::begin();                // mount LittleFS, seed demo scores on first boot
  show(&menuScreen);
}

void loop() {
  Nav nav = current->update();        // each screen calls M5.update() itself

  switch (nav.action) {
    case Nav::ToSelect:
      selectScreen.setMode(nav.mode);
      show(&selectScreen);
      break;

    case Nav::ToMenu:
      show(&menuScreen);
      break;

    case Nav::ToSettings:
      show(&settingsScreen);
      break;

    case Nav::ToLeaderboard:
      show(&leaderboardScreen);
      break;

    case Nav::Play: {
      Game* g = Games::get(selectScreen.mode(), nav.gameIndex);
      if (g) g->run();                // blocking session (single or hand-off)
      show(&selectScreen);            // back to the list afterwards
      break;
    }

    case Nav::None:
    default:
      break;
  }

  delay(5);
}
