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

#include "core/model/DataObject.h"

namespace GpgFrontend::Thread {

class TaskRunner;

/**
 * @brief While alive, tasks and events made on this thread deliver their
 * callbacks to this thread instead of the application's.
 *
 * For a caller that waits for the callback in an event loop of its own, such
 * as a synchronous command run on a worker: delivered to the application's
 * thread, its wait depended on the GUI being free, and stalled while the GUI
 * itself waited. Only for such callers: a thread that waits by blocking
 * instead never sees a callback queued to it.
 */
class GF_CORE_EXPORT DeliverCallbacksToThisThread {
 public:
  DeliverCallbacksToThisThread();
  ~DeliverCallbacksToThisThread();
  DeliverCallbacksToThisThread(const DeliverCallbacksToThisThread&) = delete;
  auto operator=(const DeliverCallbacksToThisThread&)
      -> DeliverCallbacksToThisThread& = delete;
};

/**
 * @brief Where a callback made now is delivered.
 *
 * A QThread object cannot serve: it lives in the thread that created it, not
 * in the thread it runs, so a callback queued to one ran on a thread nobody
 * chose. Deleted with deleteLater() once the last copy is gone.
 *
 * @return an object living in this thread while a
 * DeliverCallbacksToThisThread is alive on it; nullptr otherwise, meaning the
 * application's thread
 */
auto GF_CORE_EXPORT CallbackContextOfThisThread() -> QSharedPointer<QObject>;

/**
 * @brief Unit of work that runs on a TaskRunner's thread and optionally
 * delivers a result via callback to the construction thread.
 *
 * A Task wraps a TaskRunnable (executed on the runner thread) and an optional
 * TaskCallback (invoked on the application's thread, or on the constructing
 * thread when it asked for that with DeliverCallbacksToThisThread). Subclasses
 * may override Run() instead of supplying a runnable; such a task ends on the
 * same thread a callback would. The return code from
 * Run() is stored and passed to the callback. Tasks are identified by a UUID
 * and a human-readable name.
 */
class GF_CORE_EXPORT Task : public QObject, public QRunnable {
  Q_OBJECT
 public:
  friend class TaskRunner;

  // Called on the runner thread; receives the data object and returns an int
  // return code.
  using TaskRunnable = std::function<int(DataObjectPtr)>;
  // Called after Run() completes, on the application's thread unless the
  // constructing thread asked otherwise (see DeliverCallbacksToThisThread);
  // receives the
  // return code and data object.
  using TaskCallback = std::function<void(int, DataObjectPtr)>;

  // Sentinel return code indicating the task has not yet completed.
  static const int kInitialRTN = -99;

  /**
   * @brief Handle to a registered Task, to start it later or drop it unstarted.
   *
   * Not RAII: a task registered and neither started nor cancelled is never
   * freed. Use it on the thread that registered the task; the task itself
   * lives on its runner's thread and deletes itself there once it ended.
   * Exported on its own: on Windows the enclosing class's export does not
   * reach a nested class.
   */
  class GF_CORE_EXPORT TaskHandler {
   public:
    /**
     * @brief Wrap the given raw task pointer.
     *
     * @param task the task, or nullptr for a refused operation (Start and
     *             Cancel then do nothing)
     */
    explicit TaskHandler(Task* task);

    /**
     * @brief Schedule the task for execution on its runner thread.
     */
    void Start();

    /**
     * @brief Drop the task if it has not started: it is deleted without
     * running and its callback is never called.
     *
     * Does nothing once the task started, even if Start() only queued it; a
     * started task always ends through its callback.
     */
    void Cancel();

    /**
     * @brief Return the raw task pointer held by this handler.
     *
     * @return raw task pointer, or nullptr if the task has been destroyed
     */
    auto GetTask() -> Task*;

   private:
    QPointer<Task> task_;
  };

