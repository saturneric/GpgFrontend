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

#include <cstddef>
#include <type_traits>

#include "GFSDKContext.h"

/**
 * @file GFSdkInternal.h
 * @brief The shape every public SDK function has, and nothing else.
 *
 * ## Stateless, and what that costs
 *
 * There is no file-scope variable anywhere in this directory. No bound table,
 * no current module, no thread-local, not even a "have I already complained"
 * flag. Everything a call needs arrives in its @ref GFSDKContext argument.
 *
 * The one visible consequence is that a capability denial is reported on
 * every call rather than once, because remembering would be state. A module
 * that ignores a denial inside a loop will say so in the log a great many
 * times. That is the right trade: a module is expected to ask once, at
 * activation, whether it holds what it needs, and the facade's Has() is there
 * for exactly that.
 *
 * ## Two failure shapes, deliberately distinguished
 *
 * A NULL group means the module was never granted this capability, and the
 * host never sees the call at all; that is what @ref GFSdkReportUnavailable
 * exists for. A refusal INSIDE a primitive means the host looked at the
 * context and said no, and the host logs that itself, with the reason it
 * knows and this layer does not: whether the module was torn down or simply
 * never had the grant.
 */

namespace gf_sdk_api {

/**
 * @brief Report that @p entry_point needs a group this module does not have.
 *
 * Written through the host's log group, which is always granted, so a denial
 * is visible even for a module that holds nothing else. Silent when there is
 * no usable context at all, because there is then nowhere to write to.
 */
void GFSdkReportUnavailable(const GFSDKContext* ctx, const char* group,
                            const char* entry_point);

/**
 * @brief NULL in a pointer out-parameter, before anything can refuse.
 *
 * A refusal -- here, for a group the module lacks, or at the host's gate --
 * used to return with the out-parameter untouched, so a caller that released
 * whatever it got back released its own uninitialised stack.
 */
template <typename T>
inline void ClearOut(T** out) {
  if (out != nullptr) *out = nullptr;
}

/**
 * @brief Zero in a scalar out-parameter (an id, a count, a set of bits),
 *        before anything can refuse.
 *
 * The host zeroes these first too, so a caller sees the same value whichever
 * side refused.
 */
template <typename T>
inline void ZeroOut(T* out) {
  static_assert(std::is_arithmetic_v<T>, "use ClearOut for a pointer");
  if (out != nullptr) *out = T{};
}

}  // namespace gf_sdk_api

/**
 * @brief Whether @p ctx carries capability group @p member, asked without a
 * word: for a function whose answer to a missing group is an ordinary "no".
 * The same check GF_SDK_REQUIRE makes.
 */
#define GF_SDK_HAS(ctx, member)                  \
  ((ctx) != nullptr && (ctx)->host != nullptr && \
   GF_SDK_GROUP_HAS((ctx)->host, member))

/**
 * @brief Open a public SDK function that needs capability group @p member.
 *
 * Declares `g` as the group and `hctx` as the authorization token, read from
 * the same table `g` came from, so the two cannot be a mismatched pair.
 *
 * The table's own `struct_size` is checked before @p member is read, so a
 * group appended to GFHostApi after the host was built reports "unavailable"
 * instead of being read from past the end of an older host's table.
 */
#define GF_SDK_REQUIRE(ctx, member, name, failure)                \
  if ((ctx) == nullptr || (ctx)->host == nullptr ||               \
      !GF_SDK_GROUP_HAS((ctx)->host, member)) {                   \
    ::gf_sdk_api::GFSdkReportUnavailable((ctx), #member, (name)); \
    return failure;                                               \
  }                                                               \
  const auto* g = (ctx)->host->member;                            \
  auto* hctx = (ctx)->host->context

/**
 * @brief Whether group @p g is long enough to contain member @p field.
 *
 * Group structs only grow by appending, and each begins with the
 * `struct_size` the HOST compiled it with. A member appended after a group
 * first shipped must be checked by its wrapper before calling, because an
 * older host's table simply ends before it.
 *
 *   GF_SDK_REQUIRE(ctx, app, "GFAppNewThing", -1);
 *   if (!GF_SDK_GROUP_HAS(g, new_thing)) return -1;
 */
#define GF_SDK_GROUP_HAS(g, field)                                             \
  ((g)->struct_size >=                                                         \
       offsetof(std::remove_cv_t<std::remove_pointer_t<decltype(g)>>, field) + \
           sizeof((g)->field) &&                                               \
   (g)->field != nullptr)

/// The void-returning form.
#define GF_SDK_REQUIRE_VOID(ctx, member, name)                    \
  if ((ctx) == nullptr || (ctx)->host == nullptr ||               \
      !GF_SDK_GROUP_HAS((ctx)->host, member)) {                   \
    ::gf_sdk_api::GFSdkReportUnavailable((ctx), #member, (name)); \
    return;                                                       \
  }                                                               \
  const auto* g = (ctx)->host->member;                            \
  auto* hctx = (ctx)->host->context
