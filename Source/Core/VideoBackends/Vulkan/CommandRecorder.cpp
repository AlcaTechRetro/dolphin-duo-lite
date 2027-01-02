// Copyright 2026 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "VideoBackends/Vulkan/CommandRecorder.h"

#include <chrono>
#include <cstring>
#include <span>
#include <tuple>
#include <type_traits>
#include <utility>

#include "Common/Assert.h"
#include "Common/MsgHandler.h"
#include "Common/Thread.h"

#include "VideoBackends/Vulkan/VulkanContext.h"

namespace Vulkan
{
std::unique_ptr<CommandRecorder> g_command_recorder;

namespace
{
using ExecuteFunction = void (*)(const std::byte* data);

struct Header
{
  // Null if the rest of the queue is skipped, because the next command did not fit.
  ExecuteFunction execute;
  u64 size;
};

constexpr size_t ALIGNMENT = 8;
constexpr size_t Align(size_t size)
{
  return (size + ALIGNMENT - 1) & ~(ALIGNMENT - 1);
}

// The arrays follow the arguments in the queue.
template <typename T>
std::byte* WriteArray(std::byte* dst, const T* src, size_t count)
{
  static_assert(std::is_trivially_copyable_v<T> && alignof(T) <= ALIGNMENT);
  if (count != 0)
    std::memcpy(dst, src, count * sizeof(T));
  return dst + Align(count * sizeof(T));
}

template <typename T>
const T* ReadArray(const std::byte*& src, size_t count)
{
  const T* result = count != 0 ? reinterpret_cast<const T*>(src) : nullptr;
  src += Align(count * sizeof(T));
  return result;
}

template <typename Args, typename... Arrays>
void Record(ExecuteFunction execute, const Args& args, std::span<const Arrays>... arrays)
{
  static_assert(std::is_trivially_copyable_v<Args> && alignof(Args) <= ALIGNMENT);
  const size_t size =
      sizeof(Header) + Align(sizeof(Args)) + (size_t{0} + ... + Align(arrays.size_bytes()));
  std::byte* dst = g_command_recorder->Reserve(size);
  const Header header{execute, size};
  std::memcpy(dst, &header, sizeof(header));
  dst = WriteArray(dst + sizeof(header), &args, 1);
  ((dst = WriteArray(dst, arrays.data(), arrays.size())), ...);
  g_command_recorder->Commit();
}

// The driver's functions.
#define FOR_EACH_SIMPLE_COMMAND(X)                                                                 \
  X(vkCmdBindPipeline)                                                                             \
  X(vkCmdBindIndexBuffer)                                                                          \
  X(vkCmdDraw)                                                                                     \
  X(vkCmdDrawIndexed)                                                                              \
  X(vkCmdDispatch)                                                                                 \
  X(vkCmdEndRenderPass)                                                                            \
  X(vkCmdBeginQuery)                                                                               \
  X(vkCmdEndQuery)                                                                                 \
  X(vkCmdResetQueryPool)

#define FOR_EACH_ARRAY_COMMAND(X)                                                                  \
  X(vkCmdBindDescriptorSets)                                                                       \
  X(vkCmdBeginRenderPass)                                                                          \
  X(vkCmdBindVertexBuffers)                                                                        \
  X(vkCmdSetViewport)                                                                              \
  X(vkCmdSetScissor)                                                                               \
  X(vkCmdClearAttachments)                                                                         \
  X(vkCmdCopyBuffer)                                                                               \
  X(vkCmdUpdateBuffer)                                                                             \
  X(vkCmdPipelineBarrier)                                                                          \
  X(vkCmdCopyBufferToImage)                                                                        \
  X(vkCmdCopyImageToBuffer)                                                                        \
  X(vkCmdCopyImage)                                                                                \
  X(vkCmdBlitImage)                                                                                \
  X(vkCmdResolveImage)                                                                             \
  X(vkUpdateDescriptorSets)

// These must not run while commands which use the objects are still in the queue.
#define FOR_EACH_WAITING_FUNCTION(X)                                                               \
  X(vkDeviceWaitIdle)                                                                              \
  X(vkQueueWaitIdle)                                                                               \
  X(vkDestroyPipeline)                                                                             \
  X(vkDestroyPipelineLayout)                                                                       \
  X(vkDestroyRenderPass)                                                                           \
  X(vkDestroyQueryPool)                                                                            \
  X(vkDestroySampler)

struct DriverFunctions
{
#define X(name) PFN_##name name;
  FOR_EACH_SIMPLE_COMMAND(X)
  FOR_EACH_ARRAY_COMMAND(X)
  FOR_EACH_WAITING_FUNCTION(X)
#undef X
} s_driver;

// Commands where all arguments are plain values.
template <auto Function, typename T>
struct SimpleCommand;

template <auto Function, typename... Args>
struct SimpleCommand<Function, void(VKAPI_PTR*)(Args...)>
{
  struct Arguments
  {
    alignas(ALIGNMENT) std::byte storage[(size_t{0} + ... + Align(sizeof(Args)))];
  };

