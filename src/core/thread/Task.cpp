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

#include "core/thread/Task.h"

#include <atomic>
#include <cstdint>

#include "utils/MemoryUtils.h"

namespace GpgFrontend::Thread {

namespace {
/// How many DeliverCallbacksToThisThread are alive on this thread.
thread_local int g_deliver_here = 0;
}  // namespace

DeliverCallbacksToThisThread::DeliverCallbacksToThisThread() {
  ++g_deliver_here;
}

DeliverCallbacksToThisThread::~DeliverCallbacksToThisThread() {
  --g_deliver_here;
}

auto CallbackContextOfThisThread() -> QSharedPointer<QObject> {
  if (g_deliver_here == 0) return nullptr;
  // Created here, so it lives in this thread; deleted there too.
  return {new QObject(), [](QObject *context) { context->deleteLater(); }};
}

class Task::Impl {
 public:
  Impl(Task *parent, QString name)
      : parent_(parent),
        uuid_(generate_uuid()),
        name_(std::move(name)),
        callback_context_(CallbackContextOfThisThread()) {
    init();
  }

  Impl(Task *parent, TaskRunnable runnable, QString name,
       DataObjectPtr data_object)
      : parent_(parent),
        uuid_(generate_uuid()),
        name_(std::move(name)),
        runnable_(std::move(runnable)),
        callback_([](int, const DataObjectPtr &) {}),
        data_object_(std::move(data_object)),
        callback_context_(CallbackContextOfThisThread()) {
    init();
  }

  Impl(Task *parent, TaskRunnable runnable, QString name,
       DataObjectPtr data_object, TaskCallback callback)
      : parent_(parent),
        uuid_(generate_uuid()),
        name_(std::move(name)),
        runnable_(std::move(runnable)),
        callback_(std::move(callback)),
        data_object_(std::move(data_object)),
        callback_context_(CallbackContextOfThisThread()) {
    init();
  }

  ~Impl() = default;

  /**
   * @brief
   *
   * @return QString
   */
  [[nodiscard]] auto GetFullID() const -> QString {
    return uuid_ + "/" + name_;
  }

  /**
   * @brief
   *
   * @return QString
   */
  [[nodiscard]] auto GetUUID() const -> QString { return uuid_; }

  /**
   * @brief
   *
   * @return int
   */
  auto Run() -> int {
    if (runnable_) return runnable_(data_object_);
    return 0;
  }

  /**
   * @brief Whether the task, not its return from Run(), says when it ends.
   *
   * @param hold_on true when the task emits SignalTaskShouldEnd itself
   */
  void HoldOnLifeCycle(bool hold_on) { hold_on_ = hold_on; }

  [[nodiscard]] auto HoldsLifeCycle() const -> bool { return hold_on_; }

  /**
   * @brief Claim the task for running; false when it already ran, is
   * running, or was cancelled.
   */
  auto BeginRun() -> bool {
    auto expected = State::kIdle;
    if (state_.compare_exchange_strong(expected, State::kRunning)) return true;
    expected = State::kQueued;
    return state_.compare_exchange_strong(expected, State::kRunning);
  }

  /**
   * @brief Mark the task as asked to run; false when that already happened
   * or it was cancelled.
   */
  auto BeginStart() -> bool {
    auto expected = State::kIdle;
    return state_.compare_exchange_strong(expected, State::kQueued);
  }

  /**
   * @brief Claim the task for cancelling; false when it already started.
   */
  auto BeginCancel() -> bool {
    auto expected = State::kIdle;
    return state_.compare_exchange_strong(expected, State::kCancelled);
  }

  /**
   * @brief
   *
   * @param rtn
   */
  void SetRTN(int rtn) { this->rtn_ = rtn; }

  /**
   * @brief
   *
   * @return auto
   */
  [[nodiscard]] auto GetRTN() const { return this->rtn_; }

 private:
  Task *const parent_;
  const QString uuid_;
  const QString name_;
  TaskRunnable runnable_;                ///<
  TaskCallback callback_;                ///<
  int rtn_ = Task::kInitialRTN;          ///<
  DataObjectPtr data_object_ = nullptr;  ///<
  /// Ended by the task itself rather than by Run() returning.
  bool hold_on_ = false;

