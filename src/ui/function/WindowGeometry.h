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
 * @brief Shrink and nudge @p rect until it sits inside @p available.
 *
 * A restored window geometry is only as trustworthy as the display layout it
 * was saved under: a monitor that was unplugged, or a resolution that shrank,
 * leaves a stored rect that is partly or wholly off screen. Clamped to 95% of
 * the available area rather than 100% so a maximised-looking window still
 * shows its edges.
 *
 * Pure, so every clamp and nudge is assertable without a screen.
 *
 * @param rect the geometry to correct
 * @param available the screen area it must fit inside
 * @return a rect no larger than 95% of @p available and fully inside it
 */
auto GF_UI_EXPORT ClampRectToAvailableGeometry(QRect rect,
                                               const QRect& available) -> QRect;

/**
 * @brief The available area of the screen @p widget is on.
 *
 * Falls back to the primary screen, and to 1024x768 when there is no screen
 * at all, so a window is never placed against an empty rect.
 *
 * @param widget the widget whose screen counts; may be null
 * @return the screen's available geometry
 */
auto GF_UI_EXPORT AvailableGeometryOf(QWidget* widget) -> QRect;

/**
 * @brief Where @p parent's window is on screen, frame excluded, as a window
 * opened over it is placed against it.
 *
 * @param parent the parent widget; may be null
 * @return the window's rect in global coordinates, or a null rect without one
 */
auto GF_UI_EXPORT ParentWindowRect(QWidget* parent) -> QRect;

/**
 * @brief Where a window of @p size opens when nothing says otherwise: over its
 * parent's window, nudged down and to the right so it is not mistaken for part
 * of it, or in the middle of the screen without a parent; always on
 * @p available.
 *
 * Dialogs, wizards and the main windows all place themselves through this.
 * Pure, so the placement is assertable without a screen.
 *
 * @param size the window's size; a side of 0 or less counts as 100
 * @param parent ParentWindowRect() of its parent; null for none
 * @param available the screen area it must fit inside
 * @return the window's geometry
 */
auto GF_UI_EXPORT CenteredWindowRect(QSize size, const QRect& parent,
                                     const QRect& available) -> QRect;

/**
 * @brief A saved geometry made fit to open again.
 *
 * Never smaller than @p minimum: a saved size belongs to whatever the window
 * looked like when it was last closed, which may be an older release with
 * fewer fields; below the minimum a layout stops honouring spacing and the
 * widgets are drawn over each other. The position is the user's choice, the
 * size only a preference. Then clamped onto @p available.
 *
 * @param saved the geometry as it was saved
 * @param minimum the least the window's contents need now
 * @param available the screen area it must fit inside
 * @return the geometry to open with
 */
auto GF_UI_EXPORT RestoredWindowRect(QRect saved, const QSize& minimum,
                                     const QRect& available) -> QRect;

/**
 * @brief The geometry the dialog or wizard named @p name was last closed
 * with, frame excluded, as setGeometry() takes it.
 *
 * @param name the window's name; an unnamed window keeps nothing
 * @return the geometry, or nothing when none was saved
 */
auto GF_UI_EXPORT LoadDialogGeometry(const QString& name)
    -> std::optional<QRect>;

/**
 * @brief Keep @p rect as the geometry of the dialog or wizard named @p name,
 * for LoadDialogGeometry().
 *
 * @param name the window's name; nothing is kept for an unnamed window
 * @param rect its geometry(), frame excluded: the frame's corner would make
 * it creep up by a title bar on every open
 */
void GF_UI_EXPORT SaveDialogGeometry(const QString& name, const QRect& rect);

}  // namespace GpgFrontend::UI
