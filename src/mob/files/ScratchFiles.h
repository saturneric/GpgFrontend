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

#include <QSharedPointer>
#include <QString>

namespace GpgFrontend::Mobile {

/**
 * @file ScratchFiles.h
 * @brief Copies of picked documents, and files written before they are
 * saved, kept in the cache only while the work on them goes on.
 *
 * A picked document may be readable only for a while, and the package code
 * reads paths, so a package is copied in first. Each kind of work has its own
 * folder in the cache, removed whole at start: an application ended half way
 * leaves nothing there for long.
 */

/// The cache folder for @p kind ("profile-packages", say).
auto ScratchDirectory(const QString& kind) -> QString;

/// A new, unused file name in ScratchDirectory(@p kind), ending in
/// @p suffix; the folder is made if need be.
auto ScratchFile(const QString& kind, const QString& suffix) -> QString;

/// Remove ScratchDirectory(@p kind) and all in it.
void RemoveScratchDirectory(const QString& kind);

/**
 * @brief A file in the cache, removed once nothing holds it any more: the
 * page that asked for it, or the work still writing or reading it.
 */
struct ScratchGuard {
  QString path;
  explicit ScratchGuard(QString file);
  ScratchGuard(const ScratchGuard&) = delete;
  auto operator=(const ScratchGuard&) -> ScratchGuard& = delete;
  ~ScratchGuard();
};
using Scratch = QSharedPointer<ScratchGuard>;

}  // namespace GpgFrontend::Mobile
