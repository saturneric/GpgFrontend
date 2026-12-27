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
#include "core/typedef/GpgTypedef.h"

namespace GpgFrontend::Shell {

/**
 * @brief The ways one key is exported to a file.
 */
// NOLINTNEXTLINE(performance-enum-size)
enum class KeyExportKind {
  kPublic,       ///< the public half, meant to be handed out
  kShortSecret,  ///< the private key, without all but the latest
                 ///< self-signatures
  kFullSecret,   ///< the private key with everything on it
};

/**
 * @brief What the engine is asked for, for one kind of export.
 */
struct GF_SHELL_EXPORT KeyExportOptions {
  bool secret = false;    ///< the private key material too
  bool ascii = true;      ///< armored text rather than binary
  bool shortest = false;  ///< drop all but the latest self-signatures
  QString type;           ///< the kind's name in the suggested file name
};

/**
 * @brief The engine options for @p kind.
 *
 * @param kind the kind of export
 * @return the options
 */
auto GF_SHELL_EXPORT KeyExportOptionsFor(KeyExportKind kind)
    -> KeyExportOptions;

/**
 * @brief Whether a private export of @p key holds a secret, or what its engine
 * takes for one.
 *
 * A smart card never gives a secret out. GnuPG writes a stub for it that
 * another GnuPG can use with the card; the rPGP engine refuses.
 */
auto GF_SHELL_EXPORT CanExportSecret(const GpgAbstractKey* key,
                                     OpenPGPEngine engine) -> bool;

/**
 * @brief Which filesystem's rules a suggested file name follows.
 */
// NOLINTNEXTLINE(performance-enum-size)
enum class FileNameStyle {
  kPosix,    ///< anything but a slash goes: "Name<email>(id)"
  kWindows,  ///< no <>:"/\|?*: "Name[email](id)"
  kAndroid,  ///< no brackets or parentheses either: "Name_email_id"
};

/// The style of the platform this was built for.
auto GF_SHELL_EXPORT NativeFileNameStyle() -> FileNameStyle;

/**
 * @brief One field of a suggested file name (a user ID's name or email, a
 * key id), stripped of what @p style's filesystem will not take in a name;
 * spaces become underscores.
 *
 * A user ID may legitimately hold a slash or a colon, and put straight into
 * a template it made a name the save dialog refused.
 *
 * @param field the text
 * @param style the filesystem's rules
 * @return QString, trimmed; empty when nothing usable is left
 */
auto GF_SHELL_EXPORT SanitiseFileNameField(
    const QString& field, FileNameStyle style = NativeFileNameStyle())
    -> QString;

/**
 * @brief Build the default filename offered when saving an exported key, on
 * the desktop and the phone alike.
 *
 * Pure so the platform template and the sanitising can be pinned down without
 * touching gpg or a file dialog.
 *
 * @param name key owner's name
 * @param email key owner's email address
 * @param id key id
 * @param type suffix distinguishing what was exported (KeyExportOptions'
 *        type: "pub", "full_secret", "short_secret")
 * @return a filename safe to hand to a save dialog on this platform
 */
auto GF_SHELL_EXPORT ExportKeyFileName(const QString& name,
                                       const QString& email, const QString& id,
                                       const QString& type) -> QString;

/// ExportKeyFileName() in @p style rather than the platform's own.
auto GF_SHELL_EXPORT ExportKeyFileName(const QString& name,
                                       const QString& email, const QString& id,
                                       const QString& type, FileNameStyle style)
    -> QString;

/**
 * @brief The default filename for a key's revocation certificate: the key's
 * name as an export names it, without a type, ending in ".rev".
 *
 * @param name key owner's name
 * @param email key owner's email address
 * @param id key id
 * @param style the filesystem's rules
 * @return QString
 */
auto GF_SHELL_EXPORT RevocationCertFileName(
    const QString& name, const QString& email, const QString& id,
    FileNameStyle style = NativeFileNameStyle()) -> QString;

}  // namespace GpgFrontend::Shell
