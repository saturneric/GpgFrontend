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
#include "GpgCommandExecutor.h"

#include <qglobal.h>

#include "core/model/DataObject.h"
#include "core/model/GFEngineSupportIf.h"
#include "core/module/Module.h"
#include "core/module/ModuleManager.h"
#include "core/thread/Task.h"
#include "core/thread/TaskRunnerGetter.h"

namespace GpgFrontend {

namespace {

/**
 * @brief Run the command on this thread and wait for it to end.
 *
 * @return exit code (-1 when it did not finish normally), standard output and
 * standard error
 */
auto RunCommandProcess(const QString &cmd, const QStringList &arguments,
                       const GpgCommandExecutorInterator &interact_func)
    -> std::tuple<int, QByteArray, QByteArray> {
  const QString joined_argument = arguments.join(" ");

  // create process
  auto *pcs = new QProcess();
  // move to current thread
  //
  pcs->moveToThread(QThread::currentThread());
  // set process channel mode
  // this is to make sure we can get all output from stdout and stderr
  pcs->setProcessChannelMode(QProcess::SeparateChannels);
  pcs->setProgram(cmd);

  // set arguments
  QStringList q_arguments;
  for (const auto &argument : arguments) {
    q_arguments.append(argument);
  }
  pcs->setArguments(q_arguments);

  QObject::connect(pcs, &QProcess::started, [cmd, joined_argument]() -> void {
    LOG_D() << "\n== Process Execute Started ==\nCommand: " << cmd
            << "\nArguments: " << joined_argument
            << " \n========================";
  });
  QObject::connect(pcs, &QProcess::readyReadStandardOutput,
                   [interact_func, pcs]() {
                     if (interact_func) interact_func(pcs);
                   });
  QObject::connect(pcs, &QProcess::errorOccurred,
                   [=](QProcess::ProcessError error) {
                     LOG_W() << "caught error while executing command: " << cmd
                             << joined_argument << ", error:" << error;
                   });

  LOG_D() << "\n== Process Execute Ready ==\nCommand: " << cmd
          << "\nArguments: " << joined_argument << "\n========================";

  pcs->start();
  // No timeout: these commands can sit behind a pinentry prompt for as long
  // as the user takes. The default cut them off after 30 s, and the exit code
  // of a process that has not finished reads as 0, a success.
  const auto finished = pcs->waitForFinished(-1);

  auto out = pcs->readAllStandardOutput();
  auto err = pcs->readAllStandardError();
  auto code = pcs->exitCode();
  // Never started, crashed or killed: exitCode() says nothing then, and
  // whatever it holds must not be taken for the command's answer.
  if (!finished || pcs->exitStatus() != QProcess::NormalExit) {
    LOG_W() << "command did not finish normally:" << cmd << joined_argument
            << ", error:" << pcs->error();
    code = -1;
  }

  LOG_D() << "\n==== Process Execution Summary ====\n"
          << "Command: " << cmd << "\n"
          << "Arguments: " << joined_argument << "\n"
          << "Exit Code: " << code << "\n"
          << "---- Standard Output ----\n"
          << out << "\n"
          << "---- Standard Error ----\n"
          << err << "\n"
          << "===============================";

  pcs->close();
  pcs->deleteLater();

  return {code, out, err};
}

}  // namespace

auto BuildTaskFromExecCtx(const GpgCommandExecutor::ExecuteContext &context)
    -> Thread::Task * {
  const auto &cmd = context.cmd;
  const auto &arguments = context.arguments;
  const auto &int_func = context.int_func;
  const auto &cb = context.cb_func;

  Thread::Task::TaskCallback result_callback = [cmd](int /*rtn*/,
                                                     const DataObjectPtr &obj) {
    LOG_D() << "data object args count of cmd executor result callback:"
            << obj->GetObjectSize();

    if (!obj->Check<int, QByteArray, QByteArray,
                    GpgCommandExecutorCallback>()) {
      LOG_W() << "failed gpg command: " << cmd;
      return;
    }

    auto code = ExtractParams<int>(obj, 0);
    auto out = ExtractParams<QByteArray>(obj, 1);
    auto err = ExtractParams<QByteArray>(obj, 2);
    auto cb = ExtractParams<GpgCommandExecutorCallback>(obj, 3);

    if (cb) cb(code, out, err);
  };

  Thread::Task::TaskRunnable runner =
      [](const DataObjectPtr &data_object) -> int {
    LOG_D() << "process runner called, data object size:"
            << data_object->GetObjectSize();

    if (!data_object->Check<QString, QStringList, GpgCommandExecutorInterator,
                            GpgCommandExecutorCallback>()) {
      FLOG_W("data object checking failed");
      return -1;
    }

    // get arguments
    auto cmd = ExtractParams<QString>(data_object, 0);
    auto arguments = ExtractParams<QStringList>(data_object, 1);
    auto interact_func =
        ExtractParams<GpgCommandExecutorInterator>(data_object, 2);
    auto callback = ExtractParams<GpgCommandExecutorCallback>(data_object, 3);

    auto [code, out, err] = RunCommandProcess(cmd, arguments, interact_func);
    data_object->Swap({code, out, err, callback});
    return 0;
  };

  return new Thread::Task(
      std::move(runner),
      QString("GpgCommamdExecutor(%1){%2}").arg(cmd).arg(arguments.join(' ')),
      TransferParams(cmd, arguments, int_func, cb), std::move(result_callback));
}

namespace {

auto TargetTaskRunner(const GpgCommandExecutor::ExecuteContext &context)
    -> Thread::TaskRunnerPtr {
  if (context.task_runner != nullptr) return context.task_runner;
  return Thread::TaskRunnerGetter::GetInstance().GetTaskRunner(
      Thread::TaskRunnerGetter::kTaskRunnerType_External_Process);
}

/**
 * @brief Whether this thread waits for a command in an event loop.
 *
 * Only the application's thread does. Anywhere else such a loop also runs what
 * is queued to this thread meanwhile: on a task runner, its next tasks start
 * nested inside the waiting one and end before it, in reverse order.
 */
auto WaitsInEventLoop() -> bool {
  auto *app = QCoreApplication::instance();
  return app != nullptr && QThread::currentThread() == app->thread();
}

/**
 * @brief Run the commands and block, without an event loop, until all ended;
 * then call their callbacks on this thread, in order.
 */
void ExecuteBlocking(const GpgCommandExecutor::ExecuteContexts &contexts) {
  struct Outcome {
    int code = -1;
    QByteArray out;
    QByteArray err;
  };
  auto outcomes = QSharedPointer<std::vector<Outcome>>::create(contexts.size());
  auto ended = QSharedPointer<QSemaphore>::create(0);
  int posted = 0;

  for (qsizetype i = 0; i < contexts.size(); ++i) {
    const auto &context = contexts[i];
    auto runner = TargetTaskRunner(context);

    // Posted to this very thread, it would never start while we wait.
    if (runner->GetThread() == QThread::currentThread()) {
      auto [code, out, err] =
          RunCommandProcess(context.cmd, context.arguments, context.int_func);
      (*outcomes)[i] = {code, out, err};
      continue;
    }

    runner->PostTask(new Thread::Task(
        [outcomes, ended, i, cmd = context.cmd, arguments = context.arguments,
         int_func = context.int_func](const DataObjectPtr &) -> int {
          const auto release = qScopeGuard([&ended] { ended->release(); });
          auto [code, out, err] = RunCommandProcess(cmd, arguments, int_func);
          (*outcomes)[i] = {code, out, err};
          return 0;
        },
        QString("GpgCommamdExecutor(%1){%2}")
            .arg(context.cmd)
            .arg(context.arguments.join(' '))));
    ++posted;
  }

  FLOG_D() << "blocking until" << posted << "gpg commands finish...";
  ended->acquire(posted);

  for (qsizetype i = 0; i < contexts.size(); ++i) {
    const auto &outcome = (*outcomes)[i];
    if (contexts[i].cb_func) {
      contexts[i].cb_func(outcome.code, outcome.out, outcome.err);
    }
  }
}

}  // namespace

void GpgCommandExecutor::ExecuteSync(const ExecuteContext &context) {
  if (!WaitsInEventLoop()) {
    ExecuteBlocking({context});
    return;
  }

  // The wait below is an event loop on this thread: the callback comes here,
  // not to a GUI thread that may itself be waiting.
  Thread::Task *task = nullptr;
  {
    const Thread::DeliverCallbacksToThisThread here;
    task = BuildTaskFromExecCtx(context);
  }

  // Queued: the task can end before exec() below starts, and a quit()
  // delivered directly then would be lost, leaving exec() blocked forever.
  QEventLoop looper;
  QObject::connect(task, &Thread::Task::SignalTaskEnd, &looper,
                   &QEventLoop::quit, Qt::QueuedConnection);

  Thread::TaskRunnerPtr target_task_runner = context.task_runner;

  if (target_task_runner == nullptr) {
    target_task_runner =
        GpgFrontend::Thread::TaskRunnerGetter::GetInstance().GetTaskRunner(
            Thread::TaskRunnerGetter::kTaskRunnerType_External_Process);
  }
  target_task_runner->PostTask(task);

  // The task runs on another thread; this loop keeps the caller's references
  // alive and receives the result callback until it is done.
  FLOG_D() << "blocking until gpg command " << context.cmd << context.arguments
           << " finish...";
  looper.exec();
}

void GpgCommandExecutor::ExecuteConcurrentlyAsync(
    const ExecuteContexts &contexts) {
  for (const auto &context : contexts) {
    Thread::Task *task = BuildTaskFromExecCtx(context);

    if (context.task_runner != nullptr) {
      context.task_runner->PostTask(task);
    } else {
      GpgFrontend::Thread::TaskRunnerGetter::GetInstance()
          .GetTaskRunner(
              Thread::TaskRunnerGetter::kTaskRunnerType_External_Process)
          ->PostTask(task);
    }
  }
}

void GpgCommandExecutor::ExecuteConcurrentlySync(
    const ExecuteContexts &contexts) {
  // Nothing would ever end the wait below.
  if (contexts.empty()) return;

  if (!WaitsInEventLoop()) {
    ExecuteBlocking(contexts);
    return;
  }

  QEventLoop looper;
  auto remaining_tasks = contexts.size();
  Thread::TaskRunnerPtr target_task_runner = nullptr;

  for (const auto &context : contexts) {
    const auto &cmd = context.cmd;
    LOG_D() << "gpg concurrently called cmd: " << cmd;

    // Delivered here, where the loop below waits for it; see ExecuteSync().
    Thread::Task *task = nullptr;
    {
      const Thread::DeliverCallbacksToThisThread here;
      task = BuildTaskFromExecCtx(context);
    }

    // Queued to the looper: a task can end before looper.exec() starts, and a
    // quit() delivered directly then is lost, leaving exec() blocked forever.
    QObject::connect(
        task, &Thread::Task::SignalTaskEnd, &looper,
        [&]() {
          --remaining_tasks;
          LOG_D() << "remaining tasks: " << remaining_tasks;
          if (remaining_tasks <= 0) {
            FLOG_D("no remaining task, quit");
            looper.quit();
          }
        },
        Qt::QueuedConnection);

    if (context.task_runner != nullptr) {
      target_task_runner = context.task_runner;
    } else {
      target_task_runner =
          GpgFrontend::Thread::TaskRunnerGetter::GetInstance().GetTaskRunner(
              Thread::TaskRunnerGetter::kTaskRunnerType_External_Process);
    }

    target_task_runner->PostTask(task);
  }

  FLOG_D("blocking until concurrent gpg commands finish...");
  // block until task finished
  // this is to keep reference vaild until task finished
  looper.exec();
}

GpgCommandExecutor::ExecuteContext::ExecuteContext(
    QString cmd, QStringList arguments, GpgCommandExecutorCallback callback,
    QSharedPointer<Thread::TaskRunner> task_runner,
    GpgCommandExecutorInterator int_func)
    : cmd(std::move(cmd)),
      arguments(std::move(arguments)),
      cb_func(std::move(callback)),
      int_func(std::move(int_func)),
      task_runner(std::move(task_runner)) {}

GpgCommandExecutor::ExecuteContext::ExecuteContext(
    QStringList arguments, GpgCommandExecutorCallback callback,
    QSharedPointer<Thread::TaskRunner> task_runner,
    GpgCommandExecutorInterator int_func)
    : arguments(std::move(arguments)),
      cb_func(std::move(callback)),
      int_func(std::move(int_func)),
      task_runner(std::move(task_runner)) {}

GpgCommandExecutor::GpgCommandExecutor(int channel)
    : GpgFrontend::SingletonFunctionObject<GpgCommandExecutor>(channel) {}

auto PrepareContext(const OpenPGPContext &ctx_, const QString &path,
                    const GpgCommandExecutor::ExecuteContext &context)
    -> std::tuple<bool, GpgCommandExecutor::ExecuteContext> {
  if (context.cmd.isEmpty() && path.isEmpty()) {
    LOG_E() << "failed to execute gpg command, gpg binary path is empty.";
    return {false, {}};
  }

  LOG_D() << "got path:" << path << "context channel:" << ctx_.GetChannel()
          << "home path: " << ctx_.EngineHomePath();

  GpgCommandExecutor::ExecuteContext ctx = {
      context.cmd.isEmpty() ? path : context.cmd,
      context.arguments,
      context.cb_func,
      context.task_runner,
      context.int_func,
  };

  // Unconditional: this is the only place a command built through this class
  // gets a home directory, so there is no caller-supplied one to defer to. An
  // opt-out here is what previously let a caller hand-roll --homedir from
  // KeyDBPath() and send gpg to a directory the agent had never bound.
  if (!ctx_.EngineHomePath().isEmpty()) {
    ctx.arguments.prepend(QDir::toNativeSeparators(ctx_.EngineHomePath()));
    ctx.arguments.prepend("--homedir");
  }

  return {true, ctx};
}

auto PrepareExecuteSyncContext(
    const OpenPGPContext &ctx_, const QString &path,
    const GpgCommandExecutor::ExecuteContext &context)
    -> std::tuple<int, QByteArray, QByteArray> {
  auto ctx = context;

  // Stays -1 when the task never reports, so a command that did not run is
  // never read as one that succeeded.
  int pcs_exit_code = -1;
  QByteArray pcs_stdout;
  QByteArray pcs_stderr;

  // Captures the result for the return value and still hands it to the
  // caller's own callback, which used to be replaced here and never called.
  ctx.cb_func = [&, caller_cb = context.cb_func](int exit_code,
                                                 const QByteArray &out,
                                                 const QByteArray &err) {
    pcs_exit_code = exit_code;
    pcs_stdout = out;
    pcs_stderr = err;
    if (caller_cb) caller_cb(exit_code, out, err);
  };

  auto [ret, ctx2] = PrepareContext(ctx_, path, ctx);
  if (ret) {
    GpgFrontend::GpgCommandExecutor::ExecuteSync(ctx2);
    return {pcs_exit_code, pcs_stdout, pcs_stderr};
  }
  return {-1, "invalid context", ""};
}

auto GpgCommandExecutor::GpgExecuteSync(const ExecuteContext &context)
    -> std::tuple<int, QByteArray, QByteArray> {
  if (!GPG_CTX_MIN_SUPPORT()) {
    return {-1, "gpg command execution is not supported in current context",
            ""};
  }

  return PrepareExecuteSyncContext(ctx_,
                                   Module::RetrieveRTValueTypedOrDefault<>(
                                       "core", "gpgme.ctx.app_path", QString{}),
                                   context);
}

auto GpgCommandExecutor::GpgConfExecuteSync(const ExecuteContext &context)

    -> std::tuple<int, QByteArray, QByteArray> {
  if (!GPG_CTX_MIN_SUPPORT()) {
    return {-1, "gpg command execution is not supported in current context",
            ""};
  }

  return PrepareExecuteSyncContext(
      ctx_,
      Module::RetrieveRTValueTypedOrDefault<>("core", "gpgme.ctx.gpgconf_path",
                                              QString{}),
      context);
}

}  // namespace GpgFrontend