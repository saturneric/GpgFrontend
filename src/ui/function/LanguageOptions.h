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
 * @brief Fill @p box with the interface languages the build ships.
 *
 * "System Default" is pinned at index 0 and carries an empty key, the rest
 * follow sorted by their native name (AvailableUILanguages()). Every entry
 * keeps its locale key as item data, so callers read the choice back with
 * currentData() instead of matching on the display text.
 *
 * @param box combo box to fill, cleared first
 * @param current_lang locale key to preselect, empty or unknown selects the
 *                     system default
 */
void GF_UI_EXPORT PopulateLanguageComboBox(QComboBox* box,
                                           const QString& current_lang);

}  // namespace GpgFrontend::UI
