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

#include "plat/common/PlatformModule.h"

#ifdef Q_OS_WINDOWS

// <windows.h> before <imagehlp.h>: the latter is not self-contained.
#include <windows.h>
// clang-format off
#include <imagehlp.h>
// clang-format on

#include <QCryptographicHash>

#include "core/GFCoreLog.h"

namespace GpgFrontend::Platform {

namespace {

/// Receives the image bytes ImageGetDigestStream() decides are covered.
auto WINAPI PeDigestSink(DIGEST_HANDLE handle, PBYTE data, DWORD length)
    -> BOOL {
  auto *hash = reinterpret_cast<QCryptographicHash *>(handle);
  hash->addData(QByteArray(reinterpret_cast<const char *>(data),
                           static_cast<qsizetype>(length)));
  return TRUE;
}

}  // namespace

auto PeImageDigestSha256(const QString &path, QString &reason) -> QString {
  const auto handle = CreateFileW(
      reinterpret_cast<const wchar_t *>(path.utf16()), GENERIC_READ,
      FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (handle == INVALID_HANDLE_VALUE) {
    reason = QString("\"%1\" could not be opened to hash it").arg(path);
    return {};
  }

  QCryptographicHash hash(QCryptographicHash::Sha256);
  // Every part of the image, as Authenticode covers it: only the checksum
  // and the certificate table, which signing rewrites, are left out. Level 0
  // alone would leave out the resources (the embedded manifest, which decides
  // what the DLL loads), the debug data and part of the import tables, so a
  // swapped manifest would still match. Descriptors bound by a host that hashed
  // at level 0 no longer match and are built again.
  const auto ok = ImageGetDigestStream(handle,
                                       CERT_PE_IMAGE_DIGEST_ALL_IMPORT_INFO |
                                           CERT_PE_IMAGE_DIGEST_DEBUG_INFO |
                                           CERT_PE_IMAGE_DIGEST_RESOURCES,
                                       PeDigestSink, &hash);
  CloseHandle(handle);

  if (ok == FALSE) {
    reason = QString("\"%1\" is not a PE image this can hash").arg(path);
    return {};
  }
  return QString::fromLatin1(hash.result().toHex());
}

void HardenLibrarySearchPath() {
  // An empty string, unlike nullptr, removes the current working directory
  // from the search order and leaves the rest of it as it was.
  if (SetDllDirectoryW(L"") == 0) {
    LOG_W() << "cannot remove the working directory from the library search "
               "path, error"
            << GetLastError();
  }
}

ScopedLibrarySearchDirectory::ScopedLibrarySearchDirectory(
    const QString &directory) {
  if (directory.isEmpty()) return;

  applied_ = SetDllDirectoryW(
                 reinterpret_cast<const wchar_t *>(directory.utf16())) != 0;
  if (!applied_) {
    LOG_W() << "cannot add module directory to the library search path: "
            << directory;
  }
}

ScopedLibrarySearchDirectory::~ScopedLibrarySearchDirectory() {
  // an empty string, unlike nullptr, restores the default search order
  // without putting the current working directory back into it
  if (applied_) SetDllDirectoryW(L"");
}

}  // namespace GpgFrontend::Platform

#endif  // Q_OS_WINDOWS
