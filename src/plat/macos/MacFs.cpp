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

#ifdef Q_OS_MACOS

#include <sys/xattr.h>

#include <QFile>
#include <cerrno>
#include <cstring>
#include <string_view>

#include "core/GFCoreLog.h"

namespace GpgFrontend::Platform {

namespace {

using namespace std::string_view_literals;

/// The value Time Machine's own exclusion carries (tmutil addexclusion,
/// NSURLIsExcludedFromBackupKey): the string "com.apple.backupd" as a
/// binary property list.
constexpr auto kBackupExclusion =
    "bplist00_\x10\x11"
    "com.apple.backupd"
    "\x08\0\0\0\0\0\0\x01\x01\0\0\0\0\0\0\0\x01"
    "\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\x1c"sv;
static_assert(kBackupExclusion.size() == 61);

}  // namespace

void ExcludeFromIndexAndBackup(const QString &path) {
  // Spotlight reads this one; Time Machine reads the extended attribute,
  // written as it writes it itself. Not CSBackupSetItemExcluded(), which
  // would pull in CoreServices for no gain.
  QFile never_index(path + "/.metadata_never_index");
  if (never_index.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
    never_index.close();
  }

  const auto native = QFile::encodeName(path);
  if (setxattr(native.constData(),
               "com.apple.metadata:com_apple_backup_excludeItem",
               kBackupExclusion.data(), kBackupExclusion.size(), 0, 0) != 0) {
    LOG_W() << "cannot exclude" << path
            << "from backups:" << QLatin1StringView(strerror(errno));
  }
}

}  // namespace GpgFrontend::Platform

#endif  // Q_OS_MACOS