  static void Execute(const std::byte* data)
  {
    // Braces guarantee the order of evaluation.
    std::tuple<Args...> args{*ReadArray<Args>(data, 1)...};
    std::apply(s_driver.*Function, args);
  }

  static VKAPI_ATTR void VKAPI_CALL Call(Args... args)
  {
    Arguments arguments;
    std::byte* dst = arguments.storage;
    ((dst = WriteArray(dst, &args, 1)), ...);
    Record(Execute, arguments);
  }
};

template <auto Function, typename T>
struct WaitingFunction;

template <auto Function, typename Result, typename... Args>
struct WaitingFunction<Function, Result(VKAPI_PTR*)(Args...)>
{
  static VKAPI_ATTR Result VKAPI_CALL Call(Args... args)
  {
    g_command_recorder->WaitForIdle();
    return (s_driver.*Function)(args...);
  }
};

VKAPI_ATTR void VKAPI_CALL BindDescriptorSets(VkCommandBuffer cb, VkPipelineBindPoint bind_point,
                                              VkPipelineLayout layout, u32 first_set, u32 num_sets,
                                              const VkDescriptorSet* sets, u32 num_offsets,
                                              const u32* offsets)
{
  struct Args
  {
    VkCommandBuffer cb;
    VkPipelineLayout layout;
    VkPipelineBindPoint bind_point;
    u32 first_set, num_sets, num_offsets;
  };
  Record(
      [](const std::byte* data) {
        const Args& a = *ReadArray<Args>(data, 1);
        const auto* const sets_ = ReadArray<VkDescriptorSet>(data, a.num_sets);
        const auto* const offsets_ = ReadArray<u32>(data, a.num_offsets);
        s_driver.vkCmdBindDescriptorSets(a.cb, a.bind_point, a.layout, a.first_set, a.num_sets,
                                         sets_, a.num_offsets, offsets_);
      },
      Args{cb, layout, bind_point, first_set, num_sets, num_offsets}, std::span(sets, num_sets),
      std::span(offsets, num_offsets));
}

VKAPI_ATTR void VKAPI_CALL BeginRenderPass(VkCommandBuffer cb, const VkRenderPassBeginInfo* info,
                                           VkSubpassContents contents)
{
  struct Args
  {
    VkCommandBuffer cb;
    VkRenderPassBeginInfo info;
    VkSubpassContents contents;
  };
  ASSERT(info->pNext == nullptr);
  Record(
      [](const std::byte* data) {
        Args a = *ReadArray<Args>(data, 1);
        a.info.pClearValues = ReadArray<VkClearValue>(data, a.info.clearValueCount);
        s_driver.vkCmdBeginRenderPass(a.cb, &a.info, a.contents);
      },
      Args{cb, *info, contents}, std::span(info->pClearValues, info->clearValueCount));
}

VKAPI_ATTR void VKAPI_CALL BindVertexBuffers(VkCommandBuffer cb, u32 first, u32 count,
                                             const VkBuffer* buffers, const VkDeviceSize* offsets)
{
  struct Args
  {
    VkCommandBuffer cb;
    u32 first, count;
  };
  Record(
      [](const std::byte* data) {
        const Args& a = *ReadArray<Args>(data, 1);
        const auto* const buffers_ = ReadArray<VkBuffer>(data, a.count);
        const auto* const offsets_ = ReadArray<VkDeviceSize>(data, a.count);
        s_driver.vkCmdBindVertexBuffers(a.cb, a.first, a.count, buffers_, offsets_);
      },
      Args{cb, first, count}, std::span(buffers, count), std::span(offsets, count));
}

VKAPI_ATTR void VKAPI_CALL SetViewport(VkCommandBuffer cb, u32 first, u32 count,
                                       const VkViewport* viewports)
{
  struct Args
  {
    VkCommandBuffer cb;
    u32 first, count;
  };
  Record(
      [](const std::byte* data) {
        const Args& a = *ReadArray<Args>(data, 1);
        s_driver.vkCmdSetViewport(a.cb, a.first, a.count, ReadArray<VkViewport>(data, a.count));
      },
      Args{cb, first, count}, std::span(viewports, count));
}

VKAPI_ATTR void VKAPI_CALL SetScissor(VkCommandBuffer cb, u32 first, u32 count,
                                      const VkRect2D* scissors)
{
  struct Args
  {
    VkCommandBuffer cb;
    u32 first, count;
  };
  Record(
      [](const std::byte* data) {
        const Args& a = *ReadArray<Args>(data, 1);
        s_driver.vkCmdSetScissor(a.cb, a.first, a.count, ReadArray<VkRect2D>(data, a.count));
      },
      Args{cb, first, count}, std::span(scissors, count));
}

VKAPI_ATTR void VKAPI_CALL ClearAttachments(VkCommandBuffer cb, u32 num_attachments,
                                            const VkClearAttachment* attachments, u32 num_rects,
                                            const VkClearRect* rects)
{
  struct Args
  {
    VkCommandBuffer cb;
    u32 num_attachments, num_rects;
  };
  Record(
      [](const std::byte* data) {
        const Args& a = *ReadArray<Args>(data, 1);
        const auto* const attachments_ = ReadArray<VkClearAttachment>(data, a.num_attachments);
        const auto* const rects_ = ReadArray<VkClearRect>(data, a.num_rects);
        s_driver.vkCmdClearAttachments(a.cb, a.num_attachments, attachments_, a.num_rects, rects_);
      },
      Args{cb, num_attachments, num_rects}, std::span(attachments, num_attachments),
      std::span(rects, num_rects));
}

VKAPI_ATTR void VKAPI_CALL CopyBuffer(VkCommandBuffer cb, VkBuffer src, VkBuffer dst, u32 count,
                                      const VkBufferCopy* regions)
{
  struct Args
  {
    VkCommandBuffer cb;
    VkBuffer src, dst;
    u32 count;
  };
  Record(
      [](const std::byte* data) {
        const Args& a = *ReadArray<Args>(data, 1);
        s_driver.vkCmdCopyBuffer(a.cb, a.src, a.dst, a.count,
                                 ReadArray<VkBufferCopy>(data, a.count));
      },
      Args{cb, src, dst, count}, std::span(regions, count));
}

VKAPI_ATTR void VKAPI_CALL UpdateBuffer(VkCommandBuffer cb, VkBuffer dst, VkDeviceSize offset,
                                        VkDeviceSize size, const void* contents)
{
  struct Args
  {
    VkCommandBuffer cb;
    VkBuffer dst;
    VkDeviceSize offset, size;
  };
  Record(
      [](const std::byte* data) {
        const Args& a = *ReadArray<Args>(data, 1);
        s_driver.vkCmdUpdateBuffer(a.cb, a.dst, a.offset, a.size, ReadArray<u8>(data, a.size));
      },
      Args{cb, dst, offset, size}, std::span(static_cast<const u8*>(contents), size));
}

VKAPI_ATTR void VKAPI_CALL
PipelineBarrier(VkCommandBuffer cb, VkPipelineStageFlags src_stage, VkPipelineStageFlags dst_stage,
                VkDependencyFlags flags, u32 num_memory, const VkMemoryBarrier* memory,
                u32 num_buffers, const VkBufferMemoryBarrier* buffers, u32 num_images,
                const VkImageMemoryBarrier* images)
{
  struct Args
  {
    VkCommandBuffer cb;
    VkPipelineStageFlags src_stage, dst_stage;
    VkDependencyFlags flags;
    u32 num_memory, num_buffers, num_images;
  };
  Record(
      [](const std::byte* data) {
        const Args& a = *ReadArray<Args>(data, 1);
        const auto* const memory_ = ReadArray<VkMemoryBarrier>(data, a.num_memory);
        const auto* const buffers_ = ReadArray<VkBufferMemoryBarrier>(data, a.num_buffers);
        const auto* const images_ = ReadArray<VkImageMemoryBarrier>(data, a.num_images);
        s_driver.vkCmdPipelineBarrier(a.cb, a.src_stage, a.dst_stage, a.flags, a.num_memory,
                                      memory_, a.num_buffers, buffers_, a.num_images, images_);
      },
      Args{cb, src_stage, dst_stage, flags, num_memory, num_buffers, num_images},
      std::span(memory, num_memory), std::span(buffers, num_buffers),
      std::span(images, num_images));
}

VKAPI_ATTR void VKAPI_CALL CopyBufferToImage(VkCommandBuffer cb, VkBuffer src, VkImage dst,
                                             VkImageLayout layout, u32 count,
                                             const VkBufferImageCopy* regions)
{
  struct Args
  {
    VkCommandBuffer cb;
    VkBuffer src;
    VkImage dst;
    VkImageLayout layout;
    u32 count;
  };
  Record(
      [](const std::byte* data) {
        const Args& a = *ReadArray<Args>(data, 1);
        s_driver.vkCmdCopyBufferToImage(a.cb, a.src, a.dst, a.layout, a.count,
                                        ReadArray<VkBufferImageCopy>(data, a.count));
      },
      Args{cb, src, dst, layout, count}, std::span(regions, count));
}

VKAPI_ATTR void VKAPI_CALL CopyImageToBuffer(VkCommandBuffer cb, VkImage src, VkImageLayout layout,
                                             VkBuffer dst, u32 count,
                                             const VkBufferImageCopy* regions)
{
  struct Args
  {
    VkCommandBuffer cb;
    VkImage src;
    VkBuffer dst;
    VkImageLayout layout;
    u32 count;
  };
  Record(
      [](const std::byte* data) {
        const Args& a = *ReadArray<Args>(data, 1);
        s_driver.vkCmdCopyImageToBuffer(a.cb, a.src, a.layout, a.dst, a.count,
                                        ReadArray<VkBufferImageCopy>(data, a.count));
      },
      Args{cb, src, dst, layout, count}, std::span(regions, count));
}

struct ImageToImageArgs
{
  VkCommandBuffer cb;
  VkImage src, dst;
  VkImageLayout src_layout, dst_layout;
  u32 count;
  VkFilter filter;
};

VKAPI_ATTR void VKAPI_CALL CopyImage(VkCommandBuffer cb, VkImage src, VkImageLayout src_layout,
                                     VkImage dst, VkImageLayout dst_layout, u32 count,
                                     const VkImageCopy* regions)
{
  Record(
      [](const std::byte* data) {
        const auto& a = *ReadArray<ImageToImageArgs>(data, 1);
        s_driver.vkCmdCopyImage(a.cb, a.src, a.src_layout, a.dst, a.dst_layout, a.count,
                                ReadArray<VkImageCopy>(data, a.count));
      },
      ImageToImageArgs{cb, src, dst, src_layout, dst_layout, count, {}}, std::span(regions, count));
}

VKAPI_ATTR void VKAPI_CALL BlitImage(VkCommandBuffer cb, VkImage src, VkImageLayout src_layout,
                                     VkImage dst, VkImageLayout dst_layout, u32 count,
                                     const VkImageBlit* regions, VkFilter filter)
{
  Record(
      [](const std::byte* data) {
        const auto& a = *ReadArray<ImageToImageArgs>(data, 1);
        s_driver.vkCmdBlitImage(a.cb, a.src, a.src_layout, a.dst, a.dst_layout, a.count,
                                ReadArray<VkImageBlit>(data, a.count), a.filter);
      },
      ImageToImageArgs{cb, src, dst, src_layout, dst_layout, count, filter},
      std::span(regions, count));
}

VKAPI_ATTR void VKAPI_CALL ResolveImage(VkCommandBuffer cb, VkImage src, VkImageLayout src_layout,
                                        VkImage dst, VkImageLayout dst_layout, u32 count,
                                        const VkImageResolve* regions)
{
  Record(
      [](const std::byte* data) {
        const auto& a = *ReadArray<ImageToImageArgs>(data, 1);
        s_driver.vkCmdResolveImage(a.cb, a.src, a.src_layout, a.dst, a.dst_layout, a.count,
                                   ReadArray<VkImageResolve>(data, a.count));
      },
      ImageToImageArgs{cb, src, dst, src_layout, dst_layout, count, {}}, std::span(regions, count));
}

size_t GetDescriptorInfoSize(const VkWriteDescriptorSet& write)
{
  if (write.pImageInfo)
    return Align(write.descriptorCount * sizeof(VkDescriptorImageInfo));
  if (write.pBufferInfo)
    return Align(write.descriptorCount * sizeof(VkDescriptorBufferInfo));
  return Align(write.descriptorCount * sizeof(VkBufferView));
}

// Not a command, but the sets are only used by commands which are recorded afterwards.
VKAPI_ATTR void VKAPI_CALL UpdateDescriptorSets(VkDevice device, u32 num_writes,
                                                const VkWriteDescriptorSet* writes, u32 num_copies,
                                                const VkCopyDescriptorSet* copies)
{
  if (num_copies != 0)
  {
    g_command_recorder->WaitForIdle();
    s_driver.vkUpdateDescriptorSets(device, num_writes, writes, num_copies, copies);
    return;
  }

  struct Args
  {
    VkDevice device;
    u32 num_writes;
  };
  size_t size =
      sizeof(Header) + Align(sizeof(Args)) + Align(num_writes * sizeof(VkWriteDescriptorSet));
  for (u32 i = 0; i < num_writes; i++)
    size += GetDescriptorInfoSize(writes[i]);

  const auto execute = [](const std::byte* data) {
    const Args& a = *ReadArray<Args>(data, 1);
    // The queue belongs to this thread until the command is done, so set the pointers in place.
    auto* const writes_ =
        const_cast<VkWriteDescriptorSet*>(ReadArray<VkWriteDescriptorSet>(data, a.num_writes));
    for (u32 i = 0; i < a.num_writes; i++)
    {
      VkWriteDescriptorSet& write = writes_[i];
      if (write.pImageInfo)
        write.pImageInfo = ReadArray<VkDescriptorImageInfo>(data, write.descriptorCount);
      else if (write.pBufferInfo)
        write.pBufferInfo = ReadArray<VkDescriptorBufferInfo>(data, write.descriptorCount);
      else
        write.pTexelBufferView = ReadArray<VkBufferView>(data, write.descriptorCount);
    }
    s_driver.vkUpdateDescriptorSets(a.device, a.num_writes, writes_, 0, nullptr);
  };

  std::byte* dst = g_command_recorder->Reserve(size);
  const Header header{execute, size};
  std::memcpy(dst, &header, sizeof(header));
  const Args args{device, num_writes};
  dst = WriteArray(dst + sizeof(header), &args, 1);
  dst = WriteArray(dst, writes, num_writes);
  for (u32 i = 0; i < num_writes; i++)
  {
    ASSERT(writes[i].pNext == nullptr);
    if (writes[i].pImageInfo)
      dst = WriteArray(dst, writes[i].pImageInfo, writes[i].descriptorCount);
    else if (writes[i].pBufferInfo)
      dst = WriteArray(dst, writes[i].pBufferInfo, writes[i].descriptorCount);
    else
      dst = WriteArray(dst, writes[i].pTexelBufferView, writes[i].descriptorCount);
  }
  g_command_recorder->Commit();
}

void ReplaceFunctions()
{
#define X(name) s_driver.name = ::name;
  FOR_EACH_SIMPLE_COMMAND(X)
  FOR_EACH_ARRAY_COMMAND(X)
  FOR_EACH_WAITING_FUNCTION(X)
#undef X

#define X(name) ::name = SimpleCommand<&DriverFunctions::name, PFN_##name>::Call;
  FOR_EACH_SIMPLE_COMMAND(X)
#undef X
#define X(name) ::name = WaitingFunction<&DriverFunctions::name, PFN_##name>::Call;
  FOR_EACH_WAITING_FUNCTION(X)
#undef X
  ::vkCmdBindDescriptorSets = BindDescriptorSets;
  ::vkCmdBeginRenderPass = BeginRenderPass;
  ::vkCmdBindVertexBuffers = BindVertexBuffers;
  ::vkCmdSetViewport = SetViewport;
  ::vkCmdSetScissor = SetScissor;
  ::vkCmdClearAttachments = ClearAttachments;
  ::vkCmdCopyBuffer = CopyBuffer;
  ::vkCmdUpdateBuffer = UpdateBuffer;
  ::vkCmdPipelineBarrier = PipelineBarrier;
  ::vkCmdCopyBufferToImage = CopyBufferToImage;
  ::vkCmdCopyImageToBuffer = CopyImageToBuffer;
  ::vkCmdCopyImage = CopyImage;
  ::vkCmdBlitImage = BlitImage;
  ::vkCmdResolveImage = ResolveImage;
  ::vkUpdateDescriptorSets = UpdateDescriptorSets;
}

void RestoreFunctions()
{
#define X(name) ::name = s_driver.name;
  FOR_EACH_SIMPLE_COMMAND(X)
  FOR_EACH_ARRAY_COMMAND(X)
  FOR_EACH_WAITING_FUNCTION(X)
#undef X
}
}  // namespace

CommandRecorder::CommandRecorder() : m_queue(std::make_unique<std::byte[]>(QUEUE_SIZE))
{
  ReplaceFunctions();
  m_thread = std::thread(&CommandRecorder::ThreadLoop, this);
}

CommandRecorder::~CommandRecorder()
{
  WaitForIdle();
  m_exit.store(true);
  m_wake_up_event.Set();
  m_thread.join();
  RestoreFunctions();
}

void CommandRecorder::BeginCommandBuffers(VkCommandPool pool,
                                          const std::array<VkCommandBuffer, 2>& buffers)
{
  struct Args
  {
    VkCommandPool pool;
    std::array<VkCommandBuffer, 2> buffers;
  };
  Record(
      [](const std::byte* data) {
        const Args& a = *ReadArray<Args>(data, 1);
        VkResult res = vkResetCommandPool(g_vulkan_context->GetDevice(), a.pool, 0);
        if (res != VK_SUCCESS)
          LOG_VULKAN_ERROR(res, "vkResetCommandPool failed: ");

        const VkCommandBufferBeginInfo begin_info = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
                                                     nullptr,
                                                     VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
                                                     nullptr};
        for (VkCommandBuffer buffer : a.buffers)
        {
          res = vkBeginCommandBuffer(buffer, &begin_info);
          if (res != VK_SUCCESS)
            LOG_VULKAN_ERROR(res, "vkBeginCommandBuffer failed: ");
        }
      },
      Args{pool, buffers});
}

