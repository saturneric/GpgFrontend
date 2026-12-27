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

#include "AsyncUtils.h"

#include <map>
#include <mutex>
#include <thread>
#include <unordered_set>

#include "core/GFCoreRust.h"
#if GF_ENGINE_GNUPG
#include "core/function/gpg/GpgContext.h"
#include "core/function/gpg/GpgErrorMap.h"
#endif
#include "core/function/openpgp/ChannelHandle.h"
#include "core/function/openpgp/OpenPGPContext.h"
#include "core/model/DataObject.h"
#include "core/module/GlobalRegisterTableKeys.h"
#include "core/module/ModuleManager.h"
#include "core/thread/Task.h"
#include "core/thread/TaskRunnerGetter.h"

namespace GpgFrontend {

namespace {
// Per-channel cancellation flags shared between the UI thread (which requests a
// cancel) and the GPG runner thread (which checks before starting a queued
// operation). Keyed by channel so that cancelling an operation on one channel
// never disturbs an operation on another. A channel is present in the set only
// while a cancel is pending for it.
std::mutex g_gpg_cancel_mutex;
std::unordered_set<int> g_gpg_cancelled_channels;

void SetChannelCancelled(int channel, bool cancelled) {
  std::lock_guard<std::mutex> lock(g_gpg_cancel_mutex);
  if (cancelled) {
    g_gpg_cancelled_channels.insert(channel);
  } else {
    g_gpg_cancelled_channels.erase(channel);
  }
}

auto IsChannelCancelled(int channel) -> bool {
  std::lock_guard<std::mutex> lock(g_gpg_cancel_mutex);
  return g_gpg_cancelled_channels.count(channel) != 0;
}

// How many GpgOperationCancelScope are open per channel. Only the outermost
// one clears the channel's cancel state: a scope opened by a wait nested in a
// running batch used to clear the cancel the user had just asked for.
std::map<int, int> g_gpg_cancel_scope_depth;

// The threads running an operation of RunGpgOperaAsync or RunGpgOperaSync,
// per channel. A cancel reaches the GnuPG contexts of these threads only, not
// every context the channel ever handed out: one idle, or used outside these
// two, is left alone.
std::multimap<int, std::thread::id> g_gpg_running_threads;

class RunningOperationMark {
 public:
  explicit RunningOperationMark(int channel)
      : channel_(channel), thread_(std::this_thread::get_id()) {
    std::lock_guard<std::mutex> lock(g_gpg_cancel_mutex);
    it_ = g_gpg_running_threads.emplace(channel_, thread_);
  }

  ~RunningOperationMark() {
    std::lock_guard<std::mutex> lock(g_gpg_cancel_mutex);
    g_gpg_running_threads.erase(it_);
  }

  RunningOperationMark(const RunningOperationMark&) = delete;
  auto operator=(const RunningOperationMark&) -> RunningOperationMark& = delete;

