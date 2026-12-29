// Copyright 2026 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "Core/PrimeTwinStick.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <numbers>

#include "Common/CommonTypes.h"
#include "Common/IniFile.h"
#include "Common/Logging/Log.h"
#include "Core/ConfigManager.h"
#include "Core/Core.h"
#include "Core/PowerPC/MMU.h"
#include "Core/PowerPC/PowerPC.h"
#include "Core/System.h"
#include "InputCommon/GCPadStatus.h"

namespace PrimeTwinStick
{
namespace
{
using MMU = PowerPC::MMU;

struct CodeChange
{
  u32 address;
  u32 value;
};

// clang-format off
constexpr auto CODE_CHANGES = std::to_array<CodeChange>({
    {0x8000e7f4, 0x60000000}, {0x8000e9f8, 0x60000000}, {0x8000facc, 0x4800022c},
    {0x80014aec, 0x4e800020}, {0x800171c4, 0x3b000001}, {0x800171c8, 0x8afd09d4},
    {0x800171cc, 0x53173672}, {0x800171d0, 0x9afd09d4}, {0x800171d4, 0x4e800020},
    {0x800ea6e0, 0x38810044}, {0x8017a970, 0x7fa3eb78}, {0x8017a974, 0x3881006c},
    {0x8017a978, 0x4bed885d}, {0x80287614, 0x4800000c}, {0x8028796c, 0x4bfffc71},
    {0x80287a08, 0x60000000}, {0x80287b48, 0x60000000}, {0x80287c14, 0x60000000},
    {0x80287c30, 0xc0228140}, {0x80287c34, 0xec1e07b2}, {0x80287c38, 0xfc000840},
    {0x80287c3c, 0x40810134}, {0x80287c40, 0xec1f07f2}, {0x80287c44, 0xfc000840},
    {0x80287c48, 0x40810128}, {0x80287c4c, 0xc01d0148}, {0x80287c50, 0xc03d014c},
    {0x80287c54, 0xec000032}, {0x80287c58, 0xec21007a}, {0x80287c5c, 0xfc200834},
    {0x80287c60, 0xec200830}, {0x80287c64, 0x3862df00}, {0x80287c68, 0x5400103a},
    {0x80287c6c, 0x7c601a14}, {0x80287c70, 0xc0030000}, {0x80287c74, 0xfc010040},
    {0x80287c78, 0x408100f8}, {0x80287c7c, 0xc07d00f8}, {0x80287c80, 0xc05d0148},
    {0x80287c84, 0xec420824}, {0x80287c88, 0xec4000b2}, {0x80287c8c, 0xd05d0148},
    {0x80287c90, 0xec4300b2}, {0x80287c94, 0xd05d010c}, {0x80287c98, 0xc05d014c},
    {0x80287c9c, 0xec420824}, {0x80287ca0, 0xec4000b2}, {0x80287ca4, 0xd05d014c},
    {0x80287ca8, 0xec4300b2}, {0x80287cac, 0xd05d0110}, {0x80287cb0, 0x480000c0},
    {0x80287d28, 0x60000000}, {0x80287d6c, 0x60000000}, {0x80287f50, 0xc022be70},
    {0x80287f54, 0xc002bc94}, {0x80287f58, 0xec3e0828}, {0x80287f5c, 0xfc200a10},
    {0x80287f60, 0xfc010040}, {0x80287f64, 0x4081002c}, {0x80287f68, 0x48328c99},
    {0x80287f6c, 0x4bd938a9}, {0x80287f70, 0x7c651b78}, {0x80287f74, 0x7fa3eb78},
    {0x80287f78, 0xc002be70}, {0x80287f7c, 0xd0210010}, {0x80287f80, 0xd0010014},
    {0x80287f84, 0xd0010018}, {0x80287f88, 0x38810010}, {0x805b0c00, 0x94210018},
    {0x805b0c04, 0x7c0802a6}, {0x805b0c08, 0x9001001c}, {0x805b0c0c, 0x80ada138},
    {0x805b0c10, 0x809d02c0}, {0x805b0c14, 0x2c040002}, {0x805b0c18, 0x38800004},
    {0x805b0c1c, 0x40820008}, {0x805b0c20, 0x809d02bc}, {0x805b0c24, 0x5484103a},
    {0x805b0c28, 0x7c642a14}, {0x805b0c2c, 0xc0230044}, {0x805b0c30, 0xc0430004},
    {0x805b0c34, 0xec6206f2}, {0x805b0c38, 0xc01d00f8}, {0x805b0c3c, 0xec210032},
    {0x805b0c40, 0xec211824}, {0x805b0c44, 0xc00300a4}, {0x805b0c48, 0xd0010010},
    {0x805b0c4c, 0xec210032}, {0x805b0c50, 0xc002be70}, {0x805b0c54, 0xfc1e0040},
    {0x805b0c58, 0xc002bdd0}, {0x805b0c5c, 0x40810008}, {0x805b0c60, 0xc002be80},
    {0x805b0c64, 0xec000072}, {0x805b0c68, 0xc0610010}, {0x805b0c6c, 0xec630828},
    {0x805b0c70, 0xec6307b2}, {0x805b0c74, 0xec00182a}, {0x805b0c78, 0xd0010018},
    {0x805b0c7c, 0xd0410014}, {0x805b0c80, 0x38610004}, {0x805b0c84, 0x389d0034},
    {0x805b0c88, 0x38bd0148}, {0x805b0c8c, 0x4bd627e9}, {0x805b0c90, 0xc0010018},
    {0x805b0c94, 0xc0210004}, {0x805b0c98, 0xec000828}, {0x805b0c9c, 0xc0210010},
    {0x805b0ca0, 0xec000824}, {0x805b0ca4, 0xc022bdd0}, {0x805b0ca8, 0xfc000840},
    {0x805b0cac, 0x4080000c}, {0x805b0cb0, 0xfc000890}, {0x805b0cb4, 0x48000014},
    {0x805b0cb8, 0xc022be80}, {0x805b0cbc, 0xfc000840}, {0x805b0cc0, 0x40810008},
    {0x805b0cc4, 0xfc000890}, {0x805b0cc8, 0xc0210014}, {0x805b0ccc, 0xec200072},
    {0x805b0cd0, 0x8001001c}, {0x805b0cd4, 0x7c0803a6}, {0x805b0cd8, 0x3821ffe8},
    {0x805b0cdc, 0x4e800020}, {0x805b2de0, 0x41480000}, {0x805b2de4, 0x41480000},
    {0x805b2de8, 0x41480000}, {0x805b2dec, 0x41480000}, {0x805b2df0, 0x41480000},
    {0x805b2df4, 0x41480000}, {0x805b2df8, 0x41480000}, {0x805b2dfc, 0x41480000},
});
// clang-format on

constexpr u32 STATE_MANAGER = 0x8045b208;
constexpr u32 TWEAK_PLAYER = 0x8045d268;
constexpr u32 ORBIT_STATE_GRAPPLE = 5;

constexpr float MAX_PITCH = 1.52f;
constexpr float PI = std::numbers::pi_v<float>;

bool s_enabled = false;
bool s_logged = false;
// Whether the player is walking around in first person, with no menu or map open.
bool s_first_person = false;
bool s_pitch_valid = false;
u32 s_player = 0;
float s_pitch = 0;
float s_look_x = 0;
float s_look_y = 0;
// Radians per second with the stick fully tilted.
float s_turn_speed = 0;
float s_aim_speed = 0;

u32 Read(const Core::CPUThreadGuard& guard, u32 address)
{
  return MMU::HostIsRAMAddress(guard, address) ? MMU::HostRead<u32>(guard, address) : 0;
}

float ReadF(const Core::CPUThreadGuard& guard, u32 address)
{
  return std::bit_cast<float>(Read(guard, address));
}

void WriteF(const Core::CPUThreadGuard& guard, u32 address, float value)
{
  if (MMU::HostIsRAMAddress(guard, address))
    MMU::HostWrite<u32>(guard, std::bit_cast<u32>(value), address);
}

// Whether the code we change is in memory, either as shipped or with our changes.
bool CodeIsLoaded(const Core::CPUThreadGuard& guard)
{
  const u32 free_look = Read(guard, 0x80014aec);
  const u32 cannon_bob = Read(guard, 0x800ea6e0);
  return (free_look == 0x9421ffb0 || free_look == 0x4e800020) &&
         (cannon_bob == 0x388100a4 || cannon_bob == 0x38810044);
}

void ApplyCodeChanges(const Core::CPUThreadGuard& guard)
{
  auto& system = guard.GetSystem();
  for (const CodeChange& change : CODE_CHANGES)
  {
    if (MMU::HostRead<u32>(guard, change.address) == change.value)
      continue;
    MMU::HostWrite<u32>(guard, change.value, change.address);
    system.GetPPCState().iCache.Invalidate(system.GetMemory(), system.GetJitInterface(),
                                           change.address);
  }
}

// Fine control near the center, full speed at the edge.
float Curve(u8 raw)
{
  const float value = std::clamp((raw - 128) / 100.f, -1.f, 1.f);
  constexpr float DEADZONE = 0.12f;
  const float magnitude = std::max(std::abs(value) - DEADZONE, 0.f) / (1.f - DEADZONE);
  return std::copysign(std::pow(magnitude, 1.6f), value);
}

// The pitch of the current camera, so that aiming goes on from there after a lock-on.
bool ReadCameraPitch(const Core::CPUThreadGuard& guard)
{
  const u32 camera_manager = Read(guard, STATE_MANAGER + 0x86c);
  const u32 object_list = Read(guard, STATE_MANAGER + 0x810);
  if (camera_manager == 0 || object_list == 0)
    return false;
  const u32 uid = Read(guard, camera_manager) >> 16;
  if (uid == 0xffff)
    return false;
  const u32 camera = Read(guard, object_list + ((uid & 0x3ff) << 3) + 4);
  if (camera == 0)
    return false;
  const float forward_z = ReadF(guard, camera + 0x34 + 0x24);
  if (!(std::abs(forward_z) <= 1.001f))
    return false;
  s_pitch = std::clamp(std::asin(std::clamp(forward_z, -1.f, 1.f)), -MAX_PITCH, MAX_PITCH);
  return true;
}
}  // namespace

void Load()
{
  Shutdown();
  const auto& config = SConfig::GetInstance();
  if (config.GetGameID() != "GM8E01" || config.GetRevision() != 2)
    return;

  Common::IniFile ini = config.LoadGameIni();
  auto* const section = ini.GetOrCreateSection("Duo");
  section->Get("TwinStick", &s_enabled, false);
  section->Get("TwinStickTurnSpeed", &s_turn_speed, 2.6f);
  section->Get("TwinStickAimSpeed", &s_aim_speed, 1.8f);
}

void Shutdown()
{
  s_enabled = false;
  s_logged = false;
  s_first_person = false;
  s_pitch_valid = false;
  s_player = 0;
  s_look_x = 0;
  s_look_y = 0;
}

void OnFrame(const Core::CPUThreadGuard& guard)
{
  if (!s_enabled)
    return;

  s_first_person = false;
  // The game's main executable is not loaded yet, or something else is running.
  if (Read(guard, 0x80000000) != 0x474d3845 || !CodeIsLoaded(guard))
    return;

  ApplyCodeChanges(guard);

  const u32 player = Read(guard, STATE_MANAGER + 0x84c);
  if (!MMU::HostIsRAMAddress(guard, player))
  {
    s_player = 0;
    return;
  }
  if (player != s_player)
  {
    s_player = player;
    s_pitch_valid = false;
  }

  // Third person (morph ball), or a menu or the map is open.
  if (Read(guard, player + 0x304) != 0 || Read(guard, STATE_MANAGER + 0xf90) != 0)
  {
    s_pitch_valid = false;
    return;
  }
  s_first_person = true;

  const u32 orbit_state = Read(guard, player + 0x314);
  if (orbit_state != 0 && orbit_state != ORBIT_STATE_GRAPPLE)
  {
    // Locked on: the game aims.
    if (ReadCameraPitch(guard))
      WriteF(guard, player + 0x3fc, s_pitch);
    return;
  }

  if (!s_pitch_valid)
  {
    s_pitch = std::clamp(ReadF(guard, player + 0x3fc), -MAX_PITCH, MAX_PITCH);
    s_pitch_valid = true;
  }
  if (std::isnan(s_pitch))
    s_pitch = 0;

  s_pitch = std::clamp(s_pitch + s_look_y * s_aim_speed / 60.f, -MAX_PITCH, MAX_PITCH);
  WriteF(guard, player + 0x3fc, s_pitch);
  WriteF(guard, TWEAK_PLAYER + 0x134, MAX_PITCH);
  WriteF(guard, player + 0x15c, 0.f);

  // The player's transform is a rotation around the vertical axis.
  const u32 transform = player + 0x34;
  const float forward_x = ReadF(guard, transform + 0x04);
  const float forward_y = ReadF(guard, transform + 0x14);
  if (std::abs(forward_x) + std::abs(forward_y) > 0.1f)
  {
    const float yaw = std::atan2(forward_y, forward_x) - s_look_x * s_turn_speed / 60.f - PI / 2.f;
    const float sy = std::sin(yaw);
    const float cy = std::cos(yaw);
    const std::array<float, 9> rotation{cy, -sy, 0, sy, cy, 0, 0, 0, 1};
    for (u32 i = 0; i < 9; ++i)
      WriteF(guard, transform + (i / 3) * 16 + (i % 3) * 4, rotation[i]);
  }

  // Turning with the main stick is replaced by strafing.
  for (u32 i = 0; i < 8; ++i)
  {
    WriteF(guard, TWEAK_PLAYER + 0x84 + i * 4, 0.f);
    WriteF(guard, TWEAK_PLAYER + 0x64 + i * 4, 0.f);
  }
  WriteF(guard, TWEAK_PLAYER + 0x2b0, 1000.f);
  WriteF(guard, TWEAK_PLAYER + 0x280, 4294967296.f);
  WriteF(guard, TWEAK_PLAYER + 0x180, 0.25f);

  if (!s_logged)
  {
    s_logged = true;
    NOTICE_LOG_FMT(VIDEO, "Twin stick controls active, player {:08x}, tweaks {:08x}", player,
                   Read(guard, 0x805a9d78));
  }
}

void OnPadStatus(int device_number, GCPadStatus* status)
{
  if (!s_enabled || device_number != 0)
    return;

  s_look_x = 0;
  s_look_y = 0;
  if (!s_first_person)
    return;

  if ((status->button & PAD_TRIGGER_R) != 0)
  {
    // R would stop the player to look around, which the C-stick does now.
    status->button &= ~PAD_TRIGGER_R;
    status->triggerRight = 0;
    return;
  }

  s_look_x = Curve(status->substickX);
  s_look_y = Curve(status->substickY);
  status->substickX = GCPadStatus::C_STICK_CENTER_X;
  status->substickY = GCPadStatus::C_STICK_CENTER_Y;
}
}  // namespace PrimeTwinStick
