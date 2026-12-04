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

#include "BatchScheduler.h"

#include "core/thread/TaskRunnerGetter.h"
#include "core/utils/AsyncUtils.h"

namespace GpgFrontend::Shell {

BatchScheduler::BatchScheduler(QList<Item> items, Options options,
                               QObject* parent)
    : QObject(parent),
      items_(std::move(items)),
      options_(options),
      self_(std::make_shared<BatchScheduler*>(this)) {
  options_.lanes =
      std::clamp(options_.lanes, 1, Thread::TaskRunnerGetter::kMaxGpgLanes);
  lane_busy_ = QList<bool>(options_.lanes, false);
  for (qsizetype i = 0; i < items_.size(); ++i) {
    (items_[i].exclusive ? pending_exclusive_ : pending_).push_back(i);
  }
}

BatchScheduler::~BatchScheduler() { *self_ = nullptr; }

void BatchScheduler::OnProgress(
    std::function<void(qsizetype, qsizetype)> callback) {
  on_progress_ = std::move(callback);
}

void BatchScheduler::OnFinished(std::function<void()> callback) {
  on_finished_ = std::move(callback);
}

void BatchScheduler::Start() {
  if (started_) return;
  started_ = true;
  if (items_.isEmpty()) {
    finish_if_done();
    return;
  }
  queue_dispatch();
}

void BatchScheduler::Stop() {
  stopped_ = true;
  pending_.clear();
  pending_exclusive_.clear();
}

auto BatchScheduler::Total() const -> qsizetype { return items_.size(); }

auto BatchScheduler::Finished() const -> qsizetype { return finished_; }

auto BatchScheduler::Running() const -> int { return running_; }

auto BatchScheduler::PeakRunning() const -> int { return peak_running_; }

auto BatchScheduler::Lanes() const -> int { return options_.lanes; }

void BatchScheduler::queue_dispatch() {
  if (dispatch_queued_ || stopped_) return;
  dispatch_queued_ = true;
  QMetaObject::invokeMethod(
      this, [this]() { dispatch(); }, Qt::QueuedConnection);
}

void BatchScheduler::dispatch() {
  dispatch_queued_ = false;
  while (!stopped_) {
    // The first item runs alone until it reported.
    if (options_.prime && finished_ == 0 && running_ > 0) return;

    qsizetype index = -1;
    int lane = 0;
    for (; lane < options_.lanes; ++lane) {
      if (lane_busy_[lane]) continue;
      index = take_next_for(lane);
      if (index >= 0) break;
    }
    if (index < 0) return;
    start_item(index, lane);
  }
}

auto BatchScheduler::take_next_for(int lane) -> qsizetype {
  // Lane 0 takes whichever item comes first; the others never take an
  // exclusive one.
  const bool exclusive_first =
      lane == 0 && !pending_exclusive_.empty() &&
      (pending_.empty() || pending_exclusive_.front() < pending_.front());
  auto& queue = exclusive_first ? pending_exclusive_ : pending_;
  if (queue.empty()) return -1;
  const auto index = queue.front();
  queue.pop_front();
  return index;
}

void BatchScheduler::start_item(qsizetype index, int lane) {
  lane_busy_[lane] = true;
  ++running_;
  peak_running_ = std::max(peak_running_, running_);

  auto reported = std::make_shared<bool>(false);
  Done done = [self = self_, reported, lane]() {
    if (*reported) return;
    *reported = true;
    if (*self == nullptr) return;
    (*self)->item_done(lane);
  };

  const ScopedGpgOperaLane scope(lane);
  items_[index].start(done);
}

void BatchScheduler::item_done(int lane) {
  lane_busy_[lane] = false;
  --running_;
  ++finished_;
  if (on_progress_) on_progress_(finished_, items_.size());
  finish_if_done();
  // Started from the event loop: an item that reported inside its own start
  // would otherwise start the next one nested in it.
  queue_dispatch();
}

void BatchScheduler::finish_if_done() {
  if (finished_called_ || finished_ < items_.size()) return;
  finished_called_ = true;
  if (on_finished_) on_finished_();
}

}  // namespace GpgFrontend::Shell
