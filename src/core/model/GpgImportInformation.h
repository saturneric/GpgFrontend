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

#include <gpgme.h>

#include "core/typedef/GpgErrorTypedef.h"

namespace GpgFrontend {

/**
 * @brief
 *
 */
class GF_CORE_EXPORT GpgImportInformation {
 public:
  /**
   * @brief
   *
   */
  class GpgImportedKey {
   public:
    QString fpr;  ///<
    /// GnuPG's import status bits: 1 new key, 2 new user ID, 4 new
    /// signature, 8 new subkey, 16 secret key; 0 means unchanged.
    int import_status = 0;
    /// Why this key was not imported; success when it was (or the engine
    /// does not report per-key errors).
    GpgError error = GPG_ERR_NO_ERROR;
  };

  using GpgImportedKeyList = std::list<GpgImportedKey>;  ///<

  /**
   * @brief Construct a new Gpg Import Information object
   *
   */
  GpgImportInformation();

  /**
   * @brief Construct a new Gpg Import Information object
   *
   * @param result
   */
  explicit GpgImportInformation(gpgme_import_result_t result);

  int considered = 0;        ///<
  int no_user_id = 0;        ///<
  int imported = 0;          ///<
  int imported_rsa = 0;      ///<
  int unchanged = 0;         ///<
  int new_user_ids = 0;      ///<
  int new_sub_keys = 0;      ///<
  int new_signatures = 0;    ///<
  int new_revocations = 0;   ///<
  int secret_read = 0;       ///<
  int secret_imported = 0;   ///<
  int secret_unchanged = 0;  ///<
  /// Keys that carried more self-claimed signatures than the engine checks
  /// (rPGP); the unchecked ones were not stored.
  int check_limit_reached = 0;
  int not_imported = 0;      ///<

  GpgImportedKeyList imported_keys;  ///<
};
}  // namespace GpgFrontend