void CommandRecorder::EndCommandBuffers(const std::array<VkCommandBuffer, 2>& buffers)
{
  Record(
      [](const std::byte* data) {
        const auto& buffers_ = *ReadArray<std::array<VkCommandBuffer, 2>>(data, 1);
        for (VkCommandBuffer buffer : buffers_)
        {
          const VkResult res = vkEndCommandBuffer(buffer);
          if (res != VK_SUCCESS)
          {
            LOG_VULKAN_ERROR(res, "vkEndCommandBuffer failed: ");
            PanicAlertFmt("Failed to end command buffer: {} ({})", VkResultToString(res),
                          static_cast<int>(res));
          }
        }
      },
      buffers);
}

std::byte* CommandRecorder::Reserve(size_t size)
{
  ASSERT(size <= QUEUE_SIZE / 4);

  const u64 position = m_write_position.load(std::memory_order_relaxed);
  const size_t offset = position % QUEUE_SIZE;
  const size_t remaining = QUEUE_SIZE - offset;
  const bool wrap = size > remaining;
  m_reserved_position = position + (wrap ? remaining : 0) + size;

  if (m_reserved_position - m_read_position.load(std::memory_order_acquire) > QUEUE_SIZE)
  {
    WakeUp();
    WaitForPosition(m_reserved_position - QUEUE_SIZE);
  }

  if (!wrap)
    return &m_queue[offset];

  // The positions are multiples of 8, so there might only be space for the function.
  const ExecuteFunction skip = nullptr;
  std::memcpy(&m_queue[offset], &skip, sizeof(skip));
  return &m_queue[0];
}

