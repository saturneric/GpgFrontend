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

#pragma once

#include <algorithm>
#include <deque>
#include <functional>
#include <memory>

#include "GFShellExport.h"

namespace GpgFrontend::Shell {

/**
 * @brief Runs a batch of operations a few at a time, each on a GPG lane.
 *
 * Starts at most Options::lanes items at once, in order, each inside a
 * ScopedGpgOperaLane for the lane it got, so the RunGpgOperaAsync() call it
 * makes runs on that lane's thread. When an item reports, the next one is
 * started on the lane it freed. With one lane it is the plain one-at-a-time
 * batch on the GPG runner.
 *
 * Lives on one thread, the one that made it, and every call to it is made
 * there, the reports of the items included. Items are started from that
 * thread's event loop, never from inside another item's report, so a report
 * never runs nested in another.
 */
class GF_SHELL_EXPORT BatchScheduler : public QObject {
 public:
  /// Reports an item as done. Only its first call counts.
  using Done = std::function<void()>;
  /// Starts an item, which calls the Done it is given once it is over, now or
  /// later.
  using StartFn = std::function<void(const Done&)>;

  struct Item {
    StartFn start;
    /// Runs only on lane 0, one at a time with the other exclusive items: for
    /// work whose other half runs on a single thread of its own anyway.
    bool exclusive = false;
  };

  struct Options {
    /// How many items run at once, clamped to [1, the number of GPG lanes].
    int lanes = 1;
    /// Starts the first item alone and the others once it reported. For work
    /// that may ask for a passphrase: the first prompt is answered, and the
    /// answer cached, before several items ask at once.
    bool prime = false;
  };

  BatchScheduler(QList<Item> items, Options options, QObject* parent = nullptr);
  ~BatchScheduler() override;

  BatchScheduler(const BatchScheduler&) = delete;
  auto operator=(const BatchScheduler&) -> BatchScheduler& = delete;

  /// Called after each item reported, with how many have and the total.
  void OnProgress(std::function<void(qsizetype, qsizetype)> callback);

  /// Called once, after the last item reported. Right away for no items.
  void OnFinished(std::function<void()> callback);

  /// Starts the first items, from the event loop. Only the first call counts.
  void Start();

  /**
   * @brief Starts nothing more.
   *
   * Items already started still run and may report; nothing waits for them.
   * For a batch nobody waits on any longer.
   */
  void Stop();

  [[nodiscard]] auto Total() const -> qsizetype;
  [[nodiscard]] auto Finished() const -> qsizetype;
  [[nodiscard]] auto Running() const -> int;
  /// The most items that ever ran at once.
  [[nodiscard]] auto PeakRunning() const -> int;
  [[nodiscard]] auto Lanes() const -> int;

 private:
  QList<Item> items_;
  Options options_;
  std::deque<qsizetype> pending_;            ///< not exclusive, in order
  std::deque<qsizetype> pending_exclusive_;  ///< exclusive, in order
  QList<bool> lane_busy_;
  qsizetype finished_ = 0;
  int running_ = 0;
  int peak_running_ = 0;
  bool started_ = false;
  bool stopped_ = false;
  bool dispatch_queued_ = false;
  bool finished_called_ = false;
  std::function<void(qsizetype, qsizetype)> on_progress_;
  std::function<void()> on_finished_;
  /// Lets a late report see that this scheduler is gone.
  std::shared_ptr<BatchScheduler*> self_;

  void queue_dispatch();
  void dispatch();
  /// The next item for @p lane, taken off its queue; -1 for none.
  auto take_next_for(int lane) -> qsizetype;
  void start_item(qsizetype index, int lane);
  void item_done(int lane);
  void finish_if_done();
};

}  // namespace GpgFrontend::Shell
