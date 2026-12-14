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

#include "shell/rules/KeyTableEmptyState.h"

namespace GpgFrontend::UI {

// Why a table is empty is the shell's rule, which the phone's key list follows
// too; only the words are the desktop's.
using Shell::ClassifyKeyTableEmptyState;
using Shell::KeyTableEmptyReason;

/**
 * @brief The message to draw over an empty table.
 *
 * @param reason as returned by ClassifyKeyTableEmptyState()
 * @param keyword current search term, interpolated into the no-match message
 * @return a translated message, or an empty string for kNotEmpty
 */
auto GF_UI_EXPORT DescribeKeyTableEmptyState(KeyTableEmptyReason reason,
                                             const QString& keyword) -> QString;

}  // namespace GpgFrontend::UI
