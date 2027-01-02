// Copyright 2027 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "Core/InputBot.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <string>
#include <tuple>
#include <vector>

#ifdef ANDROID
#include <sys/system_properties.h>
#endif

#include <fmt/chrono.h>
#include <fmt/format.h>

#include "Common/CommonTypes.h"
#include "Common/FileUtil.h"
#include "Common/IOFile.h"
#include "Common/TimeUtil.h"
#include "Core/ConfigManager.h"
#include "Core/Core.h"
#include "Core/CoreTiming.h"
#include "Core/HW/SystemTimers.h"
#include "Core/State.h"
#include "Core/System.h"
#include "InputCommon/GCPadStatus.h"
#include "VideoCommon/FrameDumper.h"
#include "VideoCommon/OnScreenDisplay.h"
#include "VideoCommon/PerformanceMetrics.h"

namespace InputBot
{
namespace
{
enum class Mode
{
  Off,
  Record,
  Play,
};

struct Entry
{
  u64 ticks;
  GCPadStatus status;
};

struct SkipChange
{
  u64 ticks;
  bool skip;
};

constexpr u64 SECONDS_PER_PICTURE = 5;
// Between two pictures, so that a picture is never taken while a state is saved or loaded.
constexpr u64 SECONDS_PER_CHECKPOINT = 15;
constexpr u64 FIRST_CHECKPOINT = 12;
constexpr u64 RECORDING_SECONDS = 60;
// Events run a few ticks late, and not by the same amount every time.
constexpr u64 TOLERANCES_PER_SECOND = 1000;

// Everything below is used on the CPU thread, except in Stop(), which runs after it has ended.
// The atomic ones are also used by the jobs for the checkpoints, on the host thread.
std::atomic<Mode> s_mode = Mode::Off;
std::atomic<bool> s_loading_checkpoint = false;
bool s_pictures = false;
// This run is the one that later runs are compared with.
bool s_is_reference = false;
std::string s_folder;
std::vector<Entry> s_entries;
size_t s_next = 0;
std::vector<SkipChange> s_skips;
size_t s_next_skip = 0;
bool s_current_skip = false;
GCPadStatus s_current;
u64 s_start_ticks = 0;
u64 s_next_second = 0;
u64 s_start_frames = 0;
std::chrono::steady_clock::time_point s_start_time;
File::IOFile s_input_file;
File::IOFile s_times_file;
File::IOFile s_skips_file;

std::string GetRequest()
{
#ifdef ANDROID
  char value[PROP_VALUE_MAX] = {};
  __system_property_get("debug.duo.bot", value);
  return value;
#else
  const char* const value = std::getenv("DUO_BOT");
  return value ? value : "";
#endif
}

std::string GetRootFolder()
{
  return File::GetUserPath(D_USER_IDX) + "InputBot/";
}

auto AsTuple(const GCPadStatus& s)
{
  return std::tie(s.button, s.stickX, s.stickY, s.substickX, s.substickY, s.triggerLeft,
                  s.triggerRight, s.analogA, s.analogB, s.isConnected);
}

void Write(File::IOFile& file, const std::string& line)
{
  file.WriteString(line);
  file.Flush();
}

bool ReadEntries(const std::string& filename)
{
  std::ifstream file(filename);
  std::string line;
  while (std::getline(file, line))
  {
    unsigned long long ticks;
    unsigned int button, x, y, cx, cy, l, r, a, b, connected;
    if (std::sscanf(line.c_str(), "%llu %x %u %u %u %u %u %u %u %u %u", &ticks, &button, &x, &y,
                    &cx, &cy, &l, &r, &a, &b, &connected) != 11)
    {
      continue;
    }

    Entry entry{.ticks = ticks, .status = {}};
    entry.status.button = static_cast<u16>(button);
    entry.status.stickX = static_cast<u8>(x);
    entry.status.stickY = static_cast<u8>(y);
    entry.status.substickX = static_cast<u8>(cx);
    entry.status.substickY = static_cast<u8>(cy);
    entry.status.triggerLeft = static_cast<u8>(l);
    entry.status.triggerRight = static_cast<u8>(r);
    entry.status.analogA = static_cast<u8>(a);
    entry.status.analogB = static_cast<u8>(b);
    entry.status.isConnected = connected != 0;
    s_entries.push_back(entry);
  }
  return !s_entries.empty();
}

void ReadSkips(const std::string& filename)
{
  std::ifstream file(filename);
  u64 ticks;
  int skip;
  while (file >> ticks >> skip)
    s_skips.push_back({ticks, skip != 0});
}

std::string FormatEntry(u64 ticks, const GCPadStatus& s)
{
  return fmt::format("{} {:04x} {} {} {} {} {} {} {} {} {}\n", ticks, s.button, s.stickX, s.stickY,
                     s.substickX, s.substickY, s.triggerLeft, s.triggerRight, s.analogA, s.analogB,
                     s.isConnected ? 1 : 0);
}

// Once per emulated second: real time and pictures so far, so that speed and frame rate can be
// calculated for every part of the run.
void OnSecond(Core::System& system, u64 second)
{
  const double real_seconds =
      std::chrono::duration<double>(std::chrono::steady_clock::now() - s_start_time).count();
  Write(s_times_file, fmt::format("{},{:.4f},{}\n", second, real_seconds,
                                  system.GetPerfMetrics().GetFrameCount() - s_start_frames));

  if (s_pictures && second % SECONDS_PER_PICTURE == 0 && g_frame_dumper)
  {
    g_frame_dumper->SaveScreenshot(
        fmt::format("{}{}-{:04}.png", s_folder, s_is_reference ? "rec" : "play", second));
  }
}

// States can't be saved or loaded in the middle of an event, so the host thread has to ask for it.
void OnCheckpoint(u64 second)
{
  const std::string filename = fmt::format("{}checkpoint-{:04}.sav", s_folder, second);
  if (s_mode == Mode::Record)
  {
    Core::QueueHostJob([filename](Core::System& system) {
      if (s_mode == Mode::Record)
        State::SaveAs(system, filename);
    });
  }
  else if (File::Exists(filename))
  {
    Core::QueueHostJob([filename](Core::System& system) {
      if (s_mode != Mode::Play)
        return;
      s_loading_checkpoint = true;
      State::LoadAs(system, filename);
    });
  }
}
}  // namespace

void Stop()
{
  s_loading_checkpoint = false;
  s_mode = Mode::Off;
  s_pictures = false;
  s_is_reference = false;
  s_entries.clear();
  s_skips.clear();
  s_next_skip = 0;
  s_current_skip = false;
  s_next = 0;
  s_current = {};
  s_input_file.Close();
  s_times_file.Close();
  s_skips_file.Close();
}

std::string OnBeforeStateLoad(const std::string& filename)
{
  if (s_loading_checkpoint)
    return filename;

  Stop();

  const std::string request = GetRequest();
  const std::string game = SConfig::GetInstance().GetGameID();

  if (request == "rec")
  {
    const auto local_time = Common::LocalTime(std::time(nullptr));
    if (!local_time)
      return filename;
    s_folder = fmt::format("{}{}-{:%Y%m%d-%H%M%S}/", GetRootFolder(), game, *local_time);
    if (!File::CreateFullPath(s_folder) ||
        !File::CopyRegularFile(filename, s_folder + "start.sav") ||
        !s_input_file.Open(s_folder + "input.txt", "wb") ||
        !s_times_file.Open(s_folder + "rec-times.csv", "wb") ||
        !s_skips_file.Open(s_folder + "skips.txt", "wb"))
    {
      Stop();
      OSD::AddMessage("Input bot: could not start the recording", OSD::Duration::NORMAL);
      return filename;
    }
    s_mode = Mode::Record;
    s_is_reference = true;
    s_pictures = true;
    return filename;
  }

  const bool check = request.starts_with("check:");
  if (!check && !request.starts_with("play:"))
    return filename;

  const std::string name = request.substr(request.find(':') + 1);
  if (!name.starts_with(game + "-") || name.find_first_of("/\\") != std::string::npos)
    return filename;

  s_folder = GetRootFolder() + name + "/";
  const std::string skips_name = s_folder + "skips.txt";
  const bool is_reference = !File::Exists(skips_name);
  if (!ReadEntries(s_folder + "input.txt") || !File::Exists(s_folder + "start.sav") ||
      !s_times_file.Open(s_folder + (is_reference ? "rec-times.csv" : "play-times.csv"), "wb") ||
      (is_reference && !s_skips_file.Open(skips_name, "wb")))
  {
    Stop();
    OSD::AddMessage("Input bot: could not read the recording", OSD::Duration::NORMAL);
    return filename;
  }
  if (!is_reference)
    ReadSkips(skips_name);
  s_is_reference = is_reference;
  s_mode = Mode::Play;
  s_pictures = check;
  return s_folder + "start.sav";
}

void OnAfterStateLoad(Core::System& system, bool success)
{
  if (s_mode == Mode::Off)
    return;
  if (!success)
  {
    Stop();
    return;
  }

  if (s_loading_checkpoint.exchange(false))
  {
    // The clock of the game is part of the state. Look up the input for the new moment.
    s_next = 0;
    s_next_skip = 0;
    return;
  }

  s_start_ticks = system.GetCoreTiming().GetTicks();
  s_start_frames = system.GetPerfMetrics().GetFrameCount();
  s_start_time = std::chrono::steady_clock::now();
  s_next_second = 1;
  OSD::AddMessage(s_mode == Mode::Record ? "Input bot: recording" : "Input bot: playing",
                  OSD::Duration::SHORT);
}

void OnPadStatus(Core::System& system, int pad_num, GCPadStatus* status)
{
  if (s_mode == Mode::Off || pad_num != 0)
    return;

  const u64 now = system.GetCoreTiming().GetTicks();
  if (now < s_start_ticks)
  {
    Stop();
    return;
  }
  const u64 ticks = now - s_start_ticks;
  const u64 tolerance = system.GetSystemTimers().GetTicksPerSecond() / TOLERANCES_PER_SECOND;
  const u64 second = ticks / system.GetSystemTimers().GetTicksPerSecond();

  if (s_mode == Mode::Record)
  {
    if (s_entries.empty() || AsTuple(*status) != AsTuple(s_current))
    {
      s_current = *status;
      if (s_entries.empty())
        s_entries.push_back({ticks, *status});
      Write(s_input_file, FormatEntry(ticks, *status));
    }
  }
  else
  {
    while (s_next < s_entries.size() && s_entries[s_next].ticks <= ticks + tolerance)
      s_current = s_entries[s_next++].status;
    *status = s_current;
  }

  if (second >= s_next_second)
  {
    s_next_second = second + 1;
    OnSecond(system, second);
    // Keeps the length of the recording, also when nothing was pressed at the end.
    if (s_mode == Mode::Record)
      Write(s_input_file, FormatEntry(ticks, s_current));

    if (s_mode == Mode::Record && second >= RECORDING_SECONDS)
    {
      OSD::AddMessage("Input bot: one minute recorded, finished", OSD::Duration::VERY_LONG);
      Stop();
      return;
    }
    if (second % SECONDS_PER_CHECKPOINT == FIRST_CHECKPOINT)
      OnCheckpoint(second);
  }

  if (s_mode == Mode::Play && s_next == s_entries.size())
  {
    OSD::AddMessage("Input bot: finished", OSD::Duration::NORMAL);
    Write(s_times_file, "end\n");
    Stop();
  }
}

bool OnVISkip(Core::System& system, bool skip)
{
  const u64 now = system.GetCoreTiming().GetTicks();
  if (s_mode == Mode::Off || now < s_start_ticks)
    return skip;

  const u64 ticks = now - s_start_ticks;
  if (s_is_reference)
  {
    if (skip != s_current_skip)
      Write(s_skips_file, fmt::format("{} {}\n", ticks, skip ? 1 : 0));
    s_current_skip = skip;
    return skip;
  }

  const u64 tolerance = system.GetSystemTimers().GetTicksPerSecond() / TOLERANCES_PER_SECOND;
  while (s_next_skip < s_skips.size() && s_skips[s_next_skip].ticks <= ticks + tolerance)
    s_current_skip = s_skips[s_next_skip++].skip;
  return s_current_skip;
}
}  // namespace InputBot
