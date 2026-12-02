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

#include "core/model/GFBuffer.h"
#include "core/typedef/CoreTypedef.h"

namespace GpgFrontend {

/**
 * @brief Read the entire contents of a file into a GFBuffer.
 *
 * @param file_name path to the file to read
 * @return tuple of (success flag, buffer containing file contents)
 */
auto GF_CORE_EXPORT ReadFileGFBuffer(const QString& file_name)
    -> std::tuple<bool, GFBuffer>;

/// The largest file read as keys to import. Keys, not archives; an export of
/// a whole keyring, signatures and all, still fits with room to spare.
inline constexpr qint64 kMaxKeyFileBytes = 16LL * 1024 * 1024;

/**
 * @brief Write a GFBuffer to a file, overwriting any existing content.
 *
 * @param file_name destination file path
 * @param data binary data to write
 * @return true on success, false if the file could not be opened or written
 */
auto GF_CORE_EXPORT WriteFileGFBuffer(const QString& file_name, GFBuffer data)
    -> bool;

/**
 * @brief Read the entire contents of a file into a QByteArray.
 *
 * @param file_name path to the file to read
 * @param data output parameter filled with the file contents on success,
 * empty otherwise
 * @return true on success, false if the file could not be opened or read
 */
auto GF_CORE_EXPORT ReadFile(const QString& file_name, QByteArray& data)
    -> bool;

/**
 * @brief Write a QByteArray to a file, replacing any existing content.
 *
 * Written beside the file and renamed over it once complete, so a failed
 * write leaves an existing file as it was.
 *
 * @param file_name destination file path
 * @param data data to write
 * @return true on success, false if the file could not be opened or written
 */
auto GF_CORE_EXPORT WriteFile(const QString& file_name, const QByteArray& data)
    -> bool;

/**
 * @brief The file hash report as text: FormatFileHashInfo() of
 * CalculateFileHashInfo().
 *
 * @param file_path path to the file to hash
 * @return the report (name, size, MD5, SHA-1, SHA-256), or an error report
 * naming the file when it cannot be read
 */
auto GF_CORE_EXPORT CalculateHash(const QString& file_path) -> QString;

/**
 * @brief Compute the file hash report as structured (key, value) field pairs.
 *
 * This is the source of truth for the hash report: the file is read and hashed
 * exactly once here. Both the human-readable text (FormatFileHashInfo) and the
 * UI card are derived from these fields, so nothing has to parse a formatted,
 * localized string back into data.
 *
 * @param file_path path to the file to hash
 * @return ordered list of (key, value) pairs, empty if the file cannot be
 * opened or a read fails
 */
auto GF_CORE_EXPORT CalculateFileHashInfo(const QString& file_path)
    -> QList<QPair<QString, QString>>;

/**
 * @brief Render the structured fields from CalculateFileHashInfo() into the
 * human-readable report text shown in the raw details view.
 *
 * @param fields field pairs produced by CalculateFileHashInfo()
 * @return formatted report text
 */
auto GF_CORE_EXPORT
FormatFileHashInfo(const QList<QPair<QString, QString>>& fields) -> QString;

/**
 * @brief Calculate a checksum of the data behind an already open device.
 *
 * The device is rewound before hashing, so a caller that has already read a
 * header from it can reuse the very same handle instead of reopening the path.
 * This is what lets a module binary be hashed and loaded from one single open.
 *
 * @param io an open, readable and seekable device
 * @return hex-encoded checksum string, empty on error
 */
auto GF_CORE_EXPORT CalculateBinaryChacksum(QIODevice& io) -> QString;

/**
 * @brief Calculate a checksum of a binary file and return it as a hex string.
 *
 * @param path path to the binary file
 * @return hex-encoded checksum string
 */
auto GF_CORE_EXPORT CalculateBinaryChacksum(const QString& path) -> QString;

/**
 * @brief Return a fresh path in the system temp directory.
 *
 * Nothing is created there, so another user sharing the directory could
 * create it first: for data, use CreateTempFileAndWriteData(), which creates
 * its file exclusively and owner-only.
 *
 * @return absolute path to a temporary file (not yet created)
 */
auto GF_CORE_EXPORT GetTempFilePath() -> QString;

/**
 * @brief Create a new owner-only temporary file, write string @p data to it,
 * and return its path. The caller removes it.
 *
 * @param data string content to write
 * @return absolute path to the created temporary file, or empty on failure
 */
auto GF_CORE_EXPORT CreateTempFileAndWriteData(const QString& data) -> QString;

/**
 * @brief Create a new owner-only temporary file, write binary @p data to it,
 * and return its path. The caller removes it.
 *
 * @param data binary content to write
 * @return absolute path to the created temporary file, or empty on failure
 */
auto GF_CORE_EXPORT CreateTempFileAndWriteData(const GFBuffer& data) -> QString;

/**
 * @brief Check whether a file at @p path can be read from or written to.
 *
 * @param path file path to check
 * @param read true to check readability, false to check writability
 * @return tuple of (ok flag, message): the reason when not ok, the translated
 * word "Success" otherwise
 */
auto GF_CORE_EXPORT TargetFilePreCheck(const QString& path, bool read)
    -> std::tuple<bool, QString>;

/**
 * @brief Return a staging path for an output that will end up at @p final_path.
 *
 * The staged file is placed in a fresh work directory next to the final file,
 * not beside it. The directory is private (0700) and its name unpredictable,
 * so nothing can be planted where the output is staged. The directory an
 * operation writes into is often the one the user is browsing, and that
 * directory is watched: writing every temporary output there makes the file
 * browser react to each one while the operation is still running. Staying on
 * the same volume keeps the later commit a plain rename.
 *
 * The work directory is created as a side effect. If it cannot be created, a
 * path beside @p final_path is returned instead, so an unwritable work
 * directory degrades rather than fails.
 *
 * @param final_path path the output is destined for
 * @return absolute path to write the output to (not yet created)
 */
auto GF_CORE_EXPORT MakeSafeOutputTempPath(const QString& final_path)
    -> QString;

/**
 * @brief Which step of CommitSafeOutputFile() failed.
 *
 * QDir::rename reports no system error, so the step is all that is known.
 */
enum class SafeOutputCommitStep : std::uint8_t {
  kSTAGED_OUTPUT_MISSING,  ///< nothing was staged at the temporary path
  kMOVE_EXISTING_ASIDE,    ///< the existing final file could not be renamed
  kMOVE_INTO_PLACE,        ///< the staged output could not be renamed
  /// the staged output could not be renamed, and the existing final file,
  /// already moved aside, could not be put back: it stays under a hidden
  /// ".<name>.gpgfrontend.backup.<random>" name in the same folder
  kRESTORE_EXISTING,
};

/**
 * @brief Where CommitSafeOutputFile() keeps a folder it replaces at
 * @p final_path: "<name>.bak", or "<name>.bak-2" and so on when taken.
 */
auto GF_CORE_EXPORT KeptFolderPath(const QString& final_path) -> QString;

/**
 * @brief Move a staged output file to its final path.
 *
 * An existing final file is renamed aside first and only removed once the new
 * one is in place, so a failed rename leaves the original untouched. An
 * existing folder is never removed: it is kept beside the new output under
 * KeptFolderPath()'s name.
 *
 * @param temp_path staged output produced by MakeSafeOutputTempPath()
 * @param final_path path the output belongs at
 * @param failed_step set to the step that failed when this returns false;
 *        untouched otherwise
 * @return true if the output is in place; false if nothing was changed, or,
 * with kRESTORE_EXISTING, if the original could not be put back
 */
auto GF_CORE_EXPORT
CommitSafeOutputFile(const QString& temp_path, const QString& final_path,
                     SafeOutputCommitStep* failed_step = nullptr) -> bool;

/**
 * @brief Remove a staged output that will not be committed.
 *
 * Removes a staged file, or a staged directory (an archive extraction) with
 * everything in it, so a failed or cancelled operation leaves no plaintext
 * behind. A symlink is removed, never followed.
 *
 * @param temp_path staged output produced by MakeSafeOutputTempPath()
 * @return true if nothing remains at @p temp_path
 */
auto GF_CORE_EXPORT DiscardSafeOutput(const QString& temp_path) -> bool;

/**
 * @brief Remove the staging directory holding @p temp_path.
 *
 * Does nothing unless @p temp_path lives in a work directory created by
 * MakeSafeOutputTempPath() for this process, and the directory is empty — a
 * leftover file keeps the directory, and the evidence, around.
 *
 * @param temp_path staged output path whose work directory should be dropped
 */
void GF_CORE_EXPORT RemoveSafeOutputWorkDir(const QString& temp_path);

/**
 * @brief Remove a file or directory tree without ever following a link.
 *
 * A symbolic link, shortcut or junction met anywhere in the tree, @p root
 * included, is removed itself; what it points at is never entered, listed or
 * given a new mode. Read-only directories and files inside the tree are made
 * writable first.
 *
 * @param root the file or directory to remove
 * @return the paths that could not be removed, empty on success
 */
auto GF_CORE_EXPORT RemoveTreeWithoutFollowingLinks(const QString& root)
    -> QStringList;

/**
 * @brief The bytes the files of a directory tree occupy.
 *
 * Links are skipped rather than measured through, so what lies outside the
 * tree is never counted, and a link cannot make the walk loop.
 *
 * @param path the directory
 * @return the total, 0 for anything that is not a directory
 */
auto GF_CORE_EXPORT DirectorySize(const QString& path) -> qint64;

}  // namespace GpgFrontend
