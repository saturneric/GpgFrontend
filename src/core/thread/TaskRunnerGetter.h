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

#include <mutex>

#include "core/function/basic/GpgFunctionObject.h"
#include "core/thread/TaskRunner.h"

namespace GpgFrontend::Thread {

using TaskRunnerPtr = QSharedPointer<TaskRunner>;

/**
 * @brief Singleton registry that provides a dedicated TaskRunner per purpose.
 *
 * Each TaskRunnerType maps to a lazily-created, auto-started TaskRunner backed
 * by its own thread. Callers retrieve runners by type and post tasks to them.
 * StopAllTaskRunner() stops every runner at application shutdown.
 */
class GF_CORE_EXPORT TaskRunnerGetter
    : public GpgFrontend::SingletonFunctionObject<TaskRunnerGetter> {
 public:
  /**
   * @brief Identifies the purpose of a TaskRunner, each backed by its own thread.
   */
  enum TaskRunnerType {
    kTaskRunnerType_Default,           ///< General-purpose tasks
    kTaskRunnerType_GPG,               ///< GPG/OpenPGP operations
    kTaskRunnerType_IO,                ///< File and disk I/O
    kTaskRunnerType_Network,           ///< Network requests
    kTaskRunnerType_Module,            ///< Module registration and lifecycle
    kTaskRunnerType_External_Process,  ///< External process execution
  };

  /**
   * @brief Construct the getter for the given singleton channel.
   *
   * @param channel singleton channel identifier
   */
  explicit TaskRunnerGetter(
      int channel = SingletonFunctionObject::GetDefaultChannel());

  /**
   * @brief Return the TaskRunner for the given type, creating and starting it
   * if needed.
   *
   * Thread-safe; lazily creates a new TaskRunner on first access for each type.
   *
   * @param runner_type type of task runner to retrieve (default:
   * kTaskRunnerType_Default)
   * @return shared pointer to the TaskRunner, never null; after
   * StopAllTaskRunner() it may be a stopped runner, which drops what is
   * posted to it (see TaskRunner::Stop)
   */
  auto GetTaskRunner(TaskRunnerType runner_type = kTaskRunnerType_Default)
      -> TaskRunnerPtr;

  /// How many GPG lanes there can be, lane 0 included.
  static constexpr int kMaxGpgLanes = 16;

  /**
   * @brief The runner of GPG lane @p lane, creating and starting it if needed.
   *
   * Lane 0 is the kTaskRunnerType_GPG runner itself. The others let a batch
   * run several operations at once, each lane one at a time. Every lane is a
   * thread of its own that lives until StopAllTaskRunner(): a GnuPG context
   * keeps the gpgme contexts of each thread that used it for its whole life,
   * so threads that come and go would pile them up.
   *
   * Thread-safe. A lane outside [0, kMaxGpgLanes), or any lane but 0 once the
   * core is shutting down, gives lane 0.
   *
   * @param lane the lane wanted
   * @return its runner, never null
   */
  auto GetGpgLaneRunner(int lane) -> TaskRunnerPtr;

  /**
   * @brief Stop all running TaskRunners within one shared deadline.
   *
   * Should be called during application shutdown before destroying the
   * singletons, which a runner still running would go on using.
   *
   * @param timeout_ms how long all of them together may take; negative
   * waits for as long as it takes
   * @return whether every runner stopped
   */
  auto StopAllTaskRunner(int timeout_ms = 5000) -> bool;

 private:
  // Map from runner type to its TaskRunner instance.
  std::map<TaskRunnerType, TaskRunnerPtr> task_runners_;
  // GPG lanes 1 and up, by lane; lane 0 is in task_runners_.
  std::map<int, TaskRunnerPtr> gpg_lanes_;
  // Guards task_runners_ and gpg_lanes_ for thread-safe lazy creation.
  std::mutex task_runners_map_lock_;
};

}  // namespace GpgFrontend::Thread
