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

#include "shell/rules/KeyGroupRules.h"

#include "core/function/openpgp/KeyCategoryRepository.h"
#include "core/function/openpgp/KeyGroupRepository.h"
#include "core/model/GpgAbstractKey.h"
#include "shell/present/KeyPresentation.h"

namespace GpgFrontend::Shell {

auto CanJoinKeyGroup(int channel, const QString& group_id,
                     const GpgAbstractKey* key) -> bool {
  if (key == nullptr || !key->IsHasEncrCap()) return false;
  return KeyGroupRepository::GetInstance(channel).CanAddKeyToKeyGroup(
      group_id, key->ID());
}

namespace {

/// Take @p key_id out of every category the user made.
void RemoveFromCustomCategories(int channel, const QString& key_id) {
  auto& categories = KeyCategoryRepository::GetInstance(channel);
  for (const auto& category : categories.Fetch()) {
    if (!category.builtin && category.key_ids.contains(key_id)) {
      categories.RemoveKeyFromCategory(category.id, key_id);
    }
  }
}

}  // namespace

auto DeleteKeyGroup(int channel, const QString& group_id) -> bool {
  if (!KeyGroupRepository::GetInstance(channel).Remove(group_id)) return false;
  RemoveFromCustomCategories(channel, group_id);
  return true;
}

auto KeyGroupParentNames(int channel, const QString& group_id) -> QStringList {
  auto& groups = KeyGroupRepository::GetInstance(channel);
  QStringList names;
  for (const auto& parent_id : groups.ParentsOf(group_id)) {
    const auto parent = groups.KeyGroup(parent_id);
    names << (parent != nullptr ? parent->Name() : parent_id);
  }
  return names;
}

void ForgetDeletedKeyGroups(int channel, const GpgAbstractKeyPtrList& keys) {
  auto& groups = KeyGroupRepository::GetInstance(channel);
  for (const auto& key : keys) {
    if (key == nullptr || key->KeyType() != GpgAbstractKeyType::kGPG_KEYGROUP) {
      continue;
    }
    // Still there: its deletion failed, and its places stay.
    if (groups.KeyGroup(key->ID()) != nullptr) continue;
    RemoveFromCustomCategories(channel, key->ID());
  }
}

auto KeyGroupParentNames(int channel, const GpgAbstractKeyPtrList& keys)
    -> QStringList {
  QSet<QString> deleted;
  for (const auto& key : keys) {
    if (key != nullptr) deleted.insert(key->ID());
  }

  auto& groups = KeyGroupRepository::GetInstance(channel);
  QStringList names;
  QSet<QString> named;
  for (const auto& key : keys) {
    if (key == nullptr || key->KeyType() != GpgAbstractKeyType::kGPG_KEYGROUP) {
      continue;
    }
    for (const auto& parent_id : groups.ParentsOf(key->ID())) {
      if (deleted.contains(parent_id) || named.contains(parent_id)) continue;
      named.insert(parent_id);
      const auto parent = groups.KeyGroup(parent_id);
      names << (parent != nullptr ? parent->Name() : parent_id);
    }
  }
  return names;
}

// The translate() context is spelled out at every call site on purpose:
// lupdate is a static parser, and a constant would drop these strings from
// the .ts files. It is the desktop's, where the words were first, so their
// translations stay.

auto DescribeKeyGroupDeletion(const QString& name,
                              const QStringList& parent_names, bool note)
    -> QString {
  auto ret = QCoreApplication::translate(
                 "GpgFrontend::UI::KeyGroupMetadataRules",
                 "Delete the key group \"%1\"?\n\nThe group is removed. The "
                 "keys in it are not touched and stay in your keyring.")
                 .arg(name);

  if (const auto parents = DescribeKeyGroupDeletionParents(parent_names);
      !parents.isEmpty()) {
    ret += "\n\n" + parents;
  }
  if (note) ret += "\n\n" + DescribeNoteDeletion(true, false);

  return ret;
}

auto DescribeKeyGroupDeletionParents(const QStringList& parent_names)
    -> QString {
  if (parent_names.isEmpty()) return {};
  return QCoreApplication::translate(
             "GpgFrontend::UI::KeyGroupMetadataRules",
             "It is also a member of: %1. Those groups will lose it.")
      .arg(parent_names.join(", "));
}

}  // namespace GpgFrontend::Shell
