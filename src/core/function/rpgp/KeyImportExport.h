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

#include "core/function/openpgp/OpenPGPContext.h"
#include "core/model/GpgImportInformation.h"
#include "core/typedef/GpgTypedef.h"

namespace GpgFrontend {

/**
 * @brief Import the keys in @p in_buffer into the context's key database,
 * merging each with a stored key of the same fingerprint. A buffer that holds
 * no key but a revocation certificate is imported as one
 * (ImportRevCertRpgpImpl()).
 *
 * @param ctx the context of the key database to import into
 * @param in_buffer an armored or binary key block
 * @return what was imported, or a null pointer when the buffer is empty, holds
 * nothing that can be read or the context has no key database
 */
auto ImportKeyRpgpImpl(OpenPGPContext& ctx, const GFBuffer& in_buffer)
    -> QSharedPointer<GpgImportInformation>;

/**
 * @brief Export the secret subkeys @p subkey_fprs of one key with its primary
 * written as a GnuPG stub, as `gpg --export-secret-subkeys FPR!...` does. v4
 * keys only.
 *
 * @param ctx
 * @param subkey_fprs subkey fingerprints of one key
 * @param ascii if true, produce ASCII-armored output
 * @return std::tuple<GFError, GFBuffer>
 */
auto ExportSubkeysRpgpImpl(OpenPGPContext& ctx, const QStringList& subkey_fprs,
                           bool ascii) -> std::tuple<GFError, GFBuffer>;

/**
 * @brief Export @p keys as one key block.
 *
 * @param ctx the context of the key database the keys are in
 * @param keys the keys to export
 * @param secret export the secret keys instead of the public ones
 * @param ascii write ASCII armor instead of binary
 * @param shortest leave third-party certifications out (minimal export)
 * @param ssh_mode SSH format; this engine cannot write it and answers
 * kNOT_SUPPORTED
 * @return the error (Ok() on success) and the exported bytes
 */
auto ExportKeysRpgpImpl(OpenPGPContext& ctx, const GpgAbstractKeyPtrList& keys,
                        bool secret, bool ascii, bool shortest, bool ssh_mode)
    -> std::tuple<GFError, GFBuffer>;

/**
 * @brief ExportKeysRpgpImpl() for the operation runner: the exported bytes go
 * into @p data_object as one GFBuffer.
 *
 * @return the export's error; Ok() on success
 */
auto ExportKeysAsyncRpgpImpl(OpenPGPContext& ctx,
                             const GpgAbstractKeyPtrList& keys, bool secret,
                             bool ascii, bool shortest, bool ssh_mode,
                             const DataObjectPtr& data_object) -> GFError;

/**
 * @brief Export the public keys of @p keys and, when @p secret is set, their
 * secret keys after them, as one buffer in @p data_object.
 *
 * @param ctx the context of the key database the keys are in
 * @param keys the keys to export; an empty list answers kCANCELED
 * @param secret append the secret keys
 * @param ascii write ASCII armor instead of binary
 * @param data_object receives the exported bytes as one GFBuffer
 * @return the first error; Ok() on success
 */
auto ExportAllKeysRpgpImpl(OpenPGPContext& ctx,
                           const GpgAbstractKeyPtrList& keys, bool secret,
                           bool ascii, const DataObjectPtr& data_object)
    -> GFError;

/**
 * @brief Apply a key revocation certificate to the key it revokes, which
 * must already be in the context's key database.
 *
 * @param ctx the context of the key database
 * @param in_buffer the certificate, armored or binary
 * @return what was imported, or a null pointer when the certificate cannot
 * be read or its key is not here
 */
auto ImportRevCertRpgpImpl(OpenPGPContext& ctx, const GFBuffer& in_buffer)
    -> QSharedPointer<GpgImportInformation>;
}  // namespace GpgFrontend