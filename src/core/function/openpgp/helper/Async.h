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

#include "core/function/openpgp/ChannelHandle.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/OpenPGPContext.h"
#include "core/function/openpgp/helper/Op.h"
#include "core/utils/AsyncUtils.h"

namespace GpgFrontend {

/**
 * @brief A check an operation makes before any engine is asked, the same for
 * every engine: a recipient that may not be encrypted to, text a signature
 * does not cover.
 *
 * Returns OK to go on. Anything else is the operation's result: the engine is
 * not called, and the guard has filled the data object the way the operation
 * fills it.
 */
using OpGuard = std::function<GFError(const DataObjectPtr&)>;

/**
 * @brief The runnable of an OpTraits<OpTag> operation: @p guard first, when
 * given, then the engine's implementation.
 */
template <typename OpTag, typename... Args>
auto GuardedRegisteredRunnable(OpenPGPContext& ctx, OpGuard guard,
                               Args&&... args) -> GpgOperaRunnable {
  auto stored_args =
      std::make_tuple(std::decay_t<Args>(std::forward<Args>(args))...);

  return [ctx_ptr = &ctx, guard = std::move(guard),
          stored_args = std::move(stored_args)](
             const DataObjectPtr& data_object) -> GFError {
    if (guard) {
      if (auto err = guard(data_object); !err.Ok()) return err;
    }
    return std::apply(
        [&](auto&&... unpacked) {
          return OpTraits<OpTag>::Call(*ctx_ptr, unpacked..., data_object);
        },
        stored_args);
  };
}

/**
 * @brief RunRegisteredAsync() with a check every engine shares in front of
 * the engine; see OpGuard. The guard runs on the GPG task runner, where the
 * operation would have run.
 */
template <typename OpTag, typename... Args>
void RunGuardedAsync(OpenPGPContext& ctx, const GFOperationCallback& cb,
                     OpGuard guard, Args&&... args) {
  RunGpgOperaAsync(ctx.GetChannel(),
                   GuardedRegisteredRunnable<OpTag>(
                       ctx, std::move(guard), std::forward<Args>(args)...),
                   cb, OpTraits<OpTag>::kOpName, OpTraits<OpTag>::Versions());
}

/**
 * @brief RunRegisteredSync() with a check every engine shares in front of the
 * engine; see OpGuard.
 */
template <typename OpTag, typename... Args>
auto RunGuardedSync(OpenPGPContext& ctx, OpGuard guard, Args&&... args)
    -> std::tuple<GFError, DataObjectPtr> {
  return RunGpgOperaSync(
      ctx.GetChannel(),
      GuardedRegisteredRunnable<OpTag>(ctx, std::move(guard),
                                       std::forward<Args>(args)...),
      OpTraits<OpTag>::kOpName, OpTraits<OpTag>::Versions());
}

/**
 * @brief RunGuardedAsync() for an operation that adds, edits or makes keys:
 * the channel's key cache is marked stale once the engine is done
 * (MarkingKeysStale()), before @p cb runs.
 */
template <typename OpTag, typename... Args>
void RunKeyChangingAsync(OpenPGPContext& ctx, const GFOperationCallback& cb,
                         OpGuard guard, Args&&... args) {
  RunGpgOperaAsync(
      ctx.GetChannel(),
      MarkingKeysStale(ctx.GetChannel(),
                       GuardedRegisteredRunnable<OpTag>(
                           ctx, std::move(guard), std::forward<Args>(args)...)),
      cb, OpTraits<OpTag>::kOpName, OpTraits<OpTag>::Versions());
}

/**
 * @brief RunGuardedSync() for an operation that adds, edits or makes keys;
 * see RunKeyChangingAsync().
 */
template <typename OpTag, typename... Args>
auto RunKeyChangingSync(OpenPGPContext& ctx, OpGuard guard, Args&&... args)
    -> std::tuple<GFError, DataObjectPtr> {
  return RunGpgOperaSync(
      ctx.GetChannel(),
      MarkingKeysStale(ctx.GetChannel(),
                       GuardedRegisteredRunnable<OpTag>(
                           ctx, std::move(guard), std::forward<Args>(args)...)),
      OpTraits<OpTag>::kOpName, OpTraits<OpTag>::Versions());
}

/**
 * @brief Schedule an OpTraits<OpTag> operation on the GPG task runner and
 * invoke @p cb on completion.
 *
 * Checks engine/version support via OpTraits<OpTag>::Versions(), then posts the
 * operation to the GPG task runner. The callback is delivered to the calling
 * thread when done.
 *
 * @tparam OpTag operation tag whose OpTraits specialization provides Call() and
 * Versions()
 * @tparam Args  argument types forwarded to OpTraits<OpTag>::Call()
 * @param ctx  OpenPGP context to execute the operation on
 * @param cb   callback invoked on the calling thread with (GFError,
 * DataObjectPtr)
 * @param args arguments forwarded to the operation implementation
 */
template <typename OpTag, typename... Args>
void RunRegisteredAsync(OpenPGPContext& ctx, const GFOperationCallback& cb,
                        Args&&... args) {
  RunGuardedAsync<OpTag>(ctx, cb, OpGuard{}, std::forward<Args>(args)...);
}

/**
 * @brief Run an OpTraits<OpTag> operation synchronously on the calling thread.
 *
 * Checks engine/version support via OpTraits<OpTag>::Versions() and executes
 * the operation immediately without posting to a task runner.
 *
 * @tparam OpTag operation tag whose OpTraits specialization provides Call() and
 * Versions()
 * @tparam Args  argument types forwarded to OpTraits<OpTag>::Call()
 * @param ctx  OpenPGP context to execute the operation on
 * @param args arguments forwarded to the operation implementation
 * @return tuple of (GFError, DataObjectPtr) with the operation result
 */
template <typename OpTag, typename... Args>
auto RunRegisteredSync(OpenPGPContext& ctx, Args&&... args)
    -> std::tuple<GFError, DataObjectPtr> {
  return RunGuardedSync<OpTag>(ctx, OpGuard{}, std::forward<Args>(args)...);
}

/**
 * @brief Call OpTraits<OpTag>::Call() directly, forwarding all arguments.
 *
 * Invokes the operation synchronously, without any async dispatch. Call()
 * still checks support: on an engine that does not support the operation it
 * logs, asserts, answers any operation callback with kNOT_SUPPORTED and
 * returns the not-supported result.
 *
 * @tparam OpTag operation tag whose OpTraits specialization provides Call()
 * @tparam Args  argument types forwarded to OpTraits<OpTag>::Call()
 * @param ctx  OpenPGP context passed as the first argument to Call()
 * @param args remaining arguments forwarded to Call()
 * @return whatever OpTraits<OpTag>::Call() returns
 */
template <typename OpTag, typename... Args>
auto RunRegisteredForward(OpenPGPContext& ctx, Args&&... args) {
  // Held for the call: a synchronous operation can wait on the GUI thread (a
  // passphrase prompt runs a nested event loop), and a reload reclaiming this
  // channel from inside that loop would destroy the objects still on the
  // stack. Not a gate -- a channel that cannot be leased runs as before. A
  // retired handle refuses every new lease, also to work that already holds
  // one and is finishing on it, and a refusal could not be reported through
  // the many return types this forwards (some answer only via a callback).
  // Admission belongs to whoever starts the work, as RunGpgOperaAsync() does.
  const auto lease = TryAcquireEngineLease(ctx.GetChannel(), nullptr, true);
  auto stored_args =
      std::make_tuple(std::decay_t<Args>(std::forward<Args>(args))...);

  return std::apply(
      [&](auto&&... unpacked) {
        return OpTraits<OpTag>::Call(ctx, unpacked...);
      },
      stored_args);
}

/**
 * @brief RunRegisteredForward() for an operation that schedules itself and
 * answers @p cb (a directory or an archive), with a check every engine shares
 * in front of the engine; see OpGuard.
 *
 * The guard is asked here, on the calling thread, as the operation has not
 * been scheduled yet: it must be cheap. A refusal still reaches @p cb the way
 * the operation's result would, from the GPG task runner and under the
 * operation's name.
 */
template <typename OpTag, typename... Args>
void RunGuardedForward(OpenPGPContext& ctx, const GFOperationCallback& cb,
                       const OpGuard& guard, Args&&... args) {
  if (guard) {
    auto refusal = TransferParams();
    if (const auto err = guard(refusal); !err.Ok()) {
      RunGpgOperaAsync(
          ctx.GetChannel(),
          [refusal, err](const DataObjectPtr& data_object) -> GFError {
            data_object->Swap(*refusal);
            return err;
          },
          cb, OpTraits<OpTag>::kOpName, OpTraits<OpTag>::Versions());
      return;
    }
  }
  RunRegisteredForward<OpTag>(ctx, std::forward<Args>(args)..., cb);
}

/**
 * @brief Call OpTraits<OpTag>::RoutableCall() directly, forwarding all
 * arguments.
 *
 * Like RunRegisteredForward() but uses RoutableCall(), which only asserts that
 * an implementation exists for the engine — it does not check version support.
 * Use when you want to dispatch to any available implementation regardless of
 * version constraints.
 *
 * @tparam OpTag operation tag whose OpTraits specialization provides
 * RoutableCall()
 * @tparam Args  argument types forwarded to RoutableCall()
 * @param ctx  OpenPGP context passed as the first argument to RoutableCall()
 * @param args remaining arguments forwarded to RoutableCall()
 * @return whatever OpTraits<OpTag>::RoutableCall() returns
 */
template <typename OpTag, typename... Args>
auto RunRegisteredRoutableForward(OpenPGPContext& ctx, Args&&... args) {
  // See RunRegisteredForward().
  const auto lease = TryAcquireEngineLease(ctx.GetChannel(), nullptr, true);
  auto stored_args =
      std::make_tuple(std::decay_t<Args>(std::forward<Args>(args))...);

  return std::apply(
      [&](auto&&... unpacked) {
        return OpTraits<OpTag>::RoutableCall(ctx, unpacked...);
      },
      stored_args);
}

/**
 * @brief Call OpTraits<OpTag>::Call() dispatching by raw OpenPGPEngine enum.
 *
 * Used for operations whose implementation does not take an OpenPGPContext&
 * (defined with GF_DEF_OP_IMPL_TRAITS_RAW). The engine is passed directly
 * without a context object.
 *
 * @tparam OpTag operation tag whose OpTraits specialization provides a raw
 * Call()
 * @tparam Args  argument types forwarded to Call()
 * @param engine engine enum value used for dispatch
 * @param args   arguments forwarded to the selected implementation
 * @return whatever OpTraits<OpTag>::Call() returns
 */
template <typename OpTag, typename... Args>
auto RunRegisteredRawForward(OpenPGPEngine engine, Args&&... args) {
  auto stored_args =
      std::make_tuple(std::decay_t<Args>(std::forward<Args>(args))...);

  return std::apply(
      [&](auto&&... unpacked) {
        return OpTraits<OpTag>::Call(engine, unpacked...);
      },
      stored_args);
}

}  // namespace GpgFrontend
