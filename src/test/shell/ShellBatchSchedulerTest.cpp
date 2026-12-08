/**
 * Copyright (C) 2021-2024 Saturneric <eric@bktus.com>
 *
 * This file is part of GpgFrontend.
 *
 * GpgFrontend is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * GpgFrontend is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with GpgFrontend. If not, see <https://www.gnu.org/licenses/>.
 *
 * The initial version of the source code is inherited from
 * the gpg4usb project, which is under GPL-3.0-or-later.
 *
 * All the source code of GpgFrontend was modified and released by
 * Saturneric <eric@bktus.com> starting on May 12, 2021.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 */

#include <gtest/gtest.h>

#include "core/thread/TaskRunnerGetter.h"
#include "core/utils/AsyncUtils.h"
#include "shell/BatchScheduler.h"

namespace GpgFrontend::Test {

using Shell::BatchScheduler;

namespace {

/// What the items of one batch saw, on the test's thread.
struct Trace {
  QList<qsizetype> started;  ///< item indices, in start order
  QList<int> lane_of;        ///< lane per item, -1 before it started
  QList<int> reports;        ///< how often each item's Done counted
  QList<BatchScheduler::Done> dones;
  QSet<int> busy_lanes;
  int lane_clashes = 0;
  int exclusive_running = 0;
  int exclusive_overlaps = 0;
  int finished_calls = 0;
  int nesting = 0;
  int nested_starts = 0;

