// Copyright 2026 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

struct GCPadStatus;

namespace Core
{
class CPUThreadGuard;
}

// Twin stick controls for the GameCube version of Metroid Prime (GM8E01, revision 2): the main
// stick moves and strafes, the C-stick turns and aims. Holding R makes the C-stick select beams.
// The game code changes and addresses come from PrimeHack (https://github.com/shiiion/dolphin).
// Enabled with TwinStick = True in the [Duo] section of the game INI.
namespace PrimeTwinStick
{
void Load();
void Shutdown();
// Called once per field on the CPU thread, when guest memory can be accessed safely.
void OnFrame(const Core::CPUThreadGuard& guard);
// Called for each controller poll on the CPU thread. Takes the C-stick away from the game.
void OnPadStatus(int device_number, GCPadStatus* status);
}  // namespace PrimeTwinStick
