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

#include <functional>

/// How this process meets its console and the requests to end it. Built into
/// the UI library.

namespace GpgFrontend::UI {

/**
 * @brief Write stdout and stderr to the console this process was started
 * from, where they go nowhere otherwise.
 *
 * A Windows GUI program has no console of its own, so `gpgfrontend -v` typed
 * into one printed nothing. A stream already sent somewhere (a file, a pipe)
 * keeps going there. Does nothing on other systems, where the streams are
 * always the starting terminal's.
 */
void GF_UI_EXPORT AttachParentConsole();

/**
 * @brief Turn the system's requests to end this process into a call to
 * @p on_request on @p context's thread.
 *
 * SIGTERM, SIGINT and SIGHUP on Unix: a session logging out, `kill`, a
 * terminal closing. A signal the process was told to ignore stays ignored.
 * After the first request each signal acts as it did before, so a second one
 * ends a process whose orderly shutdown is stuck. Windows has no such
 * signals for a GUI program; logging out reaches it as the session manager's
 * commit request instead, and this returns false there.
 *
 * @param context lives as long as the handler is wanted; its thread runs
 * @p on_request
 * @param on_request asks the application to leave
 * @return whether a handler was installed; false when one already is
 */
auto GF_UI_EXPORT InstallTerminationRequestHandler(
    QObject* context, std::function<void()> on_request) -> bool;

/**
 * @brief Undo InstallTerminationRequestHandler(): the signals act as before.
 */
void GF_UI_EXPORT RemoveTerminationRequestHandler();

/**
 * @brief End this process at once with @p code, running nothing more: no
 * destructor, no atexit handler, no flush.
 *
 * For a process that cannot unwind, such as one stopped inside a modal
 * dialog's loop. std::_Exit() is not that on Windows: it still runs every
 * library's detach code and static destructors.
 */
[[noreturn]] void GF_UI_EXPORT ExitImmediately(int code);

}  // namespace GpgFrontend::UI