  /**
   * @brief Construct a named task with no runnable; subclasses override Run().
   *
   * SignalTaskEnd is emitted on the application's thread, or on the
   * constructing thread when it asked for that with
   * DeliverCallbacksToThisThread.
   *
   * @param name human-readable name for logging and identification
   */
  explicit Task(QString name);

  /**
   * @brief Construct a task with a runnable and no callback.
   *
   * @param runnable function executed on the runner thread
   * @param name human-readable name
   * @param data_object data passed to the runnable (default: nullptr)
   */
  explicit Task(TaskRunnable runnable, QString name,
                DataObjectPtr data_object = nullptr);

  /**
   * @brief Construct a task with a runnable and a result callback.
   *
   * @param runnable function executed on the runner thread
   * @param name human-readable name
   * @param data data object passed to the runnable and callback
   * @param callback function invoked after completion on the application's
   * thread, or on the constructing thread while it holds a
   * DeliverCallbacksToThisThread
   */
  explicit Task(TaskRunnable runnable, QString name, DataObjectPtr data,
                TaskCallback callback);

  ~Task() override;

  /**
   * @brief Return the task's unique UUID string.
   *
   * @return UUID string
   */
  [[nodiscard]] auto GetUUID() const -> QString;

  /**
   * @brief Return the full identifier in the form "UUID/name".
   *
   * @return full identifier string
   */
  [[nodiscard]] auto GetFullID() const -> QString;

  /**
   * @brief Choose who ends the task.
   *
   * By default the task ends (callback, then deletion) as soon as Run()
   * returns. With @p hold_on = true it stays alive after Run() returns and
   * must emit SignalTaskShouldEnd itself on every path, failures included
   * (e.g. for event-loop-based chunked work); only a Run() that throws is
   * still ended for it.
   *
   * @param hold_on true when the task emits SignalTaskShouldEnd itself
   */
  void HoldOnLifeCycle(bool hold_on);

  /**
   * @brief Execute the task's work; may be overridden by subclasses.
   *
   * Runs on the runner thread. The default implementation calls the
   * TaskRunnable if one was supplied.
   *
   * @return return code passed to the callback (0 = success) when the task
   * does not hold its life cycle; a task that does passes its own code with
   * SignalTaskShouldEnd
   */
  virtual auto Run() -> int;

  /**
   * @brief Return the return code produced by the most recent Run() call.
   *
   * Returns kInitialRTN until the task ended; read it on the thread the
   * callback runs on.
   *
   * @return task return code
   */
  [[nodiscard]] auto GetRTN() -> int;

 public slots:
  /**
   * @brief Ask the task to run: queued to its own thread through SignalRun,
   * where Run() is called once, exceptions caught.
   *
   * A second call, or a call after TaskHandler::Cancel(), does nothing.
   */
  void SafelyRun();

 signals:
  /**
   * @brief Emitted by SafelyRun() to start the task on its own thread.
   */
  void SignalRun();

  /**
   * @brief Emitted to request task termination with the given return code.
   *
   * @param rtn return code to deliver to the callback
   */
  void SignalTaskShouldEnd(int rtn);

  /**
   * @brief Emitted after the task's callback has been invoked and the lifecycle
   * is complete.
   */
  void SignalTaskEnd();

 protected:
  /**
   * @brief Set the return code that will be passed to the callback.
   *
   * @param rtn return code
   */
  void setRTN(int rtn);

 private slots:
  /**
   * @brief Runs Run() once on the task's thread, catching all exceptions,
   * then emits SignalTaskShouldEnd unless the task holds its life cycle (and
   * Run() did not throw).
   */
  void slot_exception_safe_run() noexcept;

 private:
  class Impl;
  SecureUniquePtr<Impl> p_;

  /**
   * @brief Emits SignalTaskEnd, then asks for the task's deletion.
   */
  void end();

  // QRunnable::run() override; calls SafelyRun(), so Run() still happens on
  // the task's own thread, through its event loop.
  void run() override;
};
}  // namespace GpgFrontend::Thread
