/**
 * Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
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

#include <QString>
#include <functional>

#include "shot/battle/prim/Battle.h"

/**
 * @file Modules.h
 * @brief The user's moves on what the modules add: switching one off and on,
 *        the OpenPGP structure inspector, and an e-mail's security state.
 */

namespace GpgFrontend::Screenshot::Prim {

inline constexpr auto kInspectModule =
    "com.bktus.gpgfrontend.module.pgp_inspect";

/**
 * @brief In Advanced > Open Module Controller, activate or deactivate
 *        @p module_id: its status says so before the controller closes.
 */
auto SetModuleActive(Battle& b, const QString& module_id, bool on) -> bool;

/**
 * @brief Run @p open, which brings up the OpenPGP structure inspector, and
 *        close it again.
 * @return the rows of its packet tree, nested ones too, and its labels,
 *         one per line; empty when it did not come
 */
auto InspectorText(Battle& b, const std::function<void()>& open) -> QString;

/// What the current e-mail tab says of its signature and encryption.
auto EmailSecurity(const Battle& b) -> QString;

}  // namespace GpgFrontend::Screenshot::Prim
