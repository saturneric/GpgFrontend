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

#ifndef Q_OS_WINDOWS

namespace GpgFrontend::Platform {

auto PeImageDigestSha256(const QString &path, QString &reason) -> QString {
  Q_UNUSED(path)
  reason =
      "a PE image digest can only be computed on Windows, where the operating "
      "system provides it";
  return {};
}

ScopedLibrarySearchDirectory::ScopedLibrarySearchDirectory(
    const QString &directory) {
  Q_UNUSED(directory)
}

ScopedLibrarySearchDirectory::~ScopedLibrarySearchDirectory() = default;

void HardenLibrarySearchPath() {}

}  // namespace GpgFrontend::Platform

#endif  // Q_OS_WINDOWS
