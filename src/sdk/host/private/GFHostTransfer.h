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

#include <QString>
#include <optional>

#include "GFSDKTypes.h"
#include "core/model/GFBuffer.h"
#include "private/GFHostAttribution.h"
#include "private/GFHostContext.h"

/**
 * @file GFHostTransfer.h
 * @brief Moving buffer handles between modules without copying them.
 *
 * A buffer handle belongs to one module: presented by another, it is refused.
 * When a command's payload goes from module A to module B, the bytes must
 * change owner, and copying them would leave a second plaintext behind. So
 * the handle is TAKEN from A -- which only A can do -- and a new one wrapping
 * the SAME storage is issued to B. GFBuffer shares its storage, so nothing is
 * duplicated and the one copy is still wiped when the last owner lets go.
 */
namespace gf_sdk_internal {

/// Take @p buf from the calling module. Refused (nullopt) for a handle that
/// is stale or belongs to another module; the handle is gone on success.
auto TakeBufferForTransfer(GFBufferRef buf, const char* what)
    -> std::optional<GpgFrontend::GFBuffer>;

/// TakeBufferForTransfer(), where NULL -- nothing handed over -- is nullopt.
inline auto TakeIfGiven(GFBufferRef buf, const char* what)
    -> std::optional<GpgFrontend::GFBuffer> {
  if (buf == nullptr) return std::nullopt;
  return TakeBufferForTransfer(buf, what);
}

/**
 * @brief Attribute this thread to @p ctx's module for a take made BEFORE the
 *        gate.
 *
 * A transferred buffer is taken whatever happens next, so a refusal does not
 * leak it -- which means before the gate, and the gate is what attributes a
 * call. Unattributed, the registry checks no owner, and a module could hand
 * over another module's handle and have it taken. A context that names no
 * module (never minted) engages nothing, and nothing may be taken under it.
 * Nor does a revoked one: a reload mints the same module id again, and a
 * thread left over from the old load would take the new load's handles.
 */
class ScopedTransferOwner {
 public:
  explicit ScopedTransferOwner(GFHostContextRef ctx)
      : owner_(ContextLiveModuleId(ctx).toUtf8()) {
    if (!owner_.isEmpty()) previous_ = GFSdkEnterModule(owner_.constData());
  }

  ~ScopedTransferOwner() {
    if (!owner_.isEmpty()) GFSdkLeaveModule(previous_);
  }

  ScopedTransferOwner(const ScopedTransferOwner&) = delete;
  auto operator=(const ScopedTransferOwner&) -> ScopedTransferOwner& = delete;

  [[nodiscard]] auto Engaged() const -> bool { return !owner_.isEmpty(); }

 private:
  QByteArray owner_;
  const char* previous_ = nullptr;
};

/// TakeIfGiven(), checked against @p ctx's module; see ScopedTransferOwner.
inline auto TakeIfGivenFrom(GFHostContextRef ctx, GFBufferRef buf,
                            const char* what)
    -> std::optional<GpgFrontend::GFBuffer> {
  if (buf == nullptr) return std::nullopt;
  const ScopedTransferOwner owner(ctx);
  if (!owner.Engaged()) return std::nullopt;
  return TakeBufferForTransfer(buf, what);
}

/// A new handle owned by @p module_id, sharing @p buffer's storage.
auto NewBufferFor(GpgFrontend::GFBuffer buffer, const QString& module_id,
                  const char* origin) -> GFBufferRef;

/// The bytes behind a handle the calling module may read, shared.
auto ReadBuffer(GFBufferView buf, const char* what)
    -> std::optional<GpgFrontend::GFBuffer>;

/// Borrowed bytes, as a handle @p module_id may read for one call. The
/// handle is released when this goes out of scope.
struct LentBuffer {
  LentBuffer(GpgFrontend::GFBuffer bytes, const QString& module_id,
             const char* origin);
  ~LentBuffer();
  LentBuffer(const LentBuffer&) = delete;
  auto operator=(const LentBuffer&) -> LentBuffer& = delete;
  GFBufferRef ref;
};

}  // namespace gf_sdk_internal
