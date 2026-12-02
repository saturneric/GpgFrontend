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

#include "GpgTOFUInfo.h"
#include "core/model/GpgKeySignature.h"
#include "core/typedef/GFTypedef.h"

namespace GpgFrontend {
/**
 * @brief A user ID of a key, as listed with it.
 *
 * A plain value: it copies the engine's record. Default-constructed, every
 * accessor reads as empty or false.
 */
class GF_CORE_EXPORT GpgUID {
 public:
  /// The name part.
  [[nodiscard]] auto GetName() const -> QString;

  /// The email part.
  [[nodiscard]] auto GetEmail() const -> QString;

  /// The comment part.
  [[nodiscard]] auto GetComment() const -> QString;

  /// The user ID as the engine listed it, else assembled from its parts.
  [[nodiscard]] auto GetUID() const -> QString;

  /// Whether the user ID has been revoked.
  [[nodiscard]] auto GetRevoked() const -> bool;

  /// Whether the engine found the user ID invalid.
  [[nodiscard]] auto GetInvalid() const -> bool;

  /// GnuPG's trust-on-first-use records for it; empty for other engines.
  [[nodiscard]] auto GetTofuInfos() const
      -> std::unique_ptr<QList<GpgTOFUInfo>>;

  /// Its certifications, when they were listed with the key.
  [[nodiscard]] auto GetSignatures() const
      -> std::unique_ptr<QList<GpgKeySignature>>;

  GpgUID();

  explicit GpgUID(const GFUserId &um_ref);

  GpgUID(const GpgUID &);

  auto operator=(const GpgUID &) -> GpgUID &;

 private:
  QSharedPointer<GFUserId> um_ref_;
};

}  // namespace GpgFrontend
