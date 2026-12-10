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

#include <atomic>

#include "plat/common/PlatformFs.h"

namespace GpgFrontend::UI {

/**
 * @brief Why a file or folder name cannot be used.
 *
 * Creating and renaming apply the very same rules, so they share this one
 * verdict rather than each growing their own half of it.
 */
enum class FileSystemItemNameStatus : uint8_t {
  kOK,              ///< the name can be used
  kEMPTY,           ///< nothing, or only whitespace
  kDOT_NAME,        ///< "." or ".."
  kPATH_SEPARATOR,  ///< a name, not a path: no "/" and no "\"
  kOS_RESERVED,     ///< a device name Windows refuses to hand out
  kOS_FORBIDDEN,    ///< a character Windows does not allow in a name, or a
                    ///< trailing dot or space, which Windows drops
  kUNCHANGED,       ///< rename only: identical to the original name
  kALREADY_EXISTS,  ///< something else already sits at that path
};

/**
 * @brief Whether Windows reserves this name for a device.
 *
 * The extension is irrelevant to Windows: "CON" and "CON.txt" are equally
 * refused.
 *
 * @param name the bare item name
 * @return true if the name is reserved
 */
auto GF_UI_EXPORT IsOSReservedName(const QString& name) -> bool;

/**
 * @brief Check a name a user typed for a file or folder.
 *
 * Pure, so every rule is assertable without touching a disk. The caller looks
 * up whether the target path is taken and passes the answer in.
 *
 * The order of the checks is deliberate: kUNCHANGED comes before
 * kALREADY_EXISTS, because in a rename the untouched name always exists.
 *
 * @param name the trimmed name the user typed
 * @param original_name the name being replaced, empty when creating
 * @param target_exists whether something already sits at the resulting path
 * @param enforce_os_reserved_names whether the Windows device names and
 * forbidden characters apply; only Windows refuses them, but the check is
 * worth asserting everywhere, so it is an argument instead of an #ifdef
 * @return why the name cannot be used, or kOK
 */
auto GF_UI_EXPORT ValidateFileSystemItemName(
    const QString& name, const QString& original_name, bool target_exists,
    bool enforce_os_reserved_names = Platform::RefusesWindowsUnsafeNames())
    -> FileSystemItemNameStatus;

/**
 * @brief Whether a move would put an item inside itself.
 *
 * Covers both the item dropped onto itself and the item dropped into one of
 * its own descendants, also through a link that points there. The caller
 * reports whether the source is a directory, since only a directory can
 * contain anything.
 *
 * @param source_path the item being dragged
 * @param target_dir the directory it was dropped on
 * @param source_is_dir whether the source is a directory
 * @return true if the move is impossible
 */
auto GF_UI_EXPORT IsMoveIntoItselfOrChild(const QString& source_path,
                                          const QString& target_dir,
                                          bool source_is_dir) -> bool;

/**
 * @brief IsMoveIntoItselfOrChild() with the paths compared as @p cs says.
 *
 * The overload above compares as the platform's usual filesystems do:
 * case-insensitively on Windows and macOS.
 *
 * @param source_path the item being dragged
 * @param target_dir the directory it was dropped on
 * @param source_is_dir whether the source is a directory
 * @param cs whether the volume tells case apart
 * @return true if the move is impossible
 */
auto GF_UI_EXPORT IsMoveIntoItselfOrChild(const QString& source_path,
                                          const QString& target_dir,
                                          bool source_is_dir,
                                          Qt::CaseSensitivity cs) -> bool;

/**
 * @brief Whether every source already lives in the target directory.
 *
 * Such a drop asks for nothing to happen, which usually means the user let go
 * of the drag rather than aimed it.
 *
 * @param source_paths the items being dragged
 * @param target_dir the directory they were dropped on
 * @return true if the operation would be a no-op
 */
auto GF_UI_EXPORT IsSameDirectoryOperation(const QStringList& source_paths,
                                           const QString& target_dir) -> bool;

/**
 * @brief Copy @p source, a file or a folder, into @p target_dir.
 *
 * Shows no dialog, so it can run off the GUI thread; each problem is appended
 * to @p errors instead, and the rest is still copied. A symbolic link is
 * skipped, not followed: isDir() and isFile() follow links, so a link to a
 * folder used to be copied as that folder's whole contents, and a link to a
 * parent folder never ended. An existing name in @p target_dir is refused.
 *
 * @param depth how deep in the copy this is; callers pass 0
 * @param stop when given and set, nothing more is copied: checked before each
 *        file and folder, so a file already being copied is finished
 * @return true when everything under @p source was copied
 */
auto GF_UI_EXPORT CopyIntoDirectory(const QString& source,
                                    const QString& target_dir,
                                    QStringList& errors, int depth = 0,
                                    const std::atomic_bool* stop = nullptr)
    -> bool;

/// One file a drag carries by content: see GF_UI_MIME_NAMED_FILES.
struct NamedFile {
  QString name;
  QByteArray data;
};

/**
 * @brief Reads a GF_UI_MIME_NAMED_FILES payload.
 *
 * An entry that is not a map with a text name and byte data is left out;
 * so is everything, when the payload is not a CBOR array.
 */
auto GF_UI_EXPORT DecodeNamedFiles(const QByteArray& payload)
    -> QList<NamedFile>;

/**
 * @brief A name from somewhere else, made usable as one file name.
 *
 * Path separators, control characters and the characters Windows refuses
 * become "_", trailing dots and spaces go, and a name left empty, a dot
 * name or a Windows device name gets a stand-in. On every platform: the
 * file may be copied to Windows later.
 */
auto GF_UI_EXPORT SanitizedFileName(const QString& name) -> QString;

/**
 * @brief @p name, or "name (2).ext" and so on: the first free in @p dir.
 */
auto GF_UI_EXPORT FreeFileName(const QString& dir, const QString& name)
    -> QString;

/**
 * @brief Writes @p file into @p target_dir under a free, sanitized name.
 *
 * Never replaces anything. A problem is appended to @p errors.
 *
 * @return the path written, or empty
 */
auto GF_UI_EXPORT WriteNamedFile(const NamedFile& file,
                                 const QString& target_dir, QStringList& errors)
    -> QString;

}  // namespace GpgFrontend::UI
