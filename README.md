# Dolphin Duo Lite

Dolphin Duo Lite is a fork of the [Dolphin](https://github.com/dolphin-emu/dolphin) GameCube emulator for the Retroid Pocket Duo Lite. It targets the Snapdragon 665 and Adreno 610, where demanding GameCube games do not reach full speed in stock Dolphin.

It is based on Dolphin 2612-93 and is not affiliated with the Dolphin Emulator Project.

[Download 1.0](https://github.com/AlcaTechRetro/dolphin-duo-lite/releases/latest) | [Changelog](CHANGELOG.md) | [Performance](docs/duo-lite/performance.md) | [Comparison](docs/duo-lite/comparison.md) | [Controls](docs/duo-lite/controls.md)

<p>
  <img src="docs/duo-lite/screenshots/metroid-prime.jpg" width="32%" alt="Metroid Prime">
  <img src="docs/duo-lite/screenshots/sunshine.jpg" width="32%" alt="Super Mario Sunshine">
  <img src="docs/duo-lite/screenshots/melee.jpg" width="32%" alt="Super Smash Bros. Melee">
  <img src="docs/duo-lite/screenshots/mario-kart.jpg" width="32%" alt="Mario Kart: Double Dash">
  <img src="docs/duo-lite/screenshots/paper-mario.jpg" width="32%" alt="Paper Mario: The Thousand-Year Door">
  <img src="docs/duo-lite/screenshots/rogue-leader.jpg" width="32%" alt="Star Wars Rogue Squadron II: Rogue Leader">
</p>

Screenshots from the console at native resolution, cropped to 4:3.

## Performance

| Game | Early build | 1.0 | Full speed |
|---|--:|--:|--:|
| TimeSplitters: Future Perfect | 28.8 | 47.5 | 60 |
| Metroid Prime | 42 | 52 | 60 |
| Super Mario Sunshine | 24 | 30 | 30 |

Average FPS in one fixed scene per game. Other scenes run faster or slower. See [performance.md](docs/duo-lite/performance.md) for all results.

Compared with reports for other emulators on the same GPU:

| Game | Duo Lite | Others |
|---|--:|---|
| Paper Mario: The Thousand-Year Door | 60 indoors | Dolphin 2512: 40 (PAL), MMJR: 25 |
| F-Zero GX | 21-57 | Dolphin 2509: about half speed (PAL) |
| The Wind Waker | 28.5-30 | MMJR2: 28-30 (PAL) |
| Mario Kart: Double Dash | 52-58 | MMJR2: 55-60 (PAL) |

Scenes and settings differ, so treat these as a rough guide. All 12 tested games and the sources are in [comparison.md](docs/duo-lite/comparison.md).

## Requirements

* Retroid Pocket Duo Lite with Android 14. Other arm64 devices are untested.
* Your own GameCube game dumps.

## Installation

Install `dolphin-duo-lite.apk` from the [releases page](https://github.com/AlcaTechRetro/dolphin-duo-lite/releases/latest). The app uses its own ID, `org.dolphinemu.duo`, and does not replace other Dolphin versions.

The settings and button layouts used for testing are in [docs/duo-lite/config](docs/duo-lite/config). To use them, close the app and copy them to `Android/data/org.dolphinemu.duo/files` with adb.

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

## License

GPL-2.0-or-later, the same as Dolphin. See [COPYING](COPYING).
