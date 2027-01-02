# Changelog

## 1.1.1 (2027-01-02)

* Mario Kart: Double Dash (USA, one player): the map and the standings move to the second screen during a race. It can be turned off in the settings
* Star Wars: Rogue Squadron II (PAL): a recorded minute of the Death Star mission went from about 95% to 100% game speed, the stormtrooper intro from 75-79% to 99-100%. In heavy moments the game now draws fewer pictures (31-36 FPS in the intro) instead of slowing down
* New setting `AutoClockMinimum` under `[Core]`. It lowers the emulated CPU clock while the device can't keep up. It only suits games that follow time, and is only on for Rogue Squadron II (PAL)
* Need for Speed: Underground 2 (PAL): about 70% to 100% game speed at the race start
* Less waiting between the emulation threads in F-Zero GX, Metroid Prime and Rogue Leader
* The speed settings of the tested games are part of the app. Copying files is no longer needed
* Fixed: built-in game settings were not always updated with the app
* For testing: controller input can be recorded from a save state and replayed

## 1.1 (2026-12-29)

* Vulkan: optional threaded command recording. F-Zero GX's paused 30-car grid went from about 35 to 39.5 FPS, Rogue Leader from 55 to 57. It is off by default and on in the settings files for these two games
* Android: Speed Test in the in-game menu. It loads save state slot 1, measures 15 seconds and saves the result in `SpeedTests.csv`
* JitArm64: paired loads and stores are inlined and the cycle counter stays in a register
* FIFO batching continues after a game moves the FIFO, and uses small steps while a game moves a breakpoint
* Metroid Prime: optional two-stick controls, based on PrimeHack. Off by default and not tested in play yet

Known issue: TimeSplitters: Future Perfect showed the error "Unknown Opcode" once in a test build. The cause is unknown.

## 1.0 (2026-12-28)

First release.

* Vulkan: occlusion queries no longer stall the GPU (TimeSplitters: Future Perfect)
* Vulkan: right-sized staging buffers for EFB copies (Super Mario Sunshine)
* Vulkan: pipeline cache is written during play, so it survives a forced close
* Vulkan: descriptor sets are reused within a command buffer
* VideoCommon: shader UIDs, matrices and textures are only updated when they change
* Core: GPU wait loops are detected and skipped (Metroid Prime)
* JitArm64: faster dispatch, paired and single-byte stores, and performance counter reads
* FIFO commands are processed in batches
* Android: separate app ID, so it installs next to other Dolphin versions
