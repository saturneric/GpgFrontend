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

#include "GFShellExport.h"
#include "core/model/GpgKeyGenerateInfo.h"

namespace GpgFrontend {

// The names a key algorithm goes by: the generation tables' id for an
// engine's name, and the name shown to the user.

/**
 * @brief An existing key's algorithm, as a generation algorithm id.
 *
 * The engines name a key's algorithm in their own ways ("RSA3072" and
 * "RSA 3072", "ML-DSA-65_ED25519"); this is the id the generation tables use
 * for it ("rsa3072", "mldsa65").
 */
auto GF_SHELL_EXPORT NormalizeKeyAlgoId(const QString& engine_name) -> QString;

/**
 * @brief How an algorithm is called: "Ed25519", "RSA-4096", or both halves of
 * a hybrid, "ML-KEM-768 + X25519".
 */
auto GF_SHELL_EXPORT DescribeKeyAlgo(const KeyAlgo& algo, const KeyAlgo& sub)
    -> QString;

}  // namespace GpgFrontend
