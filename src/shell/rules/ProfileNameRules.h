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

namespace GpgFrontend::Shell {

/// The longest profile name either interface takes.
inline constexpr int kMaxProfileNameLength = 64;

/// Why a profile name is refused.
enum class ProfileNameProblem { kNone, kEmpty, kTooLong, kTaken };

/**
 * @brief Whether @p name (trimmed) may name a profile: not empty, at most
 * kMaxProfileNameLength characters, and none of @p taken, ignoring case. An
 * interface with no list to hand passes none.
 */
auto GF_SHELL_EXPORT CheckProfileName(const QString& name,
                                      const QStringList& taken = {})
    -> ProfileNameProblem;

/**
 * @brief The file name a profile called @p display_name is offered to be
 * exported as: its name in lower case, words joined by dashes, without what a
 * filesystem does not take (SanitiseFileNameField()), and the package
 * extension. "profile" when nothing of the name is left.
 */
auto GF_SHELL_EXPORT ProfilePackageFileName(const QString& display_name)
    -> QString;

}  // namespace GpgFrontend::Shell
