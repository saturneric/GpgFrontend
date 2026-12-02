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
 * @brief Ask to leave the application, either for good or to come straight
 * back.
 *
 * May return without leaving, and may leave later:
 * - a deep restart is refused in a temporary profile, which a new process
 *   would lose, and the user is told so;
 * - while key database changes are being applied, it waits for them and then
 *   asks again;
 * - for a profile opened from a file, the user is first asked whether to write
 *   the changes back, and the leave follows that answer, possibly after a
 *   progress dialog.
 *
 * Leaving always goes back out through the event loop (LeaveApplication()),
 * so the launcher shuts the core and the profile down in order; nothing calls
 * std::exit(). Unsaved tabs are not asked about here: a caller outside the
 * main window asks MaybeSaveOpenDocuments() first.
 *
 * @param code 0 to exit outright, otherwise the restart code the launcher
 *             reads back from the event loop
 */
void GF_UI_EXPORT RestartApplication(int code);

/**
 * @brief Leave the event loop with @p code at once, and remember it.
 *
 * QCoreApplication::exit() is lost while no event loop runs, as during
 * startup; the launcher asks PendingApplicationExit() before it brings the
 * main window up.
 *
 * @param code the event loop's return code
 */
void GF_UI_EXPORT LeaveApplication(int code);

/**
 * @brief The code a LeaveApplication() asked for, until it is cleared.
 */
auto GF_UI_EXPORT PendingApplicationExit() -> std::optional<int>;

/**
 * @brief Forget a leave that has been acted on.
 */
void GF_UI_EXPORT ClearPendingApplicationExit();

/**
 * @brief Give every main window's unsaved tabs their save prompt.
 *
 * For a restart asked for from outside the main window (a module, the
 * environment guard), which would otherwise leave without one.
 *
 * @return false when the user cancelled
 */
auto GF_UI_EXPORT MaybeSaveOpenDocuments() -> bool;

/**
 * @brief Route UISignalStation::SignalRestartApplication into
 * RestartApplication(). Idempotent.
 */
void GF_UI_EXPORT InstallRestartHandler();

}  // namespace GpgFrontend::UI
