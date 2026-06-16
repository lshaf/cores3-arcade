# 🎮 CoreS3 Arcade

A pocket arcade firmware for the **M5Stack CoreS3** — a touchscreen mini-console
with **22 games** that use the screen, the motion sensor, and the microphone.
Single-player high-score chasing and two-player pass-and-play or split-screen
duels, all on one device.

<p align="center">
  <img src="assets/menu-preview.png" width="520" alt="CoreS3 Arcade home menu">
</p>

Built with [PlatformIO](https://platformio.org/) (pioarduino fork) on
**M5Unified + M5GFX**.

---

## Screens

| Game selection | Speed Tap — gameplay |
| :---: | :---: |
| ![Game selection](assets/screen-games.png) | ![Speed Tap gameplay](assets/screen-speedtap.png) |
| **Maze** — tilt to roll | **Tap War** — split-screen duel |
| ![Maze](assets/screen-maze.png) | ![Tap War duel](assets/screen-duel.png) |
| **Leaderboard** | **Settings** |
| ![Leaderboard](assets/screen-leaderboard.png) | ![Settings](assets/screen-settings.png) |

---

## Features

- **Touch home menu** — a 2×2 grid: Single, Multi, Leaderboard, Settings.
- **Two modes per game** — solo for score, or pass-and-play for two players
  (scores compared head-to-head).
- **Split-screen duels** — both players on one screen at once, each with text
  rotated to face them.
- **Per-game leaderboards** — top-5 for Single and Multi, persisted to LittleFS
  (one file per game under `/cs3-arcade`).
- **Persistent settings** — speaker volume and screen brightness, saved to NVS.
- **Flicker-free** — moving elements drawn through off-screen `M5Canvas` sprites
  and blitted in one shot.
- **Sound** — interaction beeps and per-game cues via the built-in speaker.

## Games

**Touch & swipe** — Speed Tap · Memory · Math Blitz · Reaction · Snake · Dodge ·
2048 · Flappy

**Motion (IMU)** — Tilt · Pong · Maze · Shake · Spin

**Microphone (blow / shout)** — Blow Plane · Shout · Balloon · Long Breath

**Split-screen duels** *(two players, multiplayer only)* — Tap War ·
Reaction Duel · Catch Duel · Bomb Pass

**Single-only toy** — Shake Dice *(roll 3d6; no leaderboard)*

> 18 games in Single mode, 21 in Multi (the 4 duels are multiplayer-only; Shake
> Dice is single-only; the other 17 play in both modes).

## Hardware

M5Stack **CoreS3** — ESP32-S3, 320×240 capacitive touch LCD, BMI270 IMU,
PDM microphone, speaker, 16 MB flash + PSRAM. No extra parts needed.

---

## Build & flash

The `pio` CLI from the pioarduino VS Code extension isn't on `PATH` and needs a
recent dev core. Once, then per-shell:

```bash
pio upgrade --dev                                  # PlatformIO Core >= 6.2.0a1
export PATH="$HOME/.platformio/penv/bin:$PATH"
```

Then:

```bash
pio run                 # compile
pio run -t upload       # compile + flash over USB-C
pio device monitor      # serial console @ 115200
```

First build downloads the framework + toolchains (~3 min); later builds are a
few seconds.

---

## Project layout

```
src/
  main.cpp                 the only .cpp — wires up screens and the loop
  core/                    framework: Game, Screen, GameRegistry, ScoreBoard, Settings
  helper/                  Theme (palette + Ui:: draw helpers), Sound, MicIn
  screen/                  MenuScreen, GameSelectScreen, LeaderboardScreen, SettingsScreen
    multi/                 each game's multiplayer class (the gameplay lives here)
    single/               thin single-player subclasses (set the _single attribute)
scripts/                   gen_menu_image.py, gen_screens.py (README image renderers)
assets/                    rendered menu / screen mocks for this README
```

Every class is **header-only, one per file**. A game is authored as its
multiplayer class in `screen/multi/`; the single-player variant in
`screen/single/` just subclasses it and sets `_single`, so there's no gameplay
duplication. To add a game, drop the two headers in and register it in
[core/GameRegistry.h](src/core/GameRegistry.h).

The README images are generated mocks — regenerate them after a UI change with:

```bash
python scripts/gen_menu_image.py     # assets/menu-preview.*
python scripts/gen_screens.py        # assets/screen-*.png
```

## License

MIT
