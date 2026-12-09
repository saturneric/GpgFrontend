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

#include <QPointer>
#include <functional>

#include "core/thread/Task.h"
#include "core/thread/TaskRunnerGetter.h"

namespace GpgFrontend::Mobile {

/**
 * @brief Runs @p work on the runner @p runner, then @p done on the calling
 * thread, unless @p context has gone by then.
 *
 * @param context the object @p done belongs to
 * @param runner where @p work runs
 * @param name the task's name, for the log
 * @param work the part that may not run on the interface thread
 * @param done what follows it, here
 */
inline void OffThread(QObject* context,
                      Thread::TaskRunnerGetter::TaskRunnerType runner,
                      const QString& name, std::function<void()> work,
                      std::function<void()> done) {
  QPointer<QObject> guard(context);
  auto* task = new Thread::Task(
      [work = std::move(work)](const DataObjectPtr&) -> int {
        work();
        return 0;
      },
      name, TransferParams(),
      [guard, done = std::move(done)](int, const DataObjectPtr&) {
        if (guard != nullptr) done();
      });
  Thread::TaskRunnerGetter::GetInstance().GetTaskRunner(runner)->PostTask(task);
}

}  // namespace GpgFrontend::Mobile
