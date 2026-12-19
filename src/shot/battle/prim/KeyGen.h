/**
 * Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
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

/**
 * @file KeyGen.h
 * @brief Generating a key pair through the Generate Key wizard.
 */

namespace GpgFrontend::Screenshot::Prim {

class Battle;

/// What a person enters in the wizard.
struct KeyGenSpec {
  QString name;
  QString email;
  /// Empty: the secret key is not protected.
  QString passphrase;
  /// Choose every algorithm on the Key Details page instead of a key type.
  bool expert = false;
  /// The key format to pick on the Key Details page (6 for v6), where the
  /// engine offers one; 0 keeps the default.
  int version = 0;
};

/**
 * @brief New Keypair, filled in page by page from @p spec, then Generate.
 *
 * The report names the key; it is listed, held in the database with its
 * secret part, can sign and encrypt, and is of the version asked for.
 */
auto GenerateKey(Battle& b, const KeyGenSpec& spec) -> bool;

}  // namespace GpgFrontend::Screenshot::Prim
