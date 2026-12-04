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

/**
 * @file KeyImportExportOpSupport.h
 * @brief Engine/version support tags for key import and export operations.
 *
 * Defines op tags for: ImportKey, ImportRevCert, ExportKeys,
 * ExportKeyAsOpenSSHFormat (GnuPG only), ExportKeysAsync, ExportAllKeys,
 * ExportSubkey (GnuPG only).
 */

#include "core/function/openpgp/helper/OpSupport.h"

namespace GpgFrontend {

GF_DEF_OP_SUPPORT_TRAITS(ImportKeyOpTag, "op_import_key",
                         {OpenPGPEngine::kGNUPG, "2.2.0"},
                         {OpenPGPEngine::kRPGP, "0.1.0"});

GF_DEF_OP_SUPPORT_TRAITS(ImportRevCertOpTag, "op_import_rev_cert",
                         {OpenPGPEngine::kGNUPG, "2.2.0"},
                         {OpenPGPEngine::kRPGP, "0.1.0"});

GF_DEF_OP_SUPPORT_TRAITS(ExportKeysOpTag, "op_export_key",
                         {OpenPGPEngine::kGNUPG, "2.2.0"},
                         {OpenPGPEngine::kRPGP, "0.1.0"});

GF_DEF_OP_SUPPORT_TRAITS(ExportKeyAsOpenSSHFormatOpTag, "op_export_as_ssh_key",
                         {OpenPGPEngine::kGNUPG, "2.2.0"});

GF_DEF_OP_SUPPORT_TRAITS(ExportKeysAsyncOpTag, "op_export_keys_async",
                         {OpenPGPEngine::kGNUPG, "2.2.0"},
                         {OpenPGPEngine::kRPGP, "0.1.0"});

GF_DEF_OP_SUPPORT_TRAITS(ExportAllKeysOpTag, "op_export_all_keys",
                         {OpenPGPEngine::kGNUPG, "2.2.0"},
                         {OpenPGPEngine::kRPGP, "0.1.0"});

GF_DEF_OP_SUPPORT_TRAITS(ExportSubkeyOpTag, "op_export_subkey",
                         {OpenPGPEngine::kGNUPG, "2.2.0"},
                         {OpenPGPEngine::kRPGP, "0.1.0"});

}  // namespace GpgFrontend