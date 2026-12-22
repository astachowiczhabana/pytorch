/*
 * Copyright (c) Meta Platforms, Inc. and affiliates.
 * All rights reserved.
 *
 * This source code is licensed under the BSD-style license found in the
 * LICENSE file in the root directory of this source tree.
 */

#pragma once

#include "ActivityType.h"
#include "XpuptiActivityBuffer.h"
#include "XpuptiActivityTypeMask.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <set>
#include <utility>

#include <pti/pti_view.h>

namespace KINETO_NAMESPACE {

struct ActivitiesStats {
  std::size_t activitiesCount;
  std::size_t buffersSize; // Valid bytes
};

class XpuptiActivityApi {
 public:
  enum CorrelationFlowType { Default, User };

  XpuptiActivityApi() = default;
  XpuptiActivityApi(const XpuptiActivityApi&) = delete;
  XpuptiActivityApi& operator=(const XpuptiActivityApi&) = delete;

  virtual ~XpuptiActivityApi() {}

  static XpuptiActivityApi& singleton();

  static void pushCorrelationID(int id, CorrelationFlowType type);
  static void popCorrelationID(CorrelationFlowType type);

  void enableXpuptiActivities(const ActivityTypeMask& selected_activities);
  void disablePtiActivities(const ActivityTypeMask& selected_activities);
  void clearActivities();
  void flushActivities();

  // Call after disablePtiActivities(), while the session is stopping: polls
  // ptiFlushAllViews2 for the records of operations that were still running
  // at the disable and have completed since, up to a short time limit. A
  // plain flushActivities() (PTI older than PTI-647, or a library built
  // without the implementation) is not polled, since repeating it cannot
  // change the result.
  void drainActivitiesAfterStop();

  // Call from the session constructor, before enableXpuptiActivities():
  // flushes and discards whatever ptiFlushAllViews2 delivers while the
  // Views are still disabled. Those records belong to the session that just
  // stopped (XpuptiActivityProfilerSession::outOfRange() would drop them as
  // outside this session's capture window anyway); without this call PTI
  // would instead hand them to this session's own activityBuffers() call,
  // mixed in with its own records.
  void discardStaleActivities();

  virtual std::unique_ptr<XpuptiActivityBufferMap> activityBuffers();

  virtual ActivitiesStats processActivities(
      XpuptiActivityBufferMap&,
      const std::function<void(const pti_view_record_base*)>& handler);

 private:
  XpuptiActivityBufferMap allocatedGpuTraceBuffers_;
  std::unique_ptr<XpuptiActivityBufferMap> readyGpuTraceBuffers_;
  std::mutex mutex_;
  bool externalCorrelationEnabled_{false};
  // Set by flushActivities() from ptiFlushAllViews2's pending_operations
  // output; -1 when the last flush did not report one (PTI older than
  // PTI-647, or ptiFlushAllViews2 returned PTI_ERROR_NOT_IMPLEMENTED).
  int64_t pendingOperations_{-1};

  std::size_t processActivitiesForBuffer(
      std::uint8_t* buf,
      std::size_t validSize,
      const std::function<void(const pti_view_record_base*)>& handler);
  static void bufferRequestedTrampoline(
      std::uint8_t** buffer,
      std::size_t* size);
  static void bufferCompletedTrampoline(
      std::uint8_t* buffer,
      std::size_t size,
      std::size_t validSize);

 protected:
  void bufferRequested(std::uint8_t** buffer, std::size_t* size);
  void bufferCompleted(
      std::uint8_t* buffer,
      std::size_t size,
      std::size_t validSize);
};

} // namespace KINETO_NAMESPACE
