// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "Common/CommonTypes.h"

struct PortableVertexDeclaration;

// Moves parts of a game's 2D display, such as the map, from the game picture to a second screen.
// The parts are taken out while the game draws them, so they disappear from the game picture and
// have no background behind them. Only games listed in HudSplit.cpp are supported.
namespace HudSplit
{
constexpr u32 WIDTH = 640;
constexpr u32 HEIGHT = 480;

enum class Result
{
  Keep,  // Draw to the game picture as usual.
  Move,  // The second picture has been set up as the target for this draw.
  Skip,  // Belongs on the second screen, but this frame is not shown there.
};

// Called by the video thread.
Result BeginDraw(const PortableVertexDeclaration& declaration, const u8* vertices, u32 count);
void BindGamePicture();
void EndFrame();
void Shutdown();

// Called by the user interface. Nothing is moved while there is no second screen.
void SetEnabled(bool enabled);
// Copies the newest picture (RGBA) unless it was fetched before.
bool FetchPicture(void* out, u32 out_stride_bytes);
}  // namespace HudSplit
