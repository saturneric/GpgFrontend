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

#include "core/model/GpgRecipient.h"
#include "core/typedef/GpgTypedef.h"

namespace GpgFrontend {

class GF_CORE_EXPORT GpgDecryptResult {
 public:
  [[nodiscard]] auto IsGood() const -> bool;

  [[nodiscard]] auto Recipients() const -> QList<GpgRecipient>;

  [[nodiscard]] auto UnsupportedAlgorithm() const -> QString;

  [[nodiscard]] auto Filename() const -> QString;

  [[nodiscard]] auto MIME() const -> bool;

  [[nodiscard]] auto MessageIntegrityProtected() const -> bool;

  [[nodiscard]] auto SymmetricEncryptionAlgorithm() const -> QString;

  /**
   * @brief Why the payload's cipher deserves a warning: deprecated (RFC 9580
   * §9.3) or not among the decrypting key's preferences (§12.2). Empty when
   * there is none, and always for gpgme results.
   */
  [[nodiscard]] auto CipherWarning() const -> QString;

  /// Engine-specific, human-readable failure detail (rPGP only). Empty for the
  /// GnuPG engine, where `gpgme_strerror` already provides the description.
  [[nodiscard]] auto ErrorDetail() const -> QString;

  explicit GpgDecryptResult(const GFDecryptResult&);

  GpgDecryptResult();

  virtual ~GpgDecryptResult();

 private:
  QSharedPointer<struct GFDecryptResult> gf_result_ref_ = nullptr;        ///<
};

}  // namespace GpgFrontend