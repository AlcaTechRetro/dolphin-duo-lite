// Copyright 2027 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <string>

struct GCPadStatus;

namespace Core
{
class System;
}

// Records what the game reads from the first controller, and plays it back at the same moments of
// emulated time. Both start when a save state is loaded. Meant for comparing speed and pictures
// between builds and settings with real play.
//
// The mode is read whenever a save state is loaded, from the Android property debug.duo.bot
// (DUO_BOT in the environment elsewhere):
//   rec          record into a new folder InputBot/<game>-<date>, with a copy of the save state
//   play:FOLDER  load the save state of that folder instead, and play its input
//   check:FOLDER the same, and also save a picture every five emulated seconds
// The graphics thread never runs exactly the same, so a run slowly becomes different. Recording
// therefore saves a state every 15 seconds, and playing loads it at the same moment.
// Recording ends after one minute.
//
// Without skips.txt in the folder, playing creates it, with new times and pictures to compare with.
namespace InputBot
{
// Returns the save state that should be loaded.
std::string OnBeforeStateLoad(const std::string& filename);
void OnAfterStateLoad(Core::System& system, bool success);
void OnPadStatus(Core::System& system, int pad_num, GCPadStatus* status);
// VBI Skip follows the real clock, so its decisions have to be repeated for an equal run.
bool OnVISkip(Core::System& system, bool skip);
void Stop();
}  // namespace InputBot
