// Copyright 2026 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <memory>
#include <thread>

#include "Common/CommonTypes.h"
#include "Common/Event.h"

#include "VideoBackends/Vulkan/VulkanLoader.h"

namespace Vulkan
{
// Records command buffers on a separate thread.
//
// While it is running, the vkCmd* function pointers point to functions which copy their arguments
// into a queue. The recording thread takes them out in the same order and calls the driver.
// Commands may only be issued by one thread at a time.
class CommandRecorder
{
public:
  CommandRecorder();
  ~CommandRecorder();

  // Resets the pool, and begins the command buffers.
  void BeginCommandBuffers(VkCommandPool pool, const std::array<VkCommandBuffer, 2>& buffers);
  void EndCommandBuffers(const std::array<VkCommandBuffer, 2>& buffers);

  // Position in the queue after the last command. Makes sure the thread is working towards it.
  u64 Flush();

  // Blocks until everything up to the position has been recorded. Can be called from any thread.
  void WaitForPosition(u64 position) const;

  void WaitForIdle() { WaitForPosition(Flush()); }

  // For the functions which replace the vkCmd* functions.
  std::byte* Reserve(size_t size);
  void Commit();

private:
  static constexpr size_t QUEUE_SIZE = 1024 * 1024;
  // Waking up the thread is expensive, so let some commands accumulate first.
  static constexpr u64 WAKE_UP_SIZE = 16384;

  void ThreadLoop();
  void WakeUp();

  std::unique_ptr<std::byte[]> m_queue;
  std::thread m_thread;
  Common::Event m_wake_up_event;

  // Only used by the thread which issues the commands.
  u64 m_reserved_position = 0;
  u64 m_last_wake_up_position = 0;

  alignas(64) std::atomic<u64> m_write_position{0};
  alignas(64) std::atomic<u64> m_read_position{0};
  alignas(64) std::atomic<bool> m_sleeping{false};
  std::atomic<bool> m_exit{false};
};

extern std::unique_ptr<CommandRecorder> g_command_recorder;
}  // namespace Vulkan
