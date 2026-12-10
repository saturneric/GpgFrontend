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

// Whether gfpipe may ask with the desktop's prompt. Plain C++17 with no Qt,
// like PipeHost.h, so that gfpipe and the tests can both use it.

namespace GpgFrontend {

/**
 * @brief Whether gfpipe runs inside a terminal multiplexer: tmux (@p tmux,
 * the TMUX variable) or GNU screen (@p sty, the STY variable).
 *
 * Such a shell keeps the environment it was started with, a desktop's
 * DISPLAY included, while the person typing may have reattached to it from
 * anywhere, over SSH too. Nothing tells where they are now; the terminal they
 * type in is the one place sure to reach them.
 */
inline auto PipeInMultiplexer(const char* tmux, const char* sty) -> bool {
  const auto set = [](const char* value) {
    return value != nullptr && *value != '\0';
  };
  return set(tmux) || set(sty);
}

/**
 * @brief Whether gfpipe may ask with the desktop's own prompt.
 *
 * Only when there is a desktop (@p display or @p wayland_display, the
 * variables of those names), gfpipe was not started over SSH
 * (@p ssh_connection) and not in a terminal multiplexer (@p multiplexed, see
 * PipeInMultiplexer()). Over SSH nobody need be at the screen: the system
 * prompt goes to the desktop's seat through the session bus, not to a
 * forwarded display, and would wait there while the terminal prompt that
 * works is never tried. A null or empty value is a variable not set.
 */
inline auto PipeGuiSession(const char* display, const char* wayland_display,
                           const char* ssh_connection, bool multiplexed)
    -> bool {
  const auto set = [](const char* value) {
    return value != nullptr && *value != '\0';
  };
  if (set(ssh_connection) || multiplexed) return false;
  return set(display) || set(wayland_display);
}

}  // namespace GpgFrontend
