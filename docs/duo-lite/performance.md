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

Unless noted, "before" is the previous development build, not stock Dolphin.

Not at full speed yet: F-Zero GX, Metroid Prime, TimeSplitters and Rogue Leader. Long sessions and complete playthroughs have not been tested.
