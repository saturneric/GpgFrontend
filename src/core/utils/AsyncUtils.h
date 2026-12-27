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

#include "core/model/GFEngineSupportIf.h"
#include "core/thread/Task.h"
#include "core/typedef/CoreTypedef.h"
#include "core/typedef/GpgTypedef.h"

namespace GpgFrontend {

/**
 * @brief An error reported for an engine call on @p channel that the engine
 * did not itself describe, as that engine's.
 *
 * On a GnuPG channel it reads as GnuPG's code for @p code; on an rPGP channel
 * it carries no native value.
 *
 * @param channel the channel the call ran on, or was refused on
 * @param code what went wrong
 * @return the error
 */
auto GF_CORE_EXPORT EngineErrorOf(int channel, GFErrorCode code) -> GFError;

/**
 * @brief Run a GPG operation asynchronously on the dedicated GPG task runner.
 *
 * Refused before anything is queued, with the callback called synchronously,
 * before this returns, and a null TaskHandler returned:
 * - kNOT_OPERATIONAL when @p channel names a key database that is gone or
 *   never opened;
 * - kNOT_SUPPORTED when the channel's engine lacks @p support_ifs.
 *
 * Otherwise the runnable is executed on the GPG thread (the lane of an open
 * ScopedGpgOperaLane, if any) and the callback is
 * delivered on completion, on the application's thread (or the calling thread,
 * see Thread::DeliverCallbacksToThisThread), with:
 * - kCANCELED when a cancel was pending for the channel before it started;
 * - kABORTED (application origin) when the runnable threw;
 * - whatever the runnable returned otherwise.
 *
 * @param channel OpenPGP context channel
 * @param runnable GPG operation to execute on the runner thread
 * @param callback function invoked with (GFError, DataObjectPtr) as above
 * @param operation human-readable operation name used for task identification
 * @param support_ifs engine capability requirements that must be satisfied
 * @return TaskHandler for the scheduled task, or a null handler if unsupported
 */
auto GF_CORE_EXPORT RunGpgOperaAsync(int channel,
                                     const GpgOperaRunnable& runnable,
                                     const GFOperationCallback& callback,
                                     const QString& operation,
                                     const QList<EngineSupportIf>& support_ifs)
    -> Thread::Task::TaskHandler;

/**
 * @brief Sends the RunGpgOperaAsync() calls made on this thread while it is
 * alive to one GPG lane (see Thread::TaskRunnerGetter::GetGpgLaneRunner).
 *
 * For a batch that runs several operations at once, one per lane: the
 * operation calls stay as they are, and the scope around each says where it
 * runs. Without one, or with lane 0, work goes to the GPG runner as always.
 * Scopes nest; the innermost wins.
 *
 * On a lane other than 0, an operation on a GnuPG channel whose lane thread
 * cannot get gpgme contexts of its own fails with kNOT_OPERATIONAL instead of
 * sharing another thread's.
 */
class GF_CORE_EXPORT ScopedGpgOperaLane {
 public:
  explicit ScopedGpgOperaLane(int lane);
  ~ScopedGpgOperaLane();

  ScopedGpgOperaLane(const ScopedGpgOperaLane&) = delete;
  auto operator=(const ScopedGpgOperaLane&) -> ScopedGpgOperaLane& = delete;

  /**
   * @brief The lane the calling thread's RunGpgOperaAsync() calls go to now.
   *
   * @return the innermost scope's lane, or 0 without one
   */
  static auto Current() -> int;

