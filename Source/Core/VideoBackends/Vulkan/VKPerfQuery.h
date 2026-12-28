// Copyright 2016 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <array>
#include <atomic>
#include <deque>
#include <memory>

#include "Common/CommonTypes.h"
#include "VideoBackends/Vulkan/Constants.h"
#include "VideoCommon/PerfQueryBase.h"

namespace Vulkan
{
class PerfQuery : public PerfQueryBase
{
public:
  PerfQuery();
  ~PerfQuery() override;

  static PerfQuery* GetInstance() { return static_cast<PerfQuery*>(g_perf_query.get()); }

  bool Initialize() override;

  void EnableQuery(PerfQueryGroup group) override;
  void DisableQuery(PerfQueryGroup group) override;
  void ResetQuery() override;
  u32 GetQueryResult(PerfQueryType type) override;
  void FlushResults() override;
  bool IsFlushed() const override;
  bool IsDeferred() const override;
  void EndDeferredMeasurement() override;
  void OnXFBCopy() override { ++m_frame_serial; }

private:
  // u32 is used for the sample counts.
  using PerfQueryDataType = u32;

  // when testing in SMS: 64 was too small, 128 was ok
  // TODO: This should be size_t, but the base class uses u32s
  static const u32 PERF_QUERY_BUFFER_SIZE = 512;

  struct ActiveQuery
  {
    u64 fence_counter;
    PerfQueryGroup query_group;
    bool has_value;
    u64 measurement;
  };

  // Everything between a counter reset and the first read of the results. What is drawn between that
  // read and the next reset is not published. Only used for deferred queries.
  struct Measurement
  {
    u32 slot = 0;
    bool publish = true;
    u32 outstanding_queries = 0;
    std::array<u32, PQG_NUM_MEMBERS> values{};
  };

  // The results are matched by the order of the measurements within a frame.
  static constexpr u32 NUM_DEFERRED_SLOTS = 64;

  bool CreateQueryPool();
  void StartDeferredMeasurement();
  void PublishDeferredMeasurements();
  void PushMeasurement(u32 slot, bool publish);
  void ReadbackQueries();
  void ReadbackQueries(u32 query_count);
  void PartialFlush(bool blocking);

  VkQueryPool m_query_pool = VK_NULL_HANDLE;
  u32 m_query_readback_pos = 0;
  u32 m_query_next_pos = 0;
  std::array<ActiveQuery, PERF_QUERY_BUFFER_SIZE> m_query_buffer = {};
  std::array<PerfQueryDataType, PERF_QUERY_BUFFER_SIZE> m_query_result_buffer = {};

  std::atomic<bool> m_deferred = false;
  std::atomic<u32> m_current_slot = 0;
  std::array<std::array<std::atomic<u32>, PQG_NUM_MEMBERS>, NUM_DEFERRED_SLOTS>
      m_deferred_results{};
  std::deque<Measurement> m_measurements;  // The last one is still in progress.
  u64 m_first_measurement = 0;             // Serial number of m_measurements.front()
  std::atomic<u64> m_reset_serial = 0;  // Number of counter resets
  // Counts XFB copies. The presenter's frame counter can't be used to find the first measurement of a
  // frame, as it changes when the video interface shows a frame, which can be at any point of the
  // next frame's draws.
  u64 m_frame_serial = 0;
  u64 m_measurement_frame = ~u64(0);

  // Only used by the CPU thread. The game reads each counter in two halves, so all reads after a
  // reset are answered with the same values, even if newer ones are published in the meantime.
  u64 m_last_read_reset = ~u64(0);
  std::array<u32, PQG_NUM_MEMBERS> m_deferred_snapshot{};
};

}  // namespace Vulkan
