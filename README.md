# 🎮 CoreS3 Arcade

A pocket arcade firmware for the **M5Stack CoreS3** — a touchscreen mini-console
with **46 games** that use the screen, the motion sensor, and the microphone.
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
| **Stack** — time the drop | **Tetris** — centred well |
| ![Stack](assets/screen-stack.png) | ![Tetris](assets/screen-tetris.png) |
| **Breakout** — tilt the paddle | **Tilt Climber** — tilt to steer |
| ![Breakout](assets/screen-breakout.png) | ![Tilt Climber](assets/screen-climber.png) |
| **Stroop** — tap the INK colour | **Rhythm Tap** — tap to the beat |
| ![Stroop](assets/screen-stroop.png) | ![Rhythm Tap](assets/screen-rhythm.png) |
| **Stop the Bar** — stop in the green | **Steady Hand** — hold it still |
| ![Stop the Bar](assets/screen-stopbar.png) | ![Steady Hand](assets/screen-steady.png) |
| **Quick Order** — tap 1→9 fast | **Odd One Out** — spot the shade |
| ![Quick Order](assets/screen-quickorder.png) | ![Odd One Out](assets/screen-oddone.png) |
| **Dino Run** — jump the cacti | **Flood It** — flood the board |
| ![Dino Run](assets/screen-dino.png) | ![Flood It](assets/screen-flood.png) |
| **Math Duel** — split-screen duel | **Territory** — split-screen duel |
| ![Math Duel](assets/screen-mathduel.png) | ![Territory](assets/screen-territory.png) |
| **Sky Shooter** — tilt to fly, tap to shoot | **Tilt Catch** — tilt the basket |
| ![Sky Shooter](assets/screen-planeshooter.png) | ![Tilt Catch](assets/screen-tiltcatch.png) |
| **Match Three** — swipe to swap | **Higher or Lower** — call the next |
| ![Match Three](assets/screen-match3.png) | ![Higher or Lower](assets/screen-higherlower.png) |
| **Go / No-Go** — tap green, skip red | **Memory Match** — find the pairs |
| ![Go / No-Go](assets/screen-gonogo.png) | ![Memory Match](assets/screen-memorymatch.png) |
| **Lights Out** — turn them all off | **Odd Duel** — split-screen duel |
| ![Lights Out](assets/screen-lightsout.png) | ![Odd Duel](assets/screen-oddduel.png) |
| **Color Call** — split-screen duel | **Leaderboard** |
| ![Color Call](assets/screen-colorcall.png) | ![Leaderboard](assets/screen-leaderboard.png) |
| **Settings** | |
| ![Settings](assets/screen-settings.png) | |

---

## Features

- **Touch home menu** — a 2×2 grid: Single, Multi, Leaderboard, Settings.
- **Two modes** — most games play solo for score or pass-and-play for two
  (scores compared head-to-head); a few are single- or multiplayer-only.
- **Split-screen duels** — both players on one screen at once, each with text
  rotated to face them.
- **Per-game leaderboards** — top-5 for Single and Multi, persisted to LittleFS
  (one file per game under `/cs3-arcade`).
- **Persistent settings** — speaker volume and screen brightness, saved to NVS.
- **Flicker-free** — moving elements drawn through off-screen `M5Canvas` sprites
  and blitted in one shot.
- **Sound** — interaction beeps and per-game cues via the built-in speaker.

## Games

Which modes a game offers follows one rule: **split-screen → multiplayer only;
short timed sessions → both modes (hand the device over); long / endless games →
single only** (waiting out a long run is no fun in pass-and-play).

**Both modes** *(short, timed)*

- **Tap & timing** — Speed Tap · Memory · Math Blitz · Reaction · Swipe Rush ·
  Stroop · Stop the Bar · Rhythm Tap · Quick Order · Odd One Out · Higher or Lower ·
  Go / No-Go
- **Motion (IMU)** — Tilt · Shake · Spin · Pong · Steady Hand · Tilt Catch
- **Microphone** — Blow Plane · Shout · Balloon · Long Breath

**Single only** *(long / endless, leaderboard kept)* — Snake · Dodge · Flappy ·
Maze · Stack · Breakout · Tilt Climber · Dino Run · Sky Shooter · 2048 · Tetris ·
Flood It · Lights Out · Match Three · Memory Match · plus Shake Dice
*(a toy — no leaderboard)*

**Multiplayer only** *(split-screen duels)* — Tap War · Reaction Duel ·
Catch Duel · Bomb Pass · Math Duel · Territory · Odd Duel · Color Call

> 38 games in Single mode, 30 in Multi: 22 play in both modes; 15 endless/puzzle
> games (plus the Shake Dice toy) are single-only; the 8 duels are
> multiplayer-only.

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
