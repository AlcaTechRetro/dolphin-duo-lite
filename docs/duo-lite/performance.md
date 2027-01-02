# Performance

Measured on one Retroid Pocket Duo Lite at native resolution. FPS is the number of new frames shown on screen, read from SurfaceFlinger. Most results are one to three runs of a short scene, so differences of 1-2 FPS are noise.

| Game | Scene | Before | After | Change |
|---|---|--:|--:|---|
| TimeSplitters: Future Perfect | Canyon scene | 28.8 | 47.5 | Deferred occlusion queries |
| Metroid Prime | Opening area | 42 | 52 | Wait loop skipping |
| Super Mario Sunshine | Swimming, menu | 24 | 30 | EFB copy staging buffers |
| F-Zero GX | 30-car grid | 28 | 33.5 | `SyncGpuMaxDistance = 2000000` |
| Super Monkey Ball | Level 1 | 54-56 | 60 | Dual core with SyncGPU |
| Rogue Leader | Bomb explosions | 33 | 39 | Early build against stock Dolphin |

## Version 1.1.1

One run of the built-in Speed Test per game: 15 seconds from a save state. Measured with the last development builds before 1.1.1, with the second screen off.

| Game | Scene | FPS | Game speed |
|---|---|--:|--:|
| Paper Mario: The Thousand-Year Door | Mario's house | 60 | 100% |
| Super Monkey Ball | Level 1 | 60 | 100% |
| Super Smash Bros. Melee | Fight | 60 | 100% |
| Super Mario Sunshine | Swimming | 30 | 100% |
| Resident Evil 4 | Map screen | 30 | 100% |
| The Wind Waker | Outset Island | 30 | 100% |
| Mario Kart: Double Dash | Race start | 60 (59 with the second screen) | 100% (99%) |
| Rogue Leader | Death Star | 59 | 99% |
| Metroid Prime | Opening area | 58 | 96% |
| TimeSplitters: Future Perfect | Canyon scene | 49 | 82% |
| F-Zero GX | 30-car grid, paused | 48 | 80% |

PAL versions at 50 Hz:

| Game | Scene | Before | After |
|---|---|--:|--:|
| Rogue Squadron II | One recorded minute of the Death Star mission, three replays | 95% speed, 48 FPS | 100% speed, 49 FPS |
| Rogue Squadron II | Stormtrooper intro | 75-79% speed, 37-40 FPS | 99-100% speed, 31-36 FPS |
| Need for Speed: Underground 2 | Race start | 70% speed, 27 FPS | 100% speed, 30 FPS |
| F-Zero GX | 30-car grid, paused | - | 96% speed, 48 FPS |
| Paper Mario: The Thousand-Year Door | Crowd | - | 100% speed, 50 FPS |

The recorded minute still has two seconds at 93-95%. The intro has one slower moment while the scene loads.

## Version 1.1

One run of the built-in Speed Test per game: 15 seconds from a save state, with the settings in [config](config/GameSettings).

| Game | Scene | FPS | Game speed |
|---|---|--:|--:|
| Paper Mario: The Thousand-Year Door | Mario's house | 60 | 100% |
| Super Monkey Ball | Level 1 | 60 | 100% |
| Super Smash Bros. Melee | Fight | 60 | 100% |
| Super Mario Sunshine | Swimming | 30 | 100% |
| Resident Evil 4 | Map screen | 30 | 100% |
| Mario Kart: Double Dash | Race start | 59 | 99% |
| The Wind Waker | Outset Island | 29 | 97% |
| Rogue Leader | Death Star | 56 | 94% |
| Metroid Prime | Opening area | 53 | 89% |
| TimeSplitters: Future Perfect | Canyon scene | 44 | 75% |
| F-Zero GX | 30-car grid, paused | 39 | 65% |

## Notes

Unless noted, "before" is the previous development build, not stock Dolphin.

Not at full speed yet: F-Zero GX, TimeSplitters and Metroid Prime. Twilight Princess was not measured on 1.1 or 1.1.1. Long sessions and complete playthroughs have not been tested.
