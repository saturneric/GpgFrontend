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

#include "plat/common/PlatformFs.h"

#ifdef Q_OS_WINDOWS

#include <io.h>
#include <windows.h>

#include <QDir>
#include <QFile>
#include <QFileInfo>

namespace GpgFrontend::Platform {

auto StatRegularFile(const QString &path) -> RegularFileStamp {
  RegularFileStamp stamp;

  const QFileInfo info(path);
  if (!info.exists() || !info.isFile()) return stamp;
  stamp.size = info.size();
  stamp.modified_ms =
      info.fileTime(QFileDevice::FileModificationTime).toMSecsSinceEpoch();

  // The file index and volume serial are what an inode and device are on
  // POSIX; the change time moves on any rewrite or rename onto the path.
  // Opened for its attributes only, shared every way, so this never stands in
  // the way of anyone else.
  const auto native = QDir::toNativeSeparators(path).toStdWString();
  const auto handle =
      CreateFileW(native.c_str(), FILE_READ_ATTRIBUTES,
                  FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                  nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (handle == INVALID_HANDLE_VALUE) return stamp;

  BY_HANDLE_FILE_INFORMATION by_handle{};
  if (GetFileInformationByHandle(handle, &by_handle) != 0) {
    stamp.file_id = (static_cast<quint64>(by_handle.nFileIndexHigh) << 32) |
                    by_handle.nFileIndexLow;
    stamp.device_id = by_handle.dwVolumeSerialNumber;
  }
  FILE_BASIC_INFO basic{};
  if (GetFileInformationByHandleEx(handle, FileBasicInfo, &basic,
                                   sizeof(basic)) != 0) {
    // 100-nanosecond intervals.
    stamp.changed_ns = static_cast<qint64>(basic.ChangeTime.QuadPart) * 100;
  }
  CloseHandle(handle);
  return stamp;
}

namespace {

/// A file just written is often opened at once by a virus scanner or the
/// search indexer, without sharing delete access, and a rename then fails
/// with a sharing violation or access denied until they let go: tried again
/// for about a second. Any other failure (the name is taken, the folder is
/// gone) is final at once.
auto MoveRetryingWhileBusy(const QString &from, const QString &to, DWORD flags)
    -> bool {
  constexpr int kTries = 20;
  const auto source = QDir::toNativeSeparators(from).toStdWString();
  const auto target = QDir::toNativeSeparators(to).toStdWString();
  for (int attempt = 1;; ++attempt) {
    if (MoveFileExW(source.c_str(), target.c_str(), flags) != 0) {
      return true;
    }
    const auto error = GetLastError();
    const bool busy = error == ERROR_SHARING_VIOLATION ||
                      error == ERROR_LOCK_VIOLATION ||
                      error == ERROR_ACCESS_DENIED;
    if (!busy || attempt >= kTries) return false;
    Sleep(50);
  }
}

}  // namespace

auto RenameFileRetryingWhileBusy(const QString &from, const QString &to)
    -> bool {
  // Never replaces an existing file, like QFile::rename().
  return MoveRetryingWhileBusy(from, to, MOVEFILE_WRITE_THROUGH);
}

auto ReplaceFileRetryingWhileBusy(const QString &from, const QString &to)
    -> bool {
  // MoveFileExW() never puts a directory over anything, so only the source
  // needs looking at.
  if (QFileInfo(from).isDir()) return false;
  return MoveRetryingWhileBusy(
      from, to, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
}

void ExcludeFromIndexAndBackup(const QString &path) {
  // POSIX owner-only permissions mean nothing on NTFS, so the attributes carry
  // what they can and the ACL is left to the directory's inherited default.
  const auto native = QDir::toNativeSeparators(path).toStdWString();
  auto attributes = GetFileAttributesW(native.c_str());
  if (attributes == INVALID_FILE_ATTRIBUTES) return;

  // TEMPORARY is a hint to the cache manager to avoid flushing, not a promise,
  // and it is a file attribute only: SetFileAttributesW() refuses the whole
  // call for a directory that asks for it, which used to leave the folder in
  // the search index too.
  attributes |= FILE_ATTRIBUTE_NOT_CONTENT_INDEXED;
  if ((attributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
    attributes |= FILE_ATTRIBUTE_TEMPORARY;
  }
  if (SetFileAttributesW(native.c_str(), attributes) == 0) {
    LOG_W() << "cannot keep a folder out of the search index:" << path
            << GetLastError();
  }
}

auto FlushToDisk(int fd) -> bool {
  // A file QFile opened itself has no C runtime descriptor here, and then
  // there is nothing to flush through: answered as done, since the caller has
  // no better handle to try.
  if (fd < 0) return true;

  const auto handle = reinterpret_cast<HANDLE>(_get_osfhandle(fd));
  if (handle == INVALID_HANDLE_VALUE) return true;

  // The equivalent of fsync().
  return FlushFileBuffers(handle) != 0;
}

auto LockedMemoryLimit() -> qint64 { return -1; }

auto DuplicateFd(int fd) -> int { return _dup(fd); }

auto CloseFd(int fd) -> int { return _close(fd); }

auto EncryptDirectory(const QString &path, QString &reason) -> bool {
  const auto native = QDir::toNativeSeparators(path).toStdWString();

  if (EncryptFileW(native.c_str()) == 0) {
    reason = "this volume or edition does not support file encryption";
    return false;
  }

  const auto attributes = GetFileAttributesW(native.c_str());
  if (attributes == INVALID_FILE_ATTRIBUTES ||
      (attributes & FILE_ATTRIBUTE_ENCRYPTED) == 0) {
    reason = "file encryption was accepted but did not take effect";
    return false;
  }

  // The directory's own attribute says only that files created here should
  // inherit encryption. It is not a statement about any file, and the claim
  // this makes to the user -- that what lands here is unreadable to anyone
  // else -- is entirely about the files. So one is created and asked.
  //
  // The case this catches is not hypothetical: inheritance is what fails when
  // the account has no usable EFS certificate, and the directory keeps its
  // attribute either way. Without this, that machine would be told its keys
  // were in an encrypted folder while every file in it was plaintext.
  const auto probe = path + "/.gf-encryption-probe";

  QFile file(probe);
  if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
    reason = "this folder could not be written to";
    return false;
  }
  file.write("probe");
  file.close();

  const auto probe_native = QDir::toNativeSeparators(probe).toStdWString();
  const auto probe_attributes = GetFileAttributesW(probe_native.c_str());

  // Removed whatever the answer: it has served its purpose, and leaving a file
  // behind in a directory whose emptiness the caller relies on is its own bug.
  QFile::remove(probe);

  if (probe_attributes == INVALID_FILE_ATTRIBUTES ||
      (probe_attributes & FILE_ATTRIBUTE_ENCRYPTED) == 0) {
    reason = "files created in this folder are not encrypted";
    return false;
  }

  return true;
}

}  // namespace GpgFrontend::Platform

#endif  // Q_OS_WINDOWS
