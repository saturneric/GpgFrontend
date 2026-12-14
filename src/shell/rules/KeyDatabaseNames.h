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

#include "GFShellExport.h"
#include "core/model/GpgAbstractKey.h"
#include "core/model/KeyDatabaseInfo.h"
#include "core/typedef/GpgTypedef.h"

// The rules a key database's name follows.

namespace GpgFrontend {

/**
 * @brief Whether @p name uses only kKeyDatabaseNamePattern's characters and
 * is not a name Windows reserves for a device (IsOSReservedFileName()).
 */
auto GF_SHELL_EXPORT IsKeyDatabaseNameText(const QString& name) -> bool;

/**
 * @brief Why a key database name is refused.
 */
// NOLINTNEXTLINE(performance-enum-size)
enum class KeyDatabaseNameProblem {
  kNone,
  kEmpty,
  kInvalidText,  ///< a character kKeyDatabaseNamePattern does not take
  kDeviceName,   ///< a name Windows keeps for a device (IsOSReservedFileName())
  kReserved,     ///< the built-in database's (IsReservedKeyDatabaseName())
  kTaken,        ///< another database answers to it (IsKeyDatabaseNameTaken())
};

/**
 * @brief Whether @p name, trimmed, may name a key database, in the order
 * both interfaces ask: not empty, only kKeyDatabaseNamePattern's characters,
 * not a device's name, not the built-in database's, and not another's.
 *
 * @param others the other databases; the one being renamed left out
 */
auto GF_SHELL_EXPORT CheckKeyDatabaseName(const QString& name,
                                          const QList<KeyDatabaseInfo>& others)
    -> KeyDatabaseNameProblem;

/**
 * @brief Why a name is refused, in one sentence; empty for kNone.
 */
auto GF_SHELL_EXPORT
DescribeKeyDatabaseNameProblem(KeyDatabaseNameProblem problem) -> QString;

/**
 * @brief Whether a database in @p infos already answers to @p name, by its
 * stored name or the one it is shown under, compared case-insensitively:
 * "Work" and "work" are one folder on some systems.
 */
auto GF_SHELL_EXPORT IsKeyDatabaseNameTaken(const QString& name,
                                            const QList<KeyDatabaseInfo>& infos)
    -> bool;

/**
 * @brief The first "<prefix> <n>" no database in @p infos is called, and, when
 * @p app_data_path is given, whose managed folder is not there already (a
 * removed database's, kept in the Recycle Bin).
 *
 * Not translated, deliberately: the name becomes a folder.
 */
auto GF_SHELL_EXPORT SuggestKeyDatabaseName(const QString& prefix,
                                            const QList<KeyDatabaseInfo>& infos,
                                            const QString& app_data_path = {})
    -> QString;

}  // namespace GpgFrontend