  enum class State : std::uint8_t { kIdle, kQueued, kRunning, kCancelled };
  /// Started and cancelled are exclusive: a task that started is never
  /// deleted by a cancel while its end is still on the way to the callback.
  std::atomic<State> state_{State::kIdle};
  /// Where the callback runs; see CallbackContextOfThisThread().
  QSharedPointer<QObject> callback_context_;

  void init() {
    // A task deletes itself once it ended (end() below); a thread pool
    // deleting it as well after run() would free it twice.
    parent_->setAutoDelete(false);

    //
    connect(parent_, &Task::SignalRun, parent_, &Task::slot_exception_safe_run);

    QObject *receiver = callback_context_ != nullptr
                            ? callback_context_.get()
                            : QCoreApplication::instance();
    // Once: the end deletes the task, and a second end already posted to the
    // receiver would run on the freed task. A task that holds its life cycle
    // may end on two paths (done, and stopped from outside), so the first
    // emission takes the connection with it.
    connect(
        parent_, &Task::SignalTaskShouldEnd, receiver,
        [this](int rtn) {
          // set task returning code
          SetRTN(rtn);

          // An exception leaving a slot terminates the process.
          try {
            if (callback_) {
              callback_(rtn_, data_object_);
            }
          } catch (...) {
            LOG_W() << "task: {}, " << GetFullID()
                    << "callback caught exception, rtn: " << rtn;
          }

          LOG_D() << "task" << this->name_
                  << "sending task end signal, rtn:" << rtn;
          parent_->end();
        },
        Qt::SingleShotConnection);
  }

  /**
   * @brief
   *
   * @return QString
   */
  static auto generate_uuid() -> QString {
    return QUuid::createUuid().toString();
  }
};

Task::Task(QString name)
    : p_(SecureCreateUniqueObject<Task::Impl>(this, name)) {}

Task::Task(TaskRunnable runnable, QString name, DataObjectPtr data_object)
    : p_(SecureCreateUniqueObject<Impl>(this, runnable, name, data_object)) {}

Task::Task(TaskRunnable runnable, QString name, DataObjectPtr data_object,
           TaskCallback callback)
    : p_(SecureCreateUniqueObject<Impl>(this, runnable, name, data_object,
                                        callback)) {}

Task::~Task() = default;

/**
 * @brief
 *
 * @return QString
 */
auto Task::GetFullID() const -> QString { return p_->GetFullID(); }

QString Task::GetUUID() const { return p_->GetUUID(); }

void Task::HoldOnLifeCycle(bool hold_on) { p_->HoldOnLifeCycle(hold_on); }

void Task::setRTN(int rtn) { p_->SetRTN(rtn); }

void Task::SafelyRun() { emit SignalRun(); }

void Task::end() {
  emit SignalTaskEnd();
  // Only now: the task lives in its runner's thread, which deletes it as soon
  // as the request arrives, while this thread may still be calling the slots
  // connected to the end. A slot after a slow one would find the task gone
  // and be skipped.
  deleteLater();
}

int Task::Run() { return p_->Run(); }

void Task::run() { this->SafelyRun(); }

Task::TaskHandler::TaskHandler(Task *task) : task_(task) {}

void Task::TaskHandler::Start() {
  if (task_ != nullptr && task_->p_->BeginStart()) task_->SafelyRun();
}

void Task::TaskHandler::Cancel() {
  // Only a task that has not started: one already running emits its end on
  // its own, and deleting it here would leave that end to a freed task.
  if (task_ != nullptr && task_->p_->BeginCancel()) task_->end();
}

auto Task::TaskHandler::GetTask() -> Task * {
  if (task_ != nullptr) return task_;
  return nullptr;
}

void Task::slot_exception_safe_run() noexcept {
  // Runs once: a second start, or a start after a cancel, does nothing.
  if (!p_->BeginRun()) return;

  auto rtn = p_->GetRTN();
  bool threw = false;
  try {
    // Run() will set rtn by itself
    rtn = this->Run();

  } catch (...) {
    LOG_W() << "exception was caught at task: {}" << GetFullID();
    threw = true;
  }

  // A task holding its life cycle ends itself, except when Run() threw: then
  // nothing is left to end it, and it would wait forever.
  if (!p_->HoldsLifeCycle() || threw) emit this->SignalTaskShouldEnd(rtn);
}

auto Task::GetRTN() -> int { return p_->GetRTN(); }
}  // namespace GpgFrontend::Thread