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

#include "core/typedef/GFTypedef.h"

namespace GpgFrontend {

/**
 * @brief A certification on a user ID, as listed with its key.
 *
 * A plain value: it copies the engine's record and never refers back to the
 * key it was listed with.
 */
class GF_CORE_EXPORT GpgKeySignature {
 public:
  /// Whether this is a revocation of an earlier certification.
  [[nodiscard]] auto IsRevoked() const -> bool;

  /// Whether the certification has expired.
  [[nodiscard]] auto IsExpired() const -> bool;

  /// Whether the engine found the certification invalid.
  [[nodiscard]] auto IsInvalid() const -> bool;

  /// Whether the certification may be exported (not a local one).
  [[nodiscard]] auto IsExportable() const -> bool;

  /// The engine's verdict on the certification; empty (success) when good.
  [[nodiscard]] auto GetStatus() const -> GFError;

  /// The certifying key's ID.
  [[nodiscard]] auto GetKeyID() const -> QString;

  /// The certifying key's fingerprint; empty when the engine cannot tell it.
  [[nodiscard]] auto GetFingerprint() const -> QString;

  /// Sets GetFingerprint(), for a listing that learns it from the signer's
  /// key rather than from the engine's record.
  void SetFingerprint(const QString &fingerprint);

  /// Marks the certification withdrawn, for a listing that finds the
  /// signer's later revocation of it.
  void SetRevoked(bool revoked);

  /// The certifying key's public key algorithm, as the engine names it.
  [[nodiscard]] auto GetPubkeyAlgo() const -> QString;

  /// When the certification was made.
  [[nodiscard]] auto GetCreateTime() const -> QDateTime;

  /// When the certification expires; an invalid QDateTime when it never does.
  [[nodiscard]] auto GetExpireTime() const -> QDateTime;

  /// The certifying key's main user ID, when the engine knows it.
  [[nodiscard]] auto GetUID() const -> QString;

  /// The name part of GetUID().
  [[nodiscard]] auto GetName() const -> QString;

  /// The email part of GetUID().
  [[nodiscard]] auto GetEmail() const -> QString;

  /// The comment part of GetUID().
  [[nodiscard]] auto GetComment() const -> QString;

  GpgKeySignature();

  ~GpgKeySignature();

  explicit GpgKeySignature(GFKeySignature sig);

  GpgKeySignature(const GpgKeySignature &);

  auto operator=(const GpgKeySignature &) -> GpgKeySignature &;

 private:
  GFKeySignature sig_;
};

}  // namespace GpgFrontend
