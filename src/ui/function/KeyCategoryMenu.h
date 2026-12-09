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

class KeyList;

/**
 * @brief The words of a key category menu, translated by the window that owns
 * it, so each window keeps its own translations.
 */
struct KeyCategoryMenuTexts {
  QString remove_from_tab;  ///< removes the keys from the category shown
  QString new_category;     ///< opens the dialog for a new category
};

/**
 * @brief Fill @p menu with the categories @p key_ids can be put in.
 *
 * Offers "remove from this category" when @p current_tab_id is a custom
 * category holding any of the keys, one checkable entry per custom category
 * (checked when every key is in it) and a new-category entry. The channel is
 * looked up again when an entry is chosen: a reload of the key databases can
 * land while the menu or a prompt is open, and the channel it was filled from
 * is then reclaimed. The same database is found again by id; nothing happens
 * when it is gone.
 *
 * @param menu the menu to clear and fill; disabled when @p key_ids is empty
 * @param channel the key database the keys are in
 * @param current_tab_id the category tab the key list shows
 * @param key_ids the keys the entries act on
 * @param key_list where the colours already in use are read from
 * @param owner context of the connections and parent of the dialog
 * @param texts the entries' words
 * @param on_changed called after a membership changed or a category was
 * created; may be empty
 */
void GF_UI_EXPORT PopulateKeyCategoryMenu(
    QMenu* menu, int channel, const QString& current_tab_id,
    const QStringList& key_ids, KeyList* key_list, QWidget* owner,
    const KeyCategoryMenuTexts& texts, const std::function<void()>& on_changed);

}  // namespace GpgFrontend::UI
