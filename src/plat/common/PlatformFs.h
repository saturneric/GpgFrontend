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

/// Filesystem and file-handle primitives that have to ask the operating
/// system. Built into gf_core; the policy that decides what to do with the
/// answers stays with the callers.

namespace GpgFrontend::Platform {

/// What a later look at a regular file is compared against, to notice that a
/// path no longer names the same bytes.
struct RegularFileStamp {
  qint64 size = -1;
  qint64 modified_ms = -1;
  quint64 file_id = 0;  ///< inode, or 0 where the platform has none to offer
  quint64 device_id = 0;  ///< the device the inode is on, or 0 likewise
  /// When the inode last changed (st_ctime), or -1 where the platform has no
  /// such time. Any rewrite, rename onto the path or permission change moves
  /// it, and unlike the modification time nobody can set it back.
  qint64 changed_ns = -1;

  /// The same file, unchanged, as far as the platform can tell.
  [[nodiscard]] auto SameAs(const RegularFileStamp &o) const -> bool {
    return size == o.size && modified_ms == o.modified_ms &&
           file_id == o.file_id && device_id == o.device_id &&
           changed_ns == o.changed_ns;
  }
};

/**
 * @brief Size, modification and change times, inode and device of a regular
 * file.
 *
 * @return a stamp whose size is -1 when the path is not a regular file
 */
auto GF_CORE_EXPORT StatRegularFile(const QString &path) -> RegularFileStamp;

/**
 * @brief The nearest ancestor of a path that exists.
 *
 * The interesting candidates have often not been created yet, and the
 * question being asked -- what filesystem is this -- is answerable about the
 * place they would land.
 *
 * @return the path itself if it exists, an ancestor, or empty
 */
auto GF_CORE_EXPORT NearestExistingAncestor(const QString &path) -> QString;

/**
 * @brief Keep a directory out of the desktop search index and system backups.
 *
 * Best effort: the platform's own markers only, so nothing here fails. A no-op
 * where the platform has no such markers.
 */
void GF_CORE_EXPORT ExcludeFromIndexAndBackup(const QString &path);

/**
 * @brief Push what is written to a file descriptor through to the disk.
 *
 * Retried across interruptions. Where the platform has no descriptor to flush
 * through (Windows, for a file QFile opened itself) there is nothing to do and
 * the answer is true.
 *
 * @param fd the file's C runtime descriptor
 * @return false when the data may not have reached the disk
 */
auto GF_CORE_EXPORT FlushToDisk(int fd) -> bool;

/**
 * @brief How many bytes this process may lock in memory.
 *
 * @return the soft limit, or -1 when there is none or it cannot be read
 */
auto GF_CORE_EXPORT LockedMemoryLimit() -> qint64;

/// dup() and close() on a C runtime file descriptor.
auto GF_CORE_EXPORT DuplicateFd(int fd) -> int;
auto GF_CORE_EXPORT CloseFd(int fd) -> int;

/**
 * @brief How file names compare on this platform's usual filesystems:
 * case-insensitively on Windows and macOS, sensitively elsewhere.
 *
 * For telling the user two names would collide. Not for naming a file: a
 * macOS volume may be case-sensitive, so a path is never folded on the
 * strength of this alone (see CaseFoldedPath()).
 */
auto GF_CORE_EXPORT FileNameCaseSensitivity() -> Qt::CaseSensitivity;

/**
 * @brief Whether this platform refuses the names Windows cannot store: device
 * names (CON, NUL.txt, ...), forbidden characters, and a trailing dot or space.
 *
 * True only on Windows. The rule itself (IsWindowsUnsafeFileName()) can be
 * asserted anywhere; this only says whether it applies here, so callers need
 * no #ifdef of their own.
 */
auto GF_CORE_EXPORT RefusesWindowsUnsafeNames() -> bool;

/**
 * @brief @p path folded to one case where the platform's filesystems never
 * tell case apart (Windows), unchanged everywhere else.
 *
 * For comparing locations, never for opening one.
 */
auto GF_CORE_EXPORT CaseFoldedPath(const QString &path) -> QString;

/**
 * @brief Rename the file or directory @p from to @p to, replacing nothing.
 *
 * Retried for a moment where another process may hold either file open
 * without sharing it -- on Windows, a virus scanner or the search indexer
 * that opened a file just written. Elsewhere a single QDir::rename().
 *
 * @return whether the file was renamed
 */
auto GF_CORE_EXPORT RenameFileRetryingWhileBusy(const QString &from,
                                                const QString &to) -> bool;

/**
 * @brief Rename the file @p from over the file @p to in one step.
 *
 * Whoever looks at @p to finds the old file or the new one, never neither,
 * even if the process dies part way: rename(2), or MoveFileExW() with
 * MOVEFILE_REPLACE_EXISTING on Windows, retried there while busy like
 * RenameFileRetryingWhileBusy(). For files only: a directory is never
 * replaced.
 *
 * @return whether @p to now holds what @p from held
 */
auto GF_CORE_EXPORT ReplaceFileRetryingWhileBusy(const QString &from,
                                                 const QString &to) -> bool;

/**
 * @brief Whether owner-only permission bits (QFile::setPermissions() with
 * ReadOwner|WriteOwner) actually keep other local accounts out.
 *
 * True on POSIX systems. False on Windows, where Qt maps them onto the
 * read-only attribute and the ACL inherited from the folder decides who can
 * read the file: a caller that relies on them for privacy has to say so, or
 * choose a folder whose ACL already is private (the user's profile).
 */
auto GF_CORE_EXPORT OwnerOnlyPermissionsAreEnforced() -> bool;

/// The effective user id of this process; 0 where there are no user ids
/// (Windows).
auto GF_CORE_EXPORT EffectiveUserId() -> uint;

/**
 * @brief Make a base directory private to this user, or refuse one that is
 * not.
 *
 * Created 0700 when it is not there. When it is, it is accepted only if it is
 * a real directory, owned by this user and closed to everyone else. Refused,
 * with a reason, where there are no POSIX owners and modes (Windows).
 */
auto GF_CORE_EXPORT ClaimPrivateDirectory(const QString &path, QString &reason)
    -> bool;

/**
 * @brief Whether a path is on a filesystem that lives in memory.
 *
 * Reported rather than assumed: $XDG_RUNTIME_DIR is a tmpfs on every systemd
 * distribution and on none of them is that a guarantee. Always false, with a
 * reason, off Linux and FreeBSD.
 */
auto GF_CORE_EXPORT IsRamBackedPath(const QString &path, QString &reason)
    -> bool;

/**
 * @brief Whether the filesystem a path would land on implements fscrypt.
 *
 * A pre-filter and not the answer: the feature is per-superblock, so an ext4
 * here still has to be asked properly. What it settles cheaply is the common
 * case -- a temporary directory on a tmpfs, which cannot carry a policy at all
 * -- without opening or creating anything. Always false, with a reason, off
 * Linux.
 */
auto GF_CORE_EXPORT IsFscryptCapableOrigin(const QString &path, QString &reason)
    -> bool;

/**
 * @brief Ask NTFS to encrypt everything created inside a directory from here
 * on.
 *
 * Applied to the directory while it is still empty, which is exactly the
 * provision-then-extract order: a directory-level encrypt marks it so newly
 * created files inherit encryption.
 *
 * Verified by reading the attribute back rather than trusting the return
 * value, and then by creating a file and asking about that. A driver that
 * claims an encryption it did not get is worse than one that admits it has
 * none. Always false, with a reason, off Windows.
 */
auto GF_CORE_EXPORT EncryptDirectory(const QString &path, QString &reason)
    -> bool;

/**
 * @brief Which places this platform has for a session's unpacked profile,
 * beside the temporary folder and the profiles folder that every platform
 * has.
 *
 * Only which rungs exist here. Whether one can be used on this machine is
 * asked of the questions above when the storage is probed.
 */
struct SessionStorageRungs {
  /// A per-user folder on a filesystem in memory ($XDG_RUNTIME_DIR,
  /// /dev/shm): Linux and FreeBSD.
  bool memory = false;
  /// The temporary folder with an fscrypt policy on it, where the build has
  /// fscrypt at all (FscryptAvailable()): asked on Linux and FreeBSD.
  bool fscrypt = false;
  /// The temporary folder with NTFS file encryption on it: Windows.
  bool efs = false;
  /// The temporary folder is shared by every account on the machine, so a
  /// session goes into a base of this user's own, made private first: Linux
  /// and FreeBSD. Elsewhere the temporary folder already is per user.
  bool shared_temp_folder = false;
};

/// The session storage rungs of this platform; see SessionStorageRungs.
auto GF_CORE_EXPORT AvailableSessionStorageRungs() -> SessionStorageRungs;

}  // namespace GpgFrontend::Platform
