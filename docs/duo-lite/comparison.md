# Comparison with other emulators

Dolphin Duo Lite against official Dolphin, MMJR and MMJR2 on the same class of hardware, for every game tested so far.

The Duo Lite numbers are our own. Most other numbers are reports by reviewers and players. Scenes, regions and settings differ, so this shows a rough picture and is not a benchmark.

## Results

FPS. "Full" is the speed the game was made for. PAL games run at 25 or 50 instead of 30 or 60 unless they have a 60 Hz mode.

| Game | Full | Duo Lite | Other emulators, same GPU (Adreno 610) | Result |
|---|--:|---|---|---|
| Super Mario Sunshine | 30 | 30 | "A big nope" on Snapdragon 662, no FPS given [1] | Ahead |
| Paper Mario: The Thousand-Year Door | 60 | 60 indoors | Dolphin 2512: 40, or 30-35 in busy areas with the default driver, PAL [2]. MMJR: 25 [2] | Ahead |
| Metroid Prime | 60 | 47-52 | Dolphin on the Duo Lite: "plays well enough", FPS fluctuates [3] | No FPS to compare |
| F-Zero GX | 60 | 21-27 at the start, 57 on open track | Dolphin 2509: about half speed, PAL [4] | Ahead on open track |
| Super Smash Bros. Melee | 60 | 59-60 | Dolphin on the Duo Lite: pauses during special attacks, slower above 1x [5] | No FPS to compare |
| Mario Kart: Double Dash | 60 | 52-58 | MMJR2: 55-60, PAL [6]. MMJR2, our test: 53 with VBI Skip. Dolphin on the Duo Lite: "not super stable" [3] | Not ahead |
| The Wind Waker | 30 | 28.5-30 | MMJR2: 28-30, PAL, lag in the first forest [7] | Equal |
| Twilight Princess, opening | 30 | 30, wolf scene 25 | MMJR2 and Dolphin 2603a, our test: the same. Dolphin 2606a: 30, then freezes in Link's house [8] | Equal |
| Rogue Leader | 60 | 56 in the Death Star mission | MMJR2, our test: 25-34% speed in a different mission | Ahead |
| TimeSplitters: Future Perfect | 60 | 47.5 | No report found | Unknown |
| Resident Evil 4 | 30 | 30 | No report found | Unknown |
| Super Monkey Ball | 60 | 60 | No report found | Unknown |

## What this shows

* Ahead: Paper Mario, F-Zero GX on open track, Rogue Leader and Super Mario Sunshine.
* About equal: The Wind Waker and the Twilight Princess opening.
* Not ahead: Mario Kart. MMJR2 does as well or slightly better, helped by skipping EFB access and video interrupts.
* No FPS to compare: Metroid Prime and Super Smash Bros. Melee. Reviewers describe uneven speed in stock Dolphin on the Duo Lite, without numbers.
* Unknown: TimeSplitters, Resident Evil 4 and Super Monkey Ball.

## Other chips in budget handhelds

| Game | Duo Lite | Other device |
|---|--:|---|
| Super Mario Sunshine | 30 | Retroid Pocket 3+ (Tiger T618), Dolphin 2412: 20. AYANEO Pocket Air Mini (Helio G90T), MMJR2: 25 [9] |
| Metroid Prime | 47-52 | AYANEO Pocket Air Mini (Helio G90T), Dolphin 2606a: 20 [10] |

## Notes

* The Adreno 610 reports are from the MANGMI Air X (Snapdragon 662), except where the Duo Lite is named. CPU-Monkey lists the Snapdragon 662 and 665 with the same cores, clock speed and GPU [11]. Other sites list slightly different clocks.
* Duo Lite numbers were measured on 27 and 28 December 2026 with version 1.0 and the development builds just before it, in short scenes at native resolution. 1.0 itself was checked again in Super Mario Sunshine (30) and Metroid Prime (50 on average).
* A side-by-side test of 1.0 and MMJR2 in identical scenes has not been done.

## Next to try

The MMJR2 report of 55-60 FPS in Mario Kart uses "Skip EFB Access from CPU" and "Ignore Format Changes" [6]. Neither has been tested in Dolphin Duo Lite yet.

## Sources

1. [Joey's Retro Handhelds, MANGMI Air X review](https://www.joeysretrohandhelds.com/reviews/mangmi-air-x-review/)
2. [EmuRank, Paper Mario: The Thousand-Year Door](https://emurank.com/en/games/paper-mario-the-thousand-year-door-nintendo-gamecube)
3. [Gardiner Bryant, Retroid Pocket Duo Lite hands-on](https://gardinerbryant.com/hands-on-with-retroid-pocket-duo-lite-not-quite-magic-but-close/)
4. [EmuRank, F-Zero GX](https://emurank.com/en/games/f-zero-gx-nintendo-gamecube)
5. [Daryl Baxter, Retroid Pocket Duo Lite review](https://darylbaxter.com/posts/retroid-pocket-duo-lite-review/)
6. [EmuRank, Mario Kart: Double Dash](https://emurank.com/en/games/mario-kart-double-dash-nintendo-gamecube)
7. [EmuRank, The Wind Waker](https://emurank.com/en/games/the-legend-of-zelda-the-wind-waker-nintendo-gamecube)
8. [EmuRank, Twilight Princess](https://emurank.com/en/games/the-legend-of-zelda-twilight-princess-nintendo-gamecube)
9. [EmuRank, Super Mario Sunshine](https://emurank.com/en/games/super-mario-sunshine-nintendo-gamecube)
10. [EmuRank, Metroid Prime](https://emurank.com/en/games/metroid-prime-nintendo-gamecube)
11. [CPU-Monkey, Snapdragon 662/665](https://www.cpu-monkey.com/en/cpu_group-qualcomm_snapdragon_662_665)

Pages read on 28 December 2026.
