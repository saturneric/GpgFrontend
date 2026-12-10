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

#include <QDir>
#include <QFileInfo>

namespace GpgFrontend::Platform {

auto FileNameCaseSensitivity() -> Qt::CaseSensitivity {
#if defined(Q_OS_WINDOWS) || defined(Q_OS_MACOS)
  return Qt::CaseInsensitive;
#else
  return Qt::CaseSensitive;
#endif
}

auto RefusesWindowsUnsafeNames() -> bool {
#ifdef Q_OS_WINDOWS
  return true;
#else
  return false;
#endif
}

auto CaseFoldedPath(const QString &path) -> QString {
#ifdef Q_OS_WINDOWS
  return path.toLower();
#else
  return path;
#endif
}

auto OwnerOnlyPermissionsAreEnforced() -> bool {
#ifdef Q_OS_WINDOWS
  return false;
#else
  return true;
#endif
}

auto AvailableSessionStorageRungs() -> SessionStorageRungs {
  SessionStorageRungs rungs;
#if defined(Q_OS_LINUX) || defined(Q_OS_FREEBSD)
  rungs.memory = true;
  rungs.fscrypt = true;
  rungs.shared_temp_folder = true;
#endif
#ifdef Q_OS_WINDOWS
  rungs.efs = true;
#endif
  return rungs;
}

// The answers where the platform has no such thing; the real ones are in
// unix/, linux/ and windows/.

#ifndef Q_OS_UNIX

auto EffectiveUserId() -> uint { return 0; }

auto ClaimPrivateDirectory(const QString &, QString &reason) -> bool {
  reason = "this system has no owner-only folders";
  return false;
}

#endif

#if !defined(Q_OS_LINUX) && !defined(Q_OS_FREEBSD)

auto IsRamBackedPath(const QString &, QString &reason) -> bool {
  reason = "no memory-backed filesystem is known on this system";
  return false;
}

#endif

#ifndef Q_OS_LINUX

auto IsFscryptCapableOrigin(const QString &, QString &reason) -> bool {
  reason = "this system has no fscrypt";
  return false;
}

#endif

#ifndef Q_OS_WINDOWS

auto EncryptDirectory(const QString &, QString &reason) -> bool {
  reason = "this system has no file encryption of its own";
  return false;
}

#endif

auto NearestExistingAncestor(const QString &path) -> QString {
  auto current = QDir::cleanPath(path);

  while (!current.isEmpty()) {
    if (QFileInfo::exists(current)) return current;

    const auto cut = current.lastIndexOf('/');
    if (cut <= 0) return u"/"_s;
    current.truncate(cut);
  }

  return {};
}

}  // namespace GpgFrontend::Platform
