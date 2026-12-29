# Changelog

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
