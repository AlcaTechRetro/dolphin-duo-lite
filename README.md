# Dolphin Duo Lite

Dolphin Duo Lite is a fork of the [Dolphin](https://github.com/dolphin-emu/dolphin) GameCube emulator for the Retroid Pocket Duo Lite. It targets the Snapdragon 665 and Adreno 610, where demanding GameCube games do not reach full speed in stock Dolphin.

It is based on Dolphin 2612-93 and is not affiliated with the Dolphin Emulator Project.

[Download 1.1](https://github.com/AlcaTechRetro/dolphin-duo-lite/releases/latest) | [Changelog](CHANGELOG.md) | [Performance](docs/duo-lite/performance.md) | [Comparison](#comparison-with-other-emulators) | [Controls](docs/duo-lite/controls.md)

<p>
  <img src="docs/duo-lite/screenshots/metroid-prime.jpg" width="32%" alt="Metroid Prime">
  <img src="docs/duo-lite/screenshots/sunshine.jpg" width="32%" alt="Super Mario Sunshine">
  <img src="docs/duo-lite/screenshots/melee.jpg" width="32%" alt="Super Smash Bros. Melee">
  <img src="docs/duo-lite/screenshots/mario-kart.jpg" width="32%" alt="Mario Kart: Double Dash">
  <img src="docs/duo-lite/screenshots/paper-mario.jpg" width="32%" alt="Paper Mario: The Thousand-Year Door">
  <img src="docs/duo-lite/screenshots/rogue-leader.jpg" width="32%" alt="Star Wars Rogue Squadron II: Rogue Leader">
</p>

Screenshots from the console at native resolution, cropped to 4:3.

## Comparison with other emulators

Dolphin Duo Lite against official Dolphin, MMJR and MMJR2, for every game tested so far.

FPS. "Full" is the speed the game was made for. PAL games run at 25 or 50 instead of 30 or 60 unless they have a 60 Hz mode.

| Game | Full | Duo Lite | Other emulators, same GPU (Adreno 610) | Result |
|---|--:|---|---|---|
| Super Mario Sunshine | 30 | 30 | "A big nope" on Snapdragon 662, no FPS given [[1]](https://www.joeysretrohandhelds.com/reviews/mangmi-air-x-review/) | Ahead |
| Paper Mario: The Thousand-Year Door | 60 | 60 indoors | Dolphin 2512: 40, or 30-35 in busy areas with the default driver, PAL [[2]](https://emurank.com/en/games/paper-mario-the-thousand-year-door-nintendo-gamecube). MMJR: 25 [[2]](https://emurank.com/en/games/paper-mario-the-thousand-year-door-nintendo-gamecube) | Ahead |
| Metroid Prime | 60 | 47-53 | Dolphin on the Duo Lite: "plays well enough", FPS fluctuates [[3]](https://gardinerbryant.com/hands-on-with-retroid-pocket-duo-lite-not-quite-magic-but-close/) | No FPS to compare |
| F-Zero GX | 60 | 21-27 at the race start (1.0), 39 on the paused 30-car grid (1.1), 57 on open track | Dolphin 2509: about half speed, PAL [[4]](https://emurank.com/en/games/f-zero-gx-nintendo-gamecube) | Ahead on open track |
| Super Smash Bros. Melee | 60 | 59-60 | Dolphin on the Duo Lite: pauses during special attacks, slower above 1x [[5]](https://darylbaxter.com/posts/retroid-pocket-duo-lite-review/) | No FPS to compare |
| Mario Kart: Double Dash | 60 | 52-59 | MMJR2: 55-60, PAL [[6]](https://emurank.com/en/games/mario-kart-double-dash-nintendo-gamecube). MMJR2, our test: 53 with VBI Skip. Dolphin on the Duo Lite: "not super stable" [[3]](https://gardinerbryant.com/hands-on-with-retroid-pocket-duo-lite-not-quite-magic-but-close/) | Not ahead |
| The Wind Waker | 30 | 28.5-30 | MMJR2: 28-30, PAL, lag in the first forest [[7]](https://emurank.com/en/games/the-legend-of-zelda-the-wind-waker-nintendo-gamecube) | Equal |
| Twilight Princess, opening | 30 | 30, wolf scene 25 | MMJR2 and Dolphin 2603a, our test: the same. Dolphin 2606a: 30, then freezes in Link's house [[8]](https://emurank.com/en/games/the-legend-of-zelda-twilight-princess-nintendo-gamecube) | Equal |
| Rogue Leader | 60 | 56 in the Death Star mission | MMJR2, our test: 25-34% speed in a different mission | Ahead |
| TimeSplitters: Future Perfect | 60 | 44-47.5 | No report found | Unknown |
| Resident Evil 4 | 30 | 30 | No report found | Unknown |
| Super Monkey Ball | 60 | 60 | No report found | Unknown |

* Ahead: Paper Mario, F-Zero GX on open track, Rogue Leader and Super Mario Sunshine.
* About equal: The Wind Waker and the Twilight Princess opening.
* Not ahead: Mario Kart. It is close to the MMJR2 reports. VBI Skip made our speed display show 100%, but the race clock did not run faster, so it is not used.
* No FPS to compare: Metroid Prime and Super Smash Bros. Melee. Reviewers describe uneven speed in stock Dolphin on the Duo Lite, without numbers.
* Unknown: TimeSplitters, Resident Evil 4 and Super Monkey Ball.

Our numbers come from the Retroid Pocket Duo Lite. Most of the others are reports by reviewers and players, so scenes, regions and settings differ. This is a rough guide, not a benchmark.

### Other budget handhelds

| Game | Duo Lite | Other device |
|---|--:|---|
| Super Mario Sunshine | 30 | Retroid Pocket 3+ (Tiger T618), Dolphin 2412: 20. AYANEO Pocket Air Mini (Helio G90T), MMJR2: 25 [[9]](https://emurank.com/en/games/super-mario-sunshine-nintendo-gamecube) |
| Metroid Prime | 47-53 | AYANEO Pocket Air Mini (Helio G90T), Dolphin 2606a: 20 [[10]](https://emurank.com/en/games/metroid-prime-nintendo-gamecube) |

### Notes

* The Adreno 610 reports are from the MANGMI Air X (Snapdragon 662), except where the Duo Lite is named. CPU-Monkey lists the Snapdragon 662 and 665 with the same cores, clock speed and GPU [[11]](https://www.cpu-monkey.com/en/cpu_group-qualcomm_snapdragon_662_665). Other sites list slightly different clocks.
* Duo Lite numbers were measured from 27 to 29 December 2026 with versions 1.0 and 1.1 and the development builds before them, in short scenes at native resolution. [performance.md](docs/duo-lite/performance.md) lists the results of 1.1.
* A side-by-side test of Dolphin Duo Lite and MMJR2 in identical scenes has not been done.
* "Skip EFB Access from CPU" and "Ignore Format Changes", used in the MMJR2 report of 55-60 FPS for Mario Kart, are already on in Dolphin Duo Lite.
* Sources read on 28 December 2026.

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

The settings and button layouts used for testing are in [docs/duo-lite/config](docs/duo-lite/config). To use them, close the app and copy them to `Android/data/org.dolphinemu.duo/files` with adb.

Threaded recording, which makes F-Zero GX and Rogue Leader faster, is only on when their files from that folder are used, or when `BackendThreadedRecording = True` is set under `[Video_Settings]` in the game's settings file.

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
