# Dolphin Duo Lite

Dolphin Duo Lite is a fork of the [Dolphin](https://github.com/dolphin-emu/dolphin) GameCube emulator for the Retroid Pocket Duo Lite. It targets the Snapdragon 665 and Adreno 610, where demanding GameCube games do not reach full speed in stock Dolphin.

It is based on Dolphin 2612-93 and is not affiliated with the Dolphin Emulator Project.

[Download 1.1.1](https://github.com/AlcaTechRetro/dolphin-duo-lite/releases/latest) | [Changelog](CHANGELOG.md) | [Performance](docs/duo-lite/performance.md) | [Comparison](#comparison-with-other-emulators) | [Controls](docs/duo-lite/controls.md)

<p>
  <img src="docs/duo-lite/screenshots/metroid-prime.jpg" width="32%" alt="Metroid Prime">
  <img src="docs/duo-lite/screenshots/sunshine.jpg" width="32%" alt="Super Mario Sunshine">
  <img src="docs/duo-lite/screenshots/melee.jpg" width="32%" alt="Super Smash Bros. Melee">
  <img src="docs/duo-lite/screenshots/mario-kart.jpg" width="32%" alt="Mario Kart: Double Dash">
  <img src="docs/duo-lite/screenshots/paper-mario.jpg" width="32%" alt="Paper Mario: The Thousand-Year Door">
  <img src="docs/duo-lite/screenshots/rogue-leader.jpg" width="32%" alt="Star Wars Rogue Squadron II: Rogue Leader">
</p>

Screenshots from the console at native resolution, cropped to 4:3.

## Second screen

<img src="docs/duo-lite/screenshots/mario-kart-two-screens.jpg" width="60%" alt="Mario Kart: Double Dash on both screens">

During a race in Mario Kart: Double Dash, the map and the standings are shown on the lower screen and no longer cover the game. This works in the USA version with one player; other versions and modes are not supported yet. It costs about 1% speed and can be turned off with "Use the Second Screen" in the settings.

On GammaOS, turn on "Dual Screen Mode" for the app in the Control Centre. Otherwise the Control Centre covers the lower screen.

## Comparison with other emulators

FPS on the same graphics chip (Adreno 610). Full speed is 60 or 30 in USA versions and mostly 50 or 25 in PAL versions.

| Game | Duo Lite | Dolphin | MMJR | MMJR2 |
|---|--:|--:|--:|--:|
| Super Mario Sunshine | 30 USA | - | - | - |
| Paper Mario: The Thousand-Year Door | 60 USA, 50 PAL | 30-40 PAL [[1]](https://emurank.com/en/games/paper-mario-the-thousand-year-door-nintendo-gamecube) | 25 [[1]](https://emurank.com/en/games/paper-mario-the-thousand-year-door-nintendo-gamecube) | - |
| F-Zero GX | 48 USA, 48 PAL | 25 PAL* [[2]](https://emurank.com/en/games/f-zero-gx-nintendo-gamecube) | - | - |
| Mario Kart: Double Dash | 60 USA | - | - | 55-60 PAL [[3]](https://emurank.com/en/games/mario-kart-double-dash-nintendo-gamecube) |
| Rogue Leader | 59 USA, 49 PAL | - | - | 15-20* |
| The Wind Waker | 30 USA | - | - | 28-30 PAL [[4]](https://emurank.com/en/games/the-legend-of-zelda-the-wind-waker-nintendo-gamecube) |
| Twilight Princess, opening | 30 USA | 30 | - | 30 |
| Metroid Prime | 58 USA | - | - | - |
| Super Smash Bros. Melee | 60 USA | - | - | - |
| Resident Evil 4 | 30 USA | - | - | - |
| Super Monkey Ball | 60 USA | - | - | - |
| TimeSplitters: Future Perfect | 49 USA | - | - | - |
| Need for Speed: Underground 2 | 30 PAL | - | - | - |

\- No number found. \* Calculated from the reported game speed: about half speed for F-Zero GX, 25-34% for Rogue Leader (our test, in a different mission).

Duo Lite numbers are our own, from one short scene per game, so other scenes can be slower. Numbers with a link are player reports with other scenes and settings. The others are our own tests. This is a rough guide, not a benchmark. All results are in [performance.md](docs/duo-lite/performance.md).

### Other handhelds

| Game | Duo Lite | Other device |
|---|--:|---|
| Super Mario Sunshine | 30 | 20, Retroid Pocket 3+, Dolphin 2412. 25, AYANEO Pocket Air Mini, MMJR2 [[5]](https://emurank.com/en/games/super-mario-sunshine-nintendo-gamecube) |
| Metroid Prime | 58 | 20, AYANEO Pocket Air Mini, Dolphin 2606a [[6]](https://emurank.com/en/games/metroid-prime-nintendo-gamecube) |

## Gains during development

| Game | Early build | 1.0 | Full speed |
|---|--:|--:|--:|
| TimeSplitters: Future Perfect | 28.8 | 47.5 | 60 |
| Metroid Prime | 42 | 52 | 60 |
| Super Mario Sunshine | 24 | 30 | 30 |

| Game | Threaded recording off | On | Full speed |
|---|--:|--:|--:|
| F-Zero GX, paused 30-car grid | 34.7 | 39.5 | 60 |
| Rogue Leader | 55.2 | 57 | 60 |

Average FPS in one fixed scene per game. The second table compares the same test build with the setting off and on, two runs each. Other scenes run faster or slower. See [performance.md](docs/duo-lite/performance.md) for all results.

## Requirements

* Retroid Pocket Duo Lite with Android 14. Other arm64 devices are untested.
* Your own GameCube game dumps.

## Known issues

* TimeSplitters: Future Perfect showed the error "Unknown Opcode" once in a test build. The cause is unknown and it has not come back since. If you see it, please open an issue.
* Long sessions and complete playthroughs have not been tested.

## Installation

Install `dolphin-duo-lite.apk` from the [releases page](https://github.com/AlcaTechRetro/dolphin-duo-lite/releases/latest). The app uses its own ID, `org.dolphinemu.duo`, and does not replace other Dolphin versions.

The speed settings of the tested games are part of the app. No other files are needed.

The button layouts and widescreen options used for testing are optional and are in [docs/duo-lite/config](docs/duo-lite/config). To use them, close the app and copy them to `Android/data/org.dolphinemu.duo/files` with adb.

Save states from other Dolphin versions do not load. Memory card saves can be imported.

## Building

```sh
git clone --recursive https://github.com/AlcaTechRetro/dolphin-duo-lite.git
cd dolphin-duo-lite/Source/Android
DUO_LTO=1 ./gradlew assembleRelease
```

Release builds need a signing key: `-Pkeystore`, `-Pstorepass`, `-Pkeyalias`, `-Pkeypass`. [AndroidSetup.md](AndroidSetup.md) covers the development environment.

## Credits

* The [Dolphin Emulator Project](https://dolphin-emu.org/)
* [dolphin-nx](https://github.com/NaGaa95/dolphin-nx) by NaGaa95, source of the FIFO batching, vertex loader and several JIT changes
* [PrimeHack](https://github.com/shiiion/dolphin), source of the game code changes and addresses for the Metroid Prime two-stick controls

## License

GPL-2.0-or-later, the same as Dolphin. See [COPYING](COPYING).
