/*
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

#include "core/typedef/GFTypedef.h"

namespace GpgFrontend {

/**
 * @brief The engine that uses smart cards. A card answers one program at a
 * time, and GnuPG keeps it for as long as its agent runs, so it is one or the
 * other.
 *
 * The user's choice (SettingItems::kSmartCardEngine) where both engines are
 * here; else the one that is.
 */
auto GF_CORE_EXPORT SmartCardEngine() -> OpenPGPEngine;

/// Whether the user can choose it: both engines are here.
auto GF_CORE_EXPORT CanChooseSmartCardEngine() -> bool;

/// Record the user's choice. ApplySmartCardEngine() puts it into effect.
void GF_CORE_EXPORT SetSmartCardEngine(OpenPGPEngine engine);

/**
 * @brief Have the GnuPG agents take or let go of smart cards, as
 * SmartCardEngine() says now (GpgContext::UpdateSmartCardRole()). The rPGP
 * engine asks every time it uses one.
 *
 * It starts agents, which takes a moment: not for the interface's own thread.
 *
 * @return false when an agent could not be started again
 */
auto GF_CORE_EXPORT ApplySmartCardEngine() -> bool;

}  // namespace GpgFrontend
