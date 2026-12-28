# Changelog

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