 private:
  int previous_;
};

/**
 * @brief Run a GPG operation synchronously on the calling thread.
 *
 * Returns kNOT_OPERATIONAL for a channel whose key database is gone or never
 * opened, and kNOT_SUPPORTED when its engine lacks @p support_ifs, without
 * running anything. A RequestCancelGpgOperation() for the channel aborts it
 * in flight as well (it is not skipped beforehand).
 *
 * @param channel OpenPGP context channel
 * @param runnable GPG operation to execute
 * @param operation human-readable operation name (used for logging)
 * @param support_ifs engine capability requirements that must be satisfied
 * @return tuple of (GFError, DataObjectPtr) with the operation result
 */
auto GF_CORE_EXPORT RunGpgOperaSync(int channel,
                                    const GpgOperaRunnable& runnable,
                                    const QString& operation,
                                    const QList<EngineSupportIf>& support_ifs)
    -> std::tuple<GFError, DataObjectPtr>;

/**
 * @brief Run a general operation asynchronously on the default task runner.
 *
 * @param runnable operation to execute on the runner thread
 * @param callback function invoked with (GFOperaStatus, DataObjectPtr) on the
 * application's thread (see Thread::DeliverCallbacksToThisThread); -1 when the
 * runnable threw
 * @param operation human-readable operation name used for task identification
 * @return TaskHandler for the scheduled task
 */
auto GF_CORE_EXPORT RunOperaAsync(const OperaRunnable& runnable,
                                  const OperationCallback& callback,
                                  const QString& operation)
    -> Thread::Task::TaskHandler;

/**
 * @brief Request cancellation of the GPG operations running on @p channel.
 *
 * Engine-agnostic: aborts an in-flight rPGP streaming operation (via the
 * channel's Rust cancel flag) and the in-flight GnuPG operations (via
 * gpgme_cancel_async) of the threads running RunGpgOperaAsync() or
 * RunGpgOperaSync() work on the channel; contexts not in use are left alone.
 * Still per channel, not per operation: another caller's operation running on
 * the same channel at that moment (a module's) is cancelled too. The
 * cancelled operation completes through its normal callback path with
 * kCANCELED. Also marks any operations still queued on the GPG runner for
 * this channel so that they are skipped rather than executed. Other channels
 * are unaffected. Safe to call when nothing is running, and never builds a
 * context for a channel that has none.
 *
 * @param channel OpenPGP context channel of the operation to cancel
 */
void GF_CORE_EXPORT RequestCancelGpgOperation(int channel);

/**
 * @brief RequestCancelGpgOperation(), but only while a GpgOperationCancelScope
 * is open on @p channel to clear it again.
 *
 * For a prompt of an operation, whose refusal ends the whole batch the
 * operation is part of. An operation run without a scope ends by itself, and a
 * cancel left behind would end the next one.
 *
 * @return whether there was a batch to cancel
 */
auto GF_CORE_EXPORT RequestCancelGpgBatch(int channel) -> bool;

/**
 * @brief Clear the cancellation flag for @p channel.
 *
 * Call before starting a new operation (or batch of operations) on a channel so
 * that a previous cancellation request for it does not affect the new work.
 *
 * @param channel OpenPGP context channel whose cancellation state to clear
 */
void GF_CORE_EXPORT ResetGpgOperationCancelState(int channel);

/**
 * @brief Return whether a cancellation has been requested for @p channel and
 * not yet reset.
 *
 * @param channel OpenPGP context channel to query
 * @return true if cancellation is pending for the channel
 */
auto GF_CORE_EXPORT IsGpgOperationCancelRequested(int channel) -> bool;

/**
 * @brief The cancel state of one cancelable batch of operations on a channel.
 *
 * Clears any leftover cancellation for the channel when the batch starts and
 * any cancellation requested during it when the batch ends, so a cancel only
 * ever affects the batch it was requested for. Without the clear on exit, a
 * cancel would stay pending and later work on the channel whose wait carries
 * no cancel channel (key edits, module calls) would be skipped as cancelled.
 *
 * Scopes on one channel nest: only the outermost one clears, so a wait nested
 * inside a running batch neither forgets a cancel the user asked for nor ends
 * the batch's cancel early.
 *
 * A negative channel (a non-cancelable wait) makes the scope a no-op.
 */
class GF_CORE_EXPORT GpgOperationCancelScope {
 public:
  /**
   * @brief Start the batch, clearing any leftover cancellation.
   *
   * @param channel OpenPGP context channel of the batch, or negative for none
   */
  explicit GpgOperationCancelScope(int channel);

  /**
   * @brief End the batch, clearing a cancellation requested during it.
   *
   */
  ~GpgOperationCancelScope();

  GpgOperationCancelScope(const GpgOperationCancelScope&) = delete;
  auto operator=(const GpgOperationCancelScope&)
      -> GpgOperationCancelScope& = delete;

 private:
  int channel_;
};

}  // namespace GpgFrontend