 private:
  int channel_;
  std::thread::id thread_;
  std::multimap<int, std::thread::id>::iterator it_;
};

[[maybe_unused]] auto RunningThreadsOf(int channel)
    -> std::vector<std::thread::id> {
  std::lock_guard<std::mutex> lock(g_gpg_cancel_mutex);
  std::vector<std::thread::id> threads;
  const auto [begin, end] = g_gpg_running_threads.equal_range(channel);
  for (auto it = begin; it != end; ++it) threads.push_back(it->second);
  return threads;
}

/// The context already built on @p channel, or null. Unlike GetInstance() it
/// never builds one: an empty stand-in built for a channel nobody serves would
/// be reclaimed again and report the wrong engine.
[[maybe_unused]] auto ExistingContextOf(int channel) -> OpenPGPContext* {
  const auto& type = typeid(OpenPGPContext);
  std::lock_guard<std::mutex> guard(GetGlobalFunctionObjectTypeLock(type));
  return static_cast<OpenPGPContext*>(GetChannelObjectInstance(type, channel));
}

/// Whether @p channel runs GnuPG, without building a context for it.
[[maybe_unused]] auto IsGnuPGChannel(int channel) -> bool {
  const auto info = LookupChannelHandle(channel);
  if (!info.backend_type.isEmpty()) return info.backend_type == "gnupg";
  auto* ctx = ExistingContextOf(channel);
  return ctx != nullptr && ctx->Engine() == OpenPGPEngine::kGNUPG;
}

/// Admit work on @p channel: a lease when the handle is live, a refusal when it
/// names a database that is gone or never opened. A handle nothing ever
/// registered -- a context a test built by hand -- runs as it always did.
auto AdmitChannel(int channel, std::optional<EngineLease>* lease) -> bool {
  EngineAccessError why{};
  *lease = TryAcquireEngineLease(channel, &why, true);
  if (lease->has_value()) return true;
  if (why == EngineAccessError::kUNKNOWN) return true;

  LOG_W() << "refusing an operation on channel" << channel
          << (why == EngineAccessError::kRETIRED
                  ? "which belongs to a replaced key database runtime"
                  : "whose key database failed to open");
  return false;
}

/// The lane of the innermost ScopedGpgOperaLane on this thread.
thread_local int g_gpg_opera_lane = 0;

/// Whether an operation on @p channel may run on the calling lane thread. A
/// GnuPG channel needs gpgme contexts no other thread uses; rPGP keeps no
/// per-thread engine state that could be shared.
auto LaneMayRun(int channel) -> bool {
#if GF_ENGINE_GNUPG
  auto* gpg_ctx = dynamic_cast<GpgContext*>(ExistingContextOf(channel));
  if (gpg_ctx != nullptr && !gpg_ctx->HasOwnThreadContexts()) {
    LOG_W() << "refusing an operation on channel" << channel
            << "on a gpg lane without gpgme contexts of its own";
    return false;
  }
#else
  (void)channel;
#endif
  return true;
}

/// One more run of @p operation in the register table's usage figures.
void CountOperation(const QString& operation, const GFError& err) {
  if (operation.isEmpty()) return;
  Module::IncrementRTValue(Module::kGRTCoreNamespace,
                           Module::GRTOperationStatKey(operation, "run"));
  if (!err.Ok()) {
    Module::IncrementRTValue(Module::kGRTCoreNamespace,
                             Module::GRTOperationStatKey(operation, "failed"));
  }
}
}  // namespace

ScopedGpgOperaLane::ScopedGpgOperaLane(int lane) : previous_(g_gpg_opera_lane) {
  g_gpg_opera_lane = lane;
}

ScopedGpgOperaLane::~ScopedGpgOperaLane() { g_gpg_opera_lane = previous_; }

auto ScopedGpgOperaLane::Current() -> int { return g_gpg_opera_lane; }

auto RunGpgOperaAsync(int channel, const GpgOperaRunnable& runnable,
                      const GFOperationCallback& callback,
                      const QString& operation,
                      const QList<EngineSupportIf>& support_ifs)
    -> Thread::Task::TaskHandler {
  // Held by both closures below, so the context and everything on its channel
  // outlive the runnable and the callback even if the key database is replaced
  // meanwhile. Released when the task is destroyed, after the callback.
  std::optional<EngineLease> lease;
  if (!AdmitChannel(channel, &lease)) {
    callback(EngineErrorOf(channel, GFErrorCode::kNOT_OPERATIONAL),
             TransferParams());
    return Thread::Task::TaskHandler(nullptr);
  }

  if (!GpgContextSupportIf(channel, support_ifs)) {
    LOG_W() << "operation: " << operation << "is not supported.";
    callback(EngineErrorOf(channel, GFErrorCode::kNOT_SUPPORTED),
             TransferParams());
    return Thread::Task::TaskHandler(nullptr);
  }

  const int lane = ScopedGpgOperaLane::Current();
  auto handler =
      Thread::TaskRunnerGetter::GetInstance()
          .GetGpgLaneRunner(lane)
          ->RegisterTask(
              operation,
              [=](const DataObjectPtr& data_object) -> int {
                (void)lease;
                auto custom_data_object = TransferParams();
                // Marked before the check, so a cancel landing between the
                // two still reaches this operation.
                const RunningOperationMark running(channel);
                // Skip operations that are still queued when a cancel has been
                // requested (e.g. remaining files in a batch after the user
                // cancels the one in progress).
                if (IsChannelCancelled(channel)) {
                  data_object->Swap(
                      {EngineErrorOf(channel, GFErrorCode::kCANCELED),
                       custom_data_object});
                  return 0;
                }
                // Lane 0 is the one thread such work always ran on.
                if (lane != 0 && !LaneMayRun(channel)) {
                  data_object->Swap(
                      {EngineErrorOf(channel, GFErrorCode::kNOT_OPERATIONAL),
                       custom_data_object});
                  return 0;
                }
                auto err = runnable(custom_data_object);
                CountOperation(operation, err);
                data_object->Swap({err, custom_data_object});
                return 0;
              },
              [=](int rtn, const DataObjectPtr& data_object) {
                (void)lease;
                // A runnable that threw never filled the object in.
                if (rtn != 0) {
                  callback(GFError::Application(GFErrorCode::kABORTED),
                           TransferParams());
                } else {
                  callback(ExtractParams<GFError>(data_object, 0),
                           ExtractParams<DataObjectPtr>(data_object, 1));
                }
              },
              TransferParams());
  handler.Start();
  return handler;
}

auto RunGpgOperaSync(int channel, const GpgOperaRunnable& runnable,
                     const QString& operation,
                     const QList<EngineSupportIf>& support_ifs)
    -> std::tuple<GFError, DataObjectPtr> {
  std::optional<EngineLease> lease;
  if (!AdmitChannel(channel, &lease)) {
    return {EngineErrorOf(channel, GFErrorCode::kNOT_OPERATIONAL),
            TransferParams()};
  }

  if (!GpgContextSupportIf(channel, support_ifs)) {
    LOG_W() << "operation: " << operation << "is not supported.";
    return {EngineErrorOf(channel, GFErrorCode::kNOT_SUPPORTED),
            TransferParams()};
  }

  auto data_object = TransferParams();
  GFError err;
  {
    // Reachable by a cancel on the channel too: a batch may run its work this
    // way on a worker of its own.
    const RunningOperationMark running(channel);
    err = runnable(data_object);
  }
  CountOperation(operation, err);
  return {err, data_object};
}

auto RunOperaAsync(const OperaRunnable& runnable,
                   const OperationCallback& callback, const QString& operation)
    -> Thread::Task::TaskHandler {
  auto handler =
      Thread::TaskRunnerGetter::GetInstance()
          .GetTaskRunner(Thread::TaskRunnerGetter::kTaskRunnerType_Default)
          ->RegisterTask(
              operation,
              [=](const DataObjectPtr& data_object) -> int {
                auto custom_data_object = TransferParams();
                auto err = runnable(custom_data_object);

                data_object->Swap({err, custom_data_object});
                return 0;
              },
              [=](int rtn, const DataObjectPtr& data_object) {
                // A runnable that threw never filled the object in.
                if (rtn != 0) {
                  callback(-1, TransferParams());
                } else {
                  callback(ExtractParams<GFOperaStatus>(data_object, 0),
                           ExtractParams<DataObjectPtr>(data_object, 1));
                }
              },
              TransferParams());
  handler.Start();
  return handler;
}

void RequestCancelGpgOperation(int channel) {
  SetChannelCancelled(channel, true);

#ifdef HAS_RUST_SUPPORT
  // Abort an in-flight rPGP streaming operation on this channel at its next
  // chunk read.
  Rust::gfr_set_operation_cancelled(channel, true);
#endif

#if GF_ENGINE_GNUPG
  // Abort the in-flight GnuPG (gpgme) operations running on this channel, on
  // the threads running one only. Only GnuPG channels use a
  // GpgContext; for rPGP channels the cast yields nullptr and the Rust cancel
  // flag above already covers cancellation. A channel without a context has
  // nothing running, and none is built for it here.
  if (auto* gpg_ctx = dynamic_cast<GpgContext*>(ExistingContextOf(channel))) {
    for (const auto& thread : RunningThreadsOf(channel)) {
      gpg_ctx->CancelOperationOnThread(thread);
    }
  }
#endif
}

auto RequestCancelGpgBatch(int channel) -> bool {
  {
    std::lock_guard<std::mutex> lock(g_gpg_cancel_mutex);
    if (g_gpg_cancel_scope_depth.count(channel) == 0) return false;
  }
  RequestCancelGpgOperation(channel);
  return true;
}

void ResetGpgOperationCancelState(int channel) {
  SetChannelCancelled(channel, false);
#ifdef HAS_RUST_SUPPORT
  Rust::gfr_set_operation_cancelled(channel, false);
#endif
}

auto IsGpgOperationCancelRequested(int channel) -> bool {
  return IsChannelCancelled(channel);
}

GpgOperationCancelScope::GpgOperationCancelScope(int channel)
    : channel_(channel) {
  if (channel_ < 0) return;
  bool outermost = false;
  {
    std::lock_guard<std::mutex> lock(g_gpg_cancel_mutex);
    outermost = g_gpg_cancel_scope_depth[channel_]++ == 0;
  }
  if (outermost) ResetGpgOperationCancelState(channel_);
}

GpgOperationCancelScope::~GpgOperationCancelScope() {
  if (channel_ < 0) return;
  bool outermost = false;
  {
    std::lock_guard<std::mutex> lock(g_gpg_cancel_mutex);
    auto it = g_gpg_cancel_scope_depth.find(channel_);
    if (it != g_gpg_cancel_scope_depth.end() && --it->second <= 0) {
      g_gpg_cancel_scope_depth.erase(it);
      outermost = true;
    }
  }
  if (outermost) ResetGpgOperationCancelState(channel_);
}

auto EngineErrorOf(int channel, GFErrorCode code) -> GFError {
#if GF_ENGINE_GNUPG
  if (IsGnuPGChannel(channel)) {
    return FromGpgError(ToGpgError(GFError::Application(code)));
  }
#else
  Q_UNUSED(channel);
#endif
  return {code, GFErrorOrigin::kRPGP, 0};
}

}  // namespace GpgFrontend