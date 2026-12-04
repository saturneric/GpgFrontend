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

#include <functional>

#include "GFShellExport.h"
#include "core/typedef/GpgTypedef.h"

// Working on each file inside a folder, with the results in a folder beside
// it that mirrors its tree.

namespace GpgFrontend::Shell {

/**
 * @brief One file of a folder batch.
 */
struct GF_SHELL_EXPORT FolderBatchItem {
  /// The file worked on; for verifying, the signature.
  QString input;
  /// Where its result goes, in the output folder; for verifying, the data
  /// file the signature is of.
  QString output;
  qint64 size = 0;             ///< of the input, in bytes
  bool output_exists = false;  ///< something is at output already
};

/**
 * @brief What a folder holds for one operation on each file inside it.
 */
struct GF_SHELL_EXPORT FolderBatchScan {
  QString folder;                ///< the folder, absolute and clean
  QString output_root;           ///< the folder beside it; empty for verifying
  QList<FolderBatchItem> items;  ///< in a stable order, folder by folder
  qint64 total_bytes = 0;
  int skipped_hidden = 0;      ///< hidden files and folders, not entered
  int skipped_links = 0;       ///< symbolic links, never followed
  int skipped_unreadable = 0;  ///< files that cannot be read
  /// Files the operation does not take: OpenPGP data when encrypting or
  /// signing, what is not when decrypting, a signature without its data file
  /// when verifying.
  int skipped_other = 0;
  bool truncated = false;  ///< stopped at the limit: more files than that
  bool cancelled = false;  ///< stopped when asked to
};

/**
 * @brief The folder beside @p folder that the results of @p op go to.
 *
 * "Photos (encrypted)", "Photos (decrypted)" or "Photos (signatures)". A name
 * that already ends in one of these is replaced, not added to: decrypting
 * "Photos (encrypted)" writes to "Photos (decrypted)".
 *
 * @param folder the folder worked on
 * @param op the operation
 * @return the output folder's path; empty for verifying, which writes
 * nothing, and for a folder with no parent
 */
auto GF_SHELL_EXPORT FolderBatchOutputRoot(const QString& folder,
                                           GpgOperation op) -> QString;

/**
 * @brief The folder a "(signatures)" folder holds the signatures of.
 *
 * @param folder a folder
 * @return "Photos" for "Photos (signatures)" when it exists beside it, empty
 * otherwise
 */
auto GF_SHELL_EXPORT FolderBatchSignedFolderOf(const QString& folder)
    -> QString;

/**
 * @brief Lists what @p op takes inside @p folder and its subfolders.
 *
 * Symbolic links are never followed and hidden entries never entered: both
 * are counted, not listed. Outputs keep their place in the tree under
 * FolderBatchOutputRoot(). A signature is paired with its data file beside
 * it, or, in a "(signatures)" folder, at the same place in the folder it is
 * of.
 *
 * Reads the disk only; safe on any thread.
 *
 * @param folder the folder
 * @param op what is done to each file
 * @param ascii armored output when encrypting or signing
 * @param limit the most files listed; more set truncated
 * @param cancelled asked now and then; true stops the scan
 * @return what was found
 */
auto GF_SHELL_EXPORT ScanFolderForBatch(
    const QString& folder, GpgOperation op, bool ascii, qsizetype limit,
    const std::function<bool()>& cancelled = {}) -> FolderBatchScan;

}  // namespace GpgFrontend::Shell
