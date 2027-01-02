// SPDX-License-Identifier: GPL-2.0-or-later

#include "VideoCommon/HudSplit.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cstring>
#include <limits>
#include <memory>
#include <mutex>
#include <vector>

#ifdef ANDROID
#include <android/log.h>
#include <sys/system_properties.h>
#endif

#include "Common/MathUtil.h"
#include "Common/Swap.h"

#include "Core/ConfigManager.h"
#include "Core/HW/Memmap.h"
#include "Core/System.h"

#include "VideoCommon/AbstractFramebuffer.h"
#include "VideoCommon/AbstractGfx.h"
#include "VideoCommon/AbstractStagingTexture.h"
#include "VideoCommon/AbstractTexture.h"
#include "VideoCommon/BPFunctions.h"
#include "VideoCommon/BPMemory.h"
#include "VideoCommon/CPMemory.h"
#include "VideoCommon/FramebufferManager.h"
#include "VideoCommon/NativeVertexFormat.h"
#include "VideoCommon/VideoBackendBase.h"
#include "VideoCommon/VideoConfig.h"
#include "VideoCommon/XFMemory.h"

namespace HudSplit
{
namespace
{
struct Box
{
  float left, top, right, bottom;
};

struct Part
{
  Box from;  // In the game picture, in its own pixels (usually 640x448).
  float x, y;
  float scale_x, scale_y;
};

struct Game
{
  const char* id;
  // Address of a pointer to an object that only exists while the display is shown, and the size
  // of that object as noted by the game's memory manager in front of it.
  u32 object_pointer;
  u32 object_size;
  std::array<Part, 2> parts;
};

constexpr std::array<Game, 1> GAMES{{
    // Mario Kart: Double Dash!! (USA), one player: Race2D::mThis.
    // Like in Mario Kart DS: the standings at the left and the map next to them.
    {"GM4E01",
     0x803cb740,
     0x4ec4,
     {{{{10, 104, 132, 376}, 24, 4, 1.70f, 1.735f}, {{430, 35, 620, 338}, 285, 2, 1.54f, 1.57f}}}},
}};

// The second screen gets every third picture, 20 per second in a 60 fps game.
constexpr u32 FRAME_INTERVAL = 3;
constexpr u32 FRAMES_UNTIL_BLANK = 20;
constexpr u32 MAX_VERTICES = 512;
constexpr u32 BACKGROUND = 0xff180e0c;  // ABGR

std::atomic<bool> s_enabled{false};

// Video thread
std::unique_ptr<AbstractTexture> s_color;
std::unique_ptr<AbstractTexture> s_depth;
std::unique_ptr<AbstractFramebuffer> s_framebuffer;
std::array<std::unique_ptr<AbstractStagingTexture>, 2> s_readback;
std::array<bool, 2> s_pending{};
u32 s_readback_index = 0;
const Game* s_game = nullptr;
bool s_in_race = false;
bool s_drawn = false;
bool s_capture = false;
bool s_failed = false;
bool s_blank = false;
u32 s_frame = 0;
u32 s_frames_without = 0;
bool s_log = false;

// Shared with the user interface
std::mutex s_picture_lock;
std::vector<u32> s_picture;
bool s_picture_new = false;

bool FindRace()
{
  const std::string& id = SConfig::GetInstance().GetGameID();
  const auto it = std::ranges::find_if(GAMES, [&](const Game& game) { return id == game.id; });
  s_game = it == GAMES.end() ? nullptr : &*it;
  if (!s_game)
    return false;

  auto& memory = Core::System::GetInstance().GetMemory();
  const u8* const ram = memory.GetRAM();
  const u32 size = memory.GetRamSizeReal();
  if (!ram)
    return false;
  const u32 object = Common::swap32(ram + (s_game->object_pointer & 0x01ffffff));
  if (object < 0x80000010 || object - 0x80000000 >= size - s_game->object_size)
    return false;
  const u8* const header = ram + (object - 0x80000000) - 16;
  return header[0] == 'H' && header[1] == 'M' &&
         Common::swap32(header + 4) == s_game->object_size;
}

bool CreateTargets()
{
  if (s_framebuffer)
    return true;
  if (s_failed)
    return false;

  const TextureConfig color = FramebufferManager::GetEFBColorTextureConfig(WIDTH, HEIGHT);
  const TextureConfig depth = FramebufferManager::GetEFBDepthTextureConfig(WIDTH, HEIGHT);
  if (color.samples == 1 && color.layers == 1 && color.format == AbstractTextureFormat::RGBA8)
  {
    s_color = g_gfx->CreateTexture(color, "Second screen color texture");
    s_depth = g_gfx->CreateTexture(depth, "Second screen depth texture");
    if (s_color && s_depth)
      s_framebuffer = g_gfx->CreateFramebuffer(s_color.get(), s_depth.get());
    const TextureConfig readback(WIDTH, HEIGHT, 1, 1, 1, AbstractTextureFormat::RGBA8, 0,
                                 AbstractTextureType::Texture_2DArray);
    for (auto& texture : s_readback)
      texture = g_gfx->CreateStagingTexture(StagingTextureType::Readback, readback);
  }
  s_failed = !s_framebuffer || !s_readback[0] || !s_readback[1];
  if (s_failed)
    s_framebuffer.reset();
  return !s_failed;
}

// Position of the vertices in the game picture.
bool GetBox(const PortableVertexDeclaration& declaration, const u8* vertices, u32 count, Box* box)
{
  *box = {std::numeric_limits<float>::max(), std::numeric_limits<float>::max(),
          std::numeric_limits<float>::lowest(), std::numeric_limits<float>::lowest()};
  const auto& projection = xfmem.projection.rawProjection;
  const auto& viewport = xfmem.viewport;
  const float center_x = viewport.xOrig - bpmem.scissorOffset.x * 2;
  const float center_y = viewport.yOrig - bpmem.scissorOffset.y * 2;
  for (u32 i = 0; i < count; i++)
  {
    const u8* const vertex = vertices + i * declaration.stride;
    std::array<float, 3> p{};
    std::memcpy(p.data(), vertex + declaration.position.offset,
                sizeof(float) * std::min(declaration.position.components, 3));
    u32 index = g_main_cp_state.matrix_index_a.PosNormalMtxIdx;
    if (declaration.posmtx.enable)
      index = vertex[declaration.posmtx.offset] & 0x3f;
    if (index > 61)
      return false;
    const float* const m = &xfmem.posMatrices[index * 4];
    const float view_x = m[0] * p[0] + m[1] * p[1] + m[2] * p[2] + m[3];
    const float view_y = m[4] * p[0] + m[5] * p[1] + m[6] * p[2] + m[7];
    const float x = center_x + viewport.wd * (projection[0] * view_x + projection[1]);
    const float y = center_y + viewport.ht * (projection[2] * view_y + projection[3]);
    // Also refuses NaN.
    if (!(x > -4096 && x < 4096 && y > -4096 && y < 4096))
      return false;
    box->left = std::min(box->left, x);
    box->right = std::max(box->right, x);
    box->top = std::min(box->top, y);
    box->bottom = std::max(box->bottom, y);
  }
  return count != 0;
}

void Publish(const AbstractStagingTexture* texture)
{
  std::lock_guard lock(s_picture_lock);
  s_picture.resize(WIDTH * HEIGHT);
  if (!texture)
  {
    std::ranges::fill(s_picture, BACKGROUND);
  }
  else
  {
    for (u32 y = 0; y < HEIGHT; y++)
    {
      std::memcpy(&s_picture[y * WIDTH], texture->GetMappedPointer() + y * texture->GetMappedStride(),
                  WIDTH * sizeof(u32));
    }
  }
  s_picture_new = true;
}

void UpdateLogging()
{
#ifdef ANDROID
  // "log" in debug.duo.hud writes the position of all 2D draws of one frame, every two seconds.
  s_log = false;
  if (s_frame % 120 == 0)
  {
    char value[PROP_VALUE_MAX] = {};
    __system_property_get("debug.duo.hud", value);
    s_log = std::strcmp(value, "log") == 0;
    if (s_log)
      __android_log_print(ANDROID_LOG_INFO, "DuoHud", "frame %u race %d", s_frame, s_in_race);
  }
#endif
}
}  // namespace

Result BeginDraw(const PortableVertexDeclaration& declaration, const u8* vertices, u32 count)
{
  if (!s_in_race || xfmem.projection.type != ProjectionType::Orthographic ||
      count > MAX_VERTICES || !declaration.position.enable)
  {
    return Result::Keep;
  }

  Box box;
  if (!GetBox(declaration, vertices, count, &box))
    return Result::Keep;

  const Part* part = nullptr;
  for (const Part& candidate : s_game->parts)
  {
    if (box.left >= candidate.from.left && box.right <= candidate.from.right &&
        box.top >= candidate.from.top && box.bottom <= candidate.from.bottom)
    {
      part = &candidate;
    }
  }
#ifdef ANDROID
  if (s_log)
  {
    __android_log_print(ANDROID_LOG_INFO, "DuoHud", "%s %.0f %.0f %.0f %.0f vertices %u tex %06x",
                        part ? "move" : "keep", box.left, box.top, box.right, box.bottom, count,
                        bpmem.tex.GetUnit(0).texImage3.image_base << 5);
  }
#endif
  if (!part)
    return Result::Keep;

  s_frames_without = 0;
  if (!s_capture)
    return Result::Skip;
  if (!CreateTargets())
    return Result::Keep;

  if (!s_drawn)
  {
    g_gfx->SetAndClearFramebuffer(s_framebuffer.get(), {{0x0c / 255.f, 0x0e / 255.f, 0x18 / 255.f, 1}},
                                  g_backend_info.bSupportsReversedDepthRange ? 1.0f : 0.0f);
    s_drawn = true;
  }
  else
  {
    g_gfx->SetFramebuffer(s_framebuffer.get());
  }

  // Move and enlarge the area by changing the viewport.
  const auto& viewport = xfmem.viewport;
  const float x = viewport.xOrig - bpmem.scissorOffset.x * 2 - std::abs(viewport.wd);
  const float y = viewport.yOrig - bpmem.scissorOffset.y * 2 - std::abs(viewport.ht);
  const bool reversed = g_backend_info.bSupportsReversedDepthRange;
  g_gfx->SetViewport(part->x + (x - part->from.left) * part->scale_x,
                     part->y + (y - part->from.top) * part->scale_y,
                     2 * std::abs(viewport.wd) * part->scale_x,
                     2 * std::abs(viewport.ht) * part->scale_y, reversed ? 1.0f : 0.0f,
                     reversed ? 0.0f : 1.0f);
  g_gfx->SetScissorRect(MathUtil::Rectangle<int>(0, 0, WIDTH, HEIGHT));
  return Result::Move;
}

void BindGamePicture()
{
  if (!s_framebuffer || g_gfx->GetCurrentFramebuffer() != s_framebuffer.get())
    return;
  g_framebuffer_manager->BindEFBFramebuffer();
  BPFunctions::SetScissorAndViewport(g_framebuffer_manager.get(), bpmem.scissorTL, bpmem.scissorBR,
                                     bpmem.scissorOffset, xfmem.viewport);
}

void EndFrame()
{
  BindGamePicture();

  if (s_drawn)
  {
    // Read the picture before this one, which the GPU has most likely finished.
    auto& current = s_readback[s_readback_index];
    current->CopyFromTexture(s_color.get(), s_color->GetRect(), 0, 0, current->GetRect());
    s_pending[s_readback_index] = true;
    s_readback_index ^= 1;
    if (s_pending[s_readback_index])
    {
      auto& previous = s_readback[s_readback_index];
      previous->Flush();
      if (previous->Map())
        Publish(previous.get());
      s_pending[s_readback_index] = false;
    }
    s_drawn = false;
    s_blank = false;
  }

  s_frame++;
  s_in_race = s_enabled.load(std::memory_order_relaxed) && FindRace();
  s_capture = s_frame % FRAME_INTERVAL == 0;
  if (++s_frames_without > FRAMES_UNTIL_BLANK && !s_blank)
  {
    s_pending = {};
    Publish(nullptr);
    s_blank = true;
  }
  UpdateLogging();
}

void Shutdown()
{
  s_framebuffer.reset();
  s_color.reset();
  s_depth.reset();
  for (auto& texture : s_readback)
    texture.reset();
  s_pending = {};
  s_failed = false;
  s_in_race = false;
  s_drawn = false;
  s_blank = false;
}

void SetEnabled(bool enabled)
{
  s_enabled.store(enabled, std::memory_order_relaxed);
}

bool FetchPicture(void* out, u32 out_stride_bytes)
{
  std::lock_guard lock(s_picture_lock);
  if (!s_picture_new)
    return false;
  for (u32 y = 0; y < HEIGHT; y++)
  {
    std::memcpy(static_cast<u8*>(out) + y * out_stride_bytes, &s_picture[y * WIDTH],
                WIDTH * sizeof(u32));
  }
  s_picture_new = false;
  return true;
}
}  // namespace HudSplit
