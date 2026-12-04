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

namespace GpgFrontend::UI {

/**
 * @brief Leave the application, either for good or to come straight back.
 *
 * @param code 0 to exit outright, otherwise the restart code the launcher
 *             reads back from the event loop
 */
void GF_UI_EXPORT RestartApplication(int code);

/**
 * @brief Route UISignalStation::SignalRestartApplication into
 * RestartApplication(). Idempotent.
 */
void GF_UI_EXPORT InstallRestartHandler();

/**
 * @brief Give every main window's unsaved tabs their save prompt.
 *
 * For a restart asked for from outside the main window (a module), which
 * would otherwise leave without one.
 *
 * @return false when the user cancelled
 */
auto GF_UI_EXPORT MaybeSaveOpenDocuments() -> bool;

}  // namespace GpgFrontend::UI
