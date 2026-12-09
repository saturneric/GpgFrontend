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
#include "core/model/GpgAbstractKey.h"
#include "core/model/KeyDatabaseInfo.h"
#include "core/typedef/GpgTypedef.h"

// What a file is called before and after an operation, by its name.

namespace GpgFrontend {

/**
 * @brief Whether the entry looks like an OpenPGP message container.
 *
 * By its name alone, as every file list decides it: these are the files that
 * can be decrypted or verified inline. Shared by the desktop's file panel and
 * the phone's Files page, so both call the same file the same thing.
 *
 * @param info entry to inspect
 * @return true for .gpg, .pgp and .asc files
 */
auto GF_SHELL_EXPORT IsOpenPGPMessageFile(const QFileInfo& info) -> bool;

/**
 * @brief Whether the entry is any kind of OpenPGP output.
 *
 * Adds detached signatures to the message containers. Used to keep already
 * processed files out of the encrypt/sign side of the operation menu.
 *
 * @param info entry to inspect
 * @return true for .gpg, .pgp, .asc and .sig files
 */
auto GF_SHELL_EXPORT IsOpenPGPRelatedFile(const QFileInfo& info) -> bool;

/**
 * @brief Whether the entry is a detached OpenPGP signature.
 *
 * @param info entry to inspect
 * @return true for .sig files
 */
auto GF_SHELL_EXPORT IsOpenPGPSignatureFile(const QFileInfo& info) -> bool;

/**
 * @brief Whether the entry is named as an encrypted folder archive, as
 * encrypting a folder names one: .tar or .zip, then .gpg, .pgp or .asc.
 *
 * A name only: it says neither that the data is OpenPGP nor that what it
 * decrypts to is an archive.
 *
 * @param info entry to inspect
 */
auto GF_SHELL_EXPORT IsOpenPGPArchiveFile(const QFileInfo& info) -> bool;

/**
 * @brief Return the output file path with an extension appropriate for the
 * given operation.
 *
 * @param path input file path to derive the output path from
 * @param opera GPG operation type (encrypt, sign, etc.)
 * @param ascii true if ASCII-armored output is requested
 * @return output file path with the correct extension
 */
auto GF_SHELL_EXPORT SetExtensionOfOutputFile(const QString& path,
                                              GpgOperation opera, bool ascii)
    -> QString;

/**
 * @brief Return the output file path with an archive-operation extension.
 *
 * @param path input file path
 * @param opera GPG operation type
 * @param ascii true if ASCII-armored output is requested
 * @param archive_suffix the archive's own extension when encrypting, without
 * the dot: "tar" (the desktop's) or "zip" (the phone's, when chosen). A
 * folder already named with it does not get it twice.
 * @return output file path with the correct archive extension
 */
auto GF_SHELL_EXPORT SetExtensionOfOutputFileForArchive(
    const QString& path, GpgOperation opera, bool ascii,
    QStringView archive_suffix = u"tar") -> QString;

/**
 * @brief The @p n th name to try when @p name is taken: "a (2).txt".
 *
 * The number goes before the last extension, so the name still says what
 * kind of file it is. A folder, a name without a dot and a dot-file
 * (".htaccess") get it at the end: a leading dot is not an extension.
 *
 * @param name the name that is taken, without a directory
 * @param n the number, from 2
 * @param folder true for a folder, whose dots are never an extension
 * @return the numbered name
 */
auto GF_SHELL_EXPORT NumberedFileName(const QString& name, int n,
                                      bool folder = false) -> QString;

/**
 * @brief A key two paths share exactly when they name the same file.
 *
 * Symbolic links and relative parts resolved for a file that exists (relative
 * to the working directory); compared case-insensitively where the file
 * system usually is (Windows, macOS). A key is only compared, never opened.
 *
 * @param path the path, absolute or relative
 * @return the key, empty for an empty path
 */
auto GF_SHELL_EXPORT FileIdentityKey(const QString& path) -> QString;

}  // namespace GpgFrontend