void CommandRecorder::Commit()
{
  m_write_position.store(m_reserved_position, std::memory_order_release);
  if (m_reserved_position - m_last_wake_up_position >= WAKE_UP_SIZE)
    WakeUp();
}

void CommandRecorder::WakeUp()
{
  const u64 position = m_write_position.load(std::memory_order_relaxed);
  m_last_wake_up_position = position;
  // Pairs with the fence in ThreadLoop. Either this sees that the thread is going to sleep, or the
  // thread sees the new write position.
  std::atomic_thread_fence(std::memory_order_seq_cst);
  if (m_sleeping.load(std::memory_order_relaxed))
    m_wake_up_event.Set();
}

u64 CommandRecorder::Flush()
{
  WakeUp();
  return m_write_position.load(std::memory_order_relaxed);
}

void CommandRecorder::WaitForPosition(u64 position) const
{
  for (u32 i = 0; m_read_position.load(std::memory_order_acquire) < position; i++)
  {
    if (i < 100)
      std::this_thread::yield();
    else
      std::this_thread::sleep_for(std::chrono::microseconds(50));
  }
}

void CommandRecorder::ThreadLoop()
{
  Common::SetCurrentThreadName("VK recording");

  u64 position = 0;
  while (true)
  {
    u64 end = m_write_position.load(std::memory_order_acquire);
    if (position == end)
    {
      m_sleeping.store(true, std::memory_order_relaxed);
      std::atomic_thread_fence(std::memory_order_seq_cst);
      end = m_write_position.load(std::memory_order_acquire);
      if (position == end)
      {
        if (m_exit.load())
          return;
        m_wake_up_event.Wait();
      }
      m_sleeping.store(false, std::memory_order_relaxed);
      continue;
    }

    while (position != end)
    {
      const size_t offset = position % QUEUE_SIZE;
      const std::byte* const data = &m_queue[offset];
      ExecuteFunction execute;
      std::memcpy(&execute, data, sizeof(execute));
      if (!execute)
      {
        position += QUEUE_SIZE - offset;
      }
      else
      {
        const u64 size = reinterpret_cast<const Header*>(data)->size;
        execute(data + sizeof(Header));
        position += size;
      }
      m_read_position.store(position, std::memory_order_release);
    }
  }
}
}  // namespace Vulkan
