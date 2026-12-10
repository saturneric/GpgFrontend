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

#include <QLockFile>
#include <memory>

#include "core/GFCoreExport.h"

namespace GpgFrontend {

/**
 * @brief What KeyDatabaseFolderLock::HoldForDeletion() found.
 */
enum class KeyDatabaseFolderLockStatus : uint8_t {
  kHELD,         ///< the folder is ours to delete until the lock is let go
  kBUSY,         ///< another process has it open, or is opening or deleting it
  kUNAVAILABLE,  ///< no lock directory could be used; nothing is known
};

struct GF_CORE_EXPORT KeyDatabaseFolderDeletionLock {
  KeyDatabaseFolderLockStatus status =
      KeyDatabaseFolderLockStatus::kUNAVAILABLE;
  std::unique_ptr<QLockFile> gate;
};

/**
 * @brief Key database folders across processes: which are open, and one
 * deletion or open at a time.
 *
 * The in-process checks (IsKeyDatabaseLocationInUse(), the deletion
 * reservations) cannot see another GpgFrontend process, and a profile may
 * refer to a folder inside another profile's "dbs/" from outside it. So each
 * process that opens a folder holds a marker of its own, a QLockFile named
 * after its pid, as ProfileLock does for a whole profile; a deletion refuses
 * a folder for which another process holds one. A second QLockFile per folder,
 * the gate, is held only around a deletion and around taking a marker, so an
 * open cannot start halfway through a deletion and a deletion cannot miss an
 * open that is just starting. Opens never exclude each other.
 *
 * The locks live outside the folders, in one private directory per user (the
 * XDG runtime directory, else the temporary one), named after a hash of the
 * folder's physical location: nothing is written into a key database folder,
 * which may be a user's own GnuPG home, and a profile export carries none of
 * it. Where no such directory can be used, both sides go on as before,
 * judged inside the process only.
 */
class GF_CORE_EXPORT KeyDatabaseFolderLock {
 public:
  /// How long an open waits for a deletion elsewhere to finish with the gate.
  static constexpr int kOpenGateWaitMs = 2000;

  /// The per-user directory the locks live in; empty when none can be used.
  static auto DefaultRoot() -> QString;

  /**
   * @brief Mark @p location open by this process for as long as @p marker
   * lives.
   *
   * Shared by every context on the same folder in this process.
   *
   * @param location the folder's physical location
   * (KeyDatabasePhysicalLocation())
   * @param marker set to the marker; null when no lock directory can be used
   * @param root the lock directory; empty for DefaultRoot()
   * @param wait_ms how long to wait for a deletion elsewhere
   * @return false when refused: another process is deleting the folder
   */
  static auto MarkInUse(const QString& location, std::shared_ptr<void>& marker,
                        const QString& root = {}, int wait_ms = kOpenGateWaitMs)
      -> bool;

  /**
   * @brief Take the folder's gate for a deletion, refusing a folder another
   * process has open.
   *
   * This process's own opens are not counted: the in-process checks judge
   * those. Hold the returned gate until the folder is gone.
   *
   * @param location the folder's physical location
   * @param root the lock directory; empty for DefaultRoot()
   */
  static auto HoldForDeletion(const QString& location, const QString& root = {})
      -> KeyDatabaseFolderDeletionLock;

  /// The directory holding the open markers for @p location under @p root.
  static auto MarkersDirFor(const QString& location, const QString& root)
      -> QString;
};

}  // namespace GpgFrontend
