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
 * @param fpr the fingerprint the engine asks for (NUL-terminated UTF-8)
 * @param user_data the GFKeyDatabase the engine was given
 * @return a NUL-terminated copy of the key block in secure memory
 * (SMASecMalloc), which the engine owns and frees with gfc_secure_free_cstr;
 * nullptr when the key is not there or memory runs out.
 */
auto FetchPublicKeyCallback(const char* fpr, void* user_data) noexcept -> char*;

/**
 * @brief Hand the engine the secret key block of @p fpr from the key database.
 *
 * The all-zero key ID of a hidden recipient answers with every secret key
 * that can decrypt, merged into one armored block.
 *
 * @param fpr the fingerprint or key ID the engine asks for
 * @param user_data the GFKeyDatabase the engine was given
 * @return a NUL-terminated copy in secure memory (SMASecMalloc), which the
 * engine owns and frees with gfc_secure_free_cstr; nullptr when there is none.
 */
auto FetchSecretKeyCallback(const char* fpr, void* user_data) noexcept -> char*;

/**
 * @brief Get a passphrase for the engine: a symmetric passphrase given up
 * front, then the thread's ScopedPassphraseSource (which never prompts), then
 * the channel's PasswordFetcher, then the user through PassphraseService.
 *
 * @param channel the key database channel asking
 * @param state what the passphrase is for (key, retry, new passphrase)
 * @param out_pwd set to the passphrase bytes in secure memory (SMASecMalloc),
 * not NUL-terminated; the engine owns them and frees them with
 * gfc_secure_free_buffer(ptr, len). Set to nullptr when there is none.
 * @param out_status Provided, Cancelled (the user declined), Empty (an empty
 * new passphrase was given on purpose) or Failed (anything else)
 * @return the passphrase length in bytes, 0 when none was handed out
 */
auto FetchPasswordCallback(int channel, Rust::GfrPassphraseState state,
                           uint8_t** out_pwd,
                           Rust::GfrPasswordFetchStatus* out_status,
                           void* /*user_data*/) noexcept -> int;
}

}  // namespace GpgFrontend
