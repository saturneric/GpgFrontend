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

namespace GpgFrontend {

/**
 * @brief Return the total size in bytes of all files matching the pattern under
 * @p path.
 *
 * @param path directory to search
 * @param filename_pattern glob pattern for file names (e.g. "*.log")
 * @return total size in bytes
 */
auto GF_CORE_EXPORT GetFileSizeByPath(const QString& path,
                                      const QString& filename_pattern)
    -> int64_t;

/**
 * @brief Format a byte count as a human-friendly size string (e.g. "4.2 MB").
 *
 * @param size size in bytes
 * @return formatted size string
 */
auto GF_CORE_EXPORT GetHumanFriendlyFileSize(int64_t size) -> QString;

/**
 * @brief Whether Windows reads @p name as a device (CON, NUL, COM1, LPT1...)
 * rather than a file, whatever the platform this runs on.
 *
 * Case-insensitive, and judged up to the first period with surrounding spaces
 * dropped, as Windows does: "nul.txt" and "Con " are devices too, and so are
 * COM0, LPT0 and the superscript COM¹ to LPT³. A file or folder of such a
 * name cannot be made there, or names the device instead.
 *
 * @param name a single file or folder name
 */
auto GF_CORE_EXPORT IsOSReservedFileName(const QString& name) -> bool;

/**
 * @brief Whether Windows refuses @p ch in a file name: a control character,
 * or one of < > : " | ? *. A ":" would open an alternate data stream.
 */
auto GF_CORE_EXPORT IsWindowsForbiddenFileNameCharacter(QChar ch) -> bool;

/**
 * @brief Whether Windows refuses or changes @p name for its characters: one
 * IsWindowsForbiddenFileNameCharacter() refuses, or a trailing period or
 * space, which Windows silently drops, so the item gets another name.
 *
 * @param name a single file or folder name
 */
auto GF_CORE_EXPORT HasWindowsForbiddenFileNameCharacter(const QString& name)
    -> bool;

/**
 * @brief Whether Windows cannot create @p name as itself: a device name
 * (IsOSReservedFileName()) or one HasWindowsForbiddenFileNameCharacter()
 * refuses. The one rule every copy of it follows.
 *
 * @param name a single file or folder name
 */
auto GF_CORE_EXPORT IsWindowsUnsafeFileName(const QString& name) -> bool;

/**
 * @brief Whether @p path is @p dir or lies under it, judged on the cleaned
 * absolute paths, a whole segment at a time.
 *
 * "<dir>/../elsewhere" is not inside, and "<dir>-other" is not under "<dir>".
 * Links are not resolved.
 *
 * @param path the path to judge
 * @param dir the directory
 */
auto GF_CORE_EXPORT IsPathInsideDirectory(const QString& path,
                                          const QString& dir) -> bool;

/**
 * @brief Whether @p path lies under @p dir and is not @p dir itself, by the
 * same rule as IsPathInsideDirectory().
 *
 * For a path that has to name something inside a folder, a file the folder
 * holds or a subfolder, never the folder.
 *
 * @param path the path to judge
 * @param dir the directory
 */
auto GF_CORE_EXPORT IsPathUnderDirectory(const QString& path,
                                         const QString& dir) -> bool;

}  // namespace GpgFrontend
