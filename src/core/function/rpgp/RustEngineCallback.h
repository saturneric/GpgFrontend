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

#include "core/GFCoreRust.h"

namespace GpgFrontend {

extern "C" {

/**
 * @brief Hand the engine the public key block of @p fpr from the key database.
 *
 * @param fpr
 * @param user_data
 * @return char*
 */
auto FetchPublicKeyCallback(const char* fpr, void* user_data) -> char*;

/**
 * @brief Hand the engine the secret key block of @p fpr from the key database.
 *
 * @param fpr
 * @param user_data
 * @return char*
 */
auto FetchSecretKeyCallback(const char* fpr, void* user_data) -> char*;

/**
 * @brief Get a passphrase for the engine: a symmetric passphrase given up
 * front, then the channel's PasswordFetcher, then the user through
 * PassphraseService.
 *
 * @param key_hint_fpr
 * @param user_data
 * @return char*
 */
auto FetchPasswordCallback(int channel, Rust::GfrPassphraseState state,
                           uint8_t** out_pwd,
                           Rust::GfrPasswordFetchStatus* out_status,
                           void* /*user_data*/) -> int;
}

}  // namespace GpgFrontend