  explicit Trace(qsizetype n)
      : lane_of(n, -1), reports(n, 0), dones(n, nullptr) {}
};

/// An item that records its start and reports after @p delay_ms, or inside
/// its start for a negative delay.
auto TracedItem(Trace& trace, qsizetype index, int delay_ms,
                bool exclusive = false) -> BatchScheduler::Item {
  return {
      .start =
          [&trace, index, delay_ms,
           exclusive](const BatchScheduler::Done& done) {
            if (trace.nesting > 0) trace.nested_starts++;
            const int lane = ScopedGpgOperaLane::Current();
            trace.started.append(index);
            trace.lane_of[index] = lane;
            trace.dones[index] = done;
            if (trace.busy_lanes.contains(lane)) trace.lane_clashes++;
            trace.busy_lanes.insert(lane);
            if (exclusive) {
              if (trace.exclusive_running > 0) trace.exclusive_overlaps++;
              trace.exclusive_running++;
            }

            auto report = [&trace, index, lane, exclusive, done]() {
              trace.busy_lanes.remove(lane);
              if (exclusive) trace.exclusive_running--;
              trace.reports[index]++;
              trace.nesting++;
              done();
              done();  // a second report must not count
              trace.nesting--;
            };
            if (delay_ms < 0) {
              report();
            } else {
              QTimer::singleShot(delay_ms, report);
            }
          },
      .exclusive = exclusive,
  };
}

/// Runs @p scheduler to its end, or for at most @p timeout_ms.
auto RunToEnd(BatchScheduler& scheduler, Trace& trace, int timeout_ms = 10000)
    -> bool {
  QEventLoop loop;
  bool finished = false;
  scheduler.OnFinished([&]() {
    trace.finished_calls++;
    finished = true;
    loop.quit();
  });
  QTimer::singleShot(timeout_ms, &loop, &QEventLoop::quit);
  scheduler.Start();
  if (!finished) loop.exec();
  return finished;
}

}  // namespace

TEST(ShellBatchSchedulerTest, NeverRunsMoreItemsAtOnceThanItHasLanes) {
  constexpr int kItems = 40;
  Trace trace(kItems);
  QList<BatchScheduler::Item> items;
  for (int i = 0; i < kItems; ++i)
    items.append(TracedItem(trace, i, 2 + (i % 3)));

  BatchScheduler scheduler(items, {.lanes = 4});
  ASSERT_TRUE(RunToEnd(scheduler, trace));

  EXPECT_EQ(scheduler.PeakRunning(), 4);
  EXPECT_EQ(scheduler.Finished(), kItems);
  EXPECT_EQ(trace.finished_calls, 1);
  EXPECT_EQ(trace.lane_clashes, 0);
  // Started in order, each once, each reported once.
  ASSERT_EQ(trace.started.size(), kItems);
  for (int i = 0; i < kItems; ++i) {
    EXPECT_EQ(trace.started[i], i);
    EXPECT_EQ(trace.reports[i], 1);
    EXPECT_GE(trace.lane_of[i], 0);
    EXPECT_LT(trace.lane_of[i], 4);
  }
}

TEST(ShellBatchSchedulerTest, OneLaneRunsEverythingOnLaneZeroInTurn) {
  constexpr int kItems = 12;
  Trace trace(kItems);
  QList<BatchScheduler::Item> items;
  for (int i = 0; i < kItems; ++i) items.append(TracedItem(trace, i, 1));

  BatchScheduler scheduler(items, {.lanes = 1});
  ASSERT_TRUE(RunToEnd(scheduler, trace));

  EXPECT_EQ(scheduler.PeakRunning(), 1);
  for (int i = 0; i < kItems; ++i) EXPECT_EQ(trace.lane_of[i], 0);
}

TEST(ShellBatchSchedulerTest, ExclusiveItemsRunOnLaneZeroOneAtATime) {
  constexpr int kItems = 30;
  Trace trace(kItems);
  QList<BatchScheduler::Item> items;
  for (int i = 0; i < kItems; ++i) {
    items.append(TracedItem(trace, i, 2, /*exclusive=*/i % 3 == 0));
  }

  BatchScheduler scheduler(items, {.lanes = 4});
  ASSERT_TRUE(RunToEnd(scheduler, trace));

  EXPECT_EQ(trace.exclusive_overlaps, 0);
  EXPECT_EQ(trace.lane_clashes, 0);
  for (int i = 0; i < kItems; i += 3) EXPECT_EQ(trace.lane_of[i], 0);
  // The other lanes still ran the rest beside them.
  EXPECT_GT(scheduler.PeakRunning(), 1);
  EXPECT_EQ(scheduler.Finished(), kItems);
}

TEST(ShellBatchSchedulerTest, PrimingRunsTheFirstItemAloneUntilItReported) {
  constexpr int kItems = 10;
  Trace trace(kItems);
  QList<BatchScheduler::Item> items;
  items.append(TracedItem(trace, 0, 50));
  for (int i = 1; i < kItems; ++i) items.append(TracedItem(trace, i, 5));

  BatchScheduler scheduler(items, {.lanes = 4, .prime = true});
  int started_while_first_ran = -1;
  // Looked at while the first item is still running.
  QTimer::singleShot(25, [&]() {
    started_while_first_ran = static_cast<int>(trace.started.size());
  });
  ASSERT_TRUE(RunToEnd(scheduler, trace));

  EXPECT_EQ(started_while_first_ran, 1);
  EXPECT_EQ(scheduler.PeakRunning(), 4);
  EXPECT_EQ(scheduler.Finished(), kItems);
}

TEST(ShellBatchSchedulerTest, ItemsReportingInsideTheirStartDoNotNest) {
  constexpr int kItems = 200;
  Trace trace(kItems);
  QList<BatchScheduler::Item> items;
  for (int i = 0; i < kItems; ++i) items.append(TracedItem(trace, i, -1));

  BatchScheduler scheduler(items, {.lanes = 3, .prime = true});
  ASSERT_TRUE(RunToEnd(scheduler, trace));

  EXPECT_EQ(trace.nested_starts, 0);
  EXPECT_EQ(trace.finished_calls, 1);
  EXPECT_EQ(scheduler.Finished(), kItems);
  for (int i = 0; i < kItems; ++i) EXPECT_EQ(trace.reports[i], 1);
}

TEST(ShellBatchSchedulerTest, StopStartsNothingMore) {
  constexpr int kItems = 20;
  Trace trace(kItems);
  QList<BatchScheduler::Item> items;
  for (int i = 0; i < kItems; ++i) items.append(TracedItem(trace, i, 3));

  BatchScheduler scheduler(items, {.lanes = 2});
  QEventLoop loop;
  scheduler.OnProgress([&](qsizetype finished, qsizetype) {
    if (finished == 3) {
      scheduler.Stop();
      // Let the running ones report.
      QTimer::singleShot(50, &loop, &QEventLoop::quit);
    }
  });
  QTimer::singleShot(10000, &loop, &QEventLoop::quit);
  scheduler.Start();
  loop.exec();

  EXPECT_LE(trace.started.size(), 4);
  EXPECT_EQ(scheduler.Running(), 0);
  EXPECT_LT(scheduler.Finished(), kItems);
}

TEST(ShellBatchSchedulerTest, AnEmptyBatchFinishesAtOnce) {
  Trace trace(0);
  BatchScheduler scheduler({}, {.lanes = 4});
  ASSERT_TRUE(RunToEnd(scheduler, trace, 100));
  EXPECT_EQ(trace.finished_calls, 1);
}

TEST(ShellBatchSchedulerTest, AReportAfterTheSchedulerIsGoneIsIgnored) {
  Trace trace(1);
  BatchScheduler::Done kept;
  {
    BatchScheduler scheduler(
        {{.start = [&kept](const BatchScheduler::Done& done) { kept = done; }}},
        {.lanes = 2});
    QEventLoop loop;
    QTimer::singleShot(20, &loop, &QEventLoop::quit);
    scheduler.Start();
    loop.exec();
    ASSERT_TRUE(kept != nullptr);
    EXPECT_EQ(scheduler.Running(), 1);
  }
  kept();  // must not touch the destroyed scheduler
  SUCCEED();
}

TEST(ShellBatchSchedulerTest, TheLaneCountIsClampedToTheLanesThereAre) {
  EXPECT_EQ(BatchScheduler({}, {.lanes = 0}).Lanes(), 1);
  EXPECT_EQ(BatchScheduler({}, {.lanes = -3}).Lanes(), 1);
  EXPECT_EQ(BatchScheduler({}, {.lanes = 1000}).Lanes(),
            int{Thread::TaskRunnerGetter::kMaxGpgLanes});
}

}  // namespace GpgFrontend::Test
