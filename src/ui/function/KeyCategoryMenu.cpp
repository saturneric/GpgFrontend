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

#include "KeyCategoryMenu.h"

#include "core/function/openpgp/ChannelHandle.h"
#include "core/function/openpgp/KeyCategoryRepository.h"
#include "shell/rules/KeyCategoryRules.h"
#include "ui/UISignalStation.h"
#include "ui/dialog/KeyCategoryEditDialog.h"
#include "ui/widgets/KeyList.h"

namespace GpgFrontend::UI {

void PopulateKeyCategoryMenu(QMenu* menu, int channel,
                             const QString& current_tab_id,
                             const QStringList& key_ids, KeyList* key_list,
                             QWidget* owner, const KeyCategoryMenuTexts& texts,
                             const std::function<void()>& on_changed) {
  if (menu == nullptr) return;
  menu->clear();

  menu->setDisabled(key_ids.isEmpty());
  if (key_ids.isEmpty()) return;

  auto& repo = KeyCategoryRepository::GetInstance(channel);

  const auto database_id = LookupChannelHandle(channel).database_id;
  const auto live_channel = [channel, database_id]() -> int {
    if (!IsRetiredChannelHandle(channel)) return channel;
    return database_id.isEmpty() ? -1 : ResolveDatabaseHandle(database_id);
  };
  const auto changed = [on_changed]() {
    emit UISignalStation::GetInstance() -> SignalKeyCategoriesChanged();
    if (on_changed) on_changed();
  };

  // When viewing a custom category tab, offer to remove the keys from it.
  if (IsCustomCategoryId(current_tab_id)) {
    const bool any_member = std::any_of(
        key_ids.cbegin(), key_ids.cend(),
        [&](const QString& id) { return repo.Contains(current_tab_id, id); });
    if (any_member) {
      auto* remove_act = menu->addAction(texts.remove_from_tab);
      QObject::connect(remove_act, &QAction::triggered, owner, [=]() {
        const auto target = live_channel();
        if (target < 0) return;
        auto& r = KeyCategoryRepository::GetInstance(target);
        for (const auto& id : key_ids) {
          r.RemoveKeyFromCategory(current_tab_id, id);
        }
        changed();
      });
      menu->addSeparator();
    }
  }

  for (const auto& c : repo.Fetch()) {
    if (c.builtin) continue;  // built-in tabs are not repository categories

    const auto category_id = c.id;
    const bool all_members = std::all_of(
        key_ids.cbegin(), key_ids.cend(),
        [&](const QString& id) { return repo.Contains(category_id, id); });

    auto* act = menu->addAction(c.name);
    act->setCheckable(true);
    act->setChecked(all_members);
    QObject::connect(act, &QAction::triggered, owner, [=](bool checked) {
      const auto target = live_channel();
      if (target < 0) return;
      auto& r = KeyCategoryRepository::GetInstance(target);
      for (const auto& id : key_ids) {
        if (checked) {
          r.AddKey2Category(category_id, id);
        } else {
          r.RemoveKeyFromCategory(category_id, id);
        }
      }
      changed();
    });
  }

  menu->addSeparator();
  auto* new_act = menu->addAction(texts.new_category);
  QObject::connect(new_act, &QAction::triggered, owner, [=]() {
    const auto target = live_channel();
    if (target < 0) return;
    auto* dialog = new KeyCategoryEditDialog(
        target, {}, key_ids, key_list->GetCategoryColors(), owner);
    if (on_changed) {
      QObject::connect(dialog, &KeyCategoryEditDialog::SignalSaved, owner,
                       [on_changed](const QString&) { on_changed(); });
    }
    dialog->show();
  });
}

}  // namespace GpgFrontend::UI
