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

#include "KeyGroupRepository.h"

#include "core/function/CacheManager.h"
#include "core/function/openpgp/ChannelHandle.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/KeyNoteRepository.h"
#include "core/function/openpgp/helper/KeyDatabaseScopedCache.h"
#include "core/struct/cache_object/KeyGroupsCO.h"
#include "core/utils/GpgUtils.h"

namespace GpgFrontend {

namespace {

constexpr int kMinKeyGroupNameLength = 5;

}  // namespace

auto ValidateKeyGroupMetadata(const QString& name, const QString& email)
    -> KeyGroupMetadataProblem {
  if (name.trimmed().size() < kMinKeyGroupNameLength) {
    return KeyGroupMetadataProblem::kNameTooShort;
  }

  const auto trimmed_email = email.trimmed();
  if (trimmed_email.isEmpty()) return KeyGroupMetadataProblem::kNone;

  const auto at = trimmed_email.indexOf('@');
  if (at <= 0 || at == trimmed_email.size() - 1 ||
      trimmed_email.count('@') != 1 || trimmed_email.contains(' ')) {
    return KeyGroupMetadataProblem::kEmailMalformed;
  }

  return KeyGroupMetadataProblem::kNone;
}

// The translate() context keeps the desktop's: lupdate needs it spelled out
// at every call site.
auto DescribeKeyGroupMetadataProblem(KeyGroupMetadataProblem problem)
    -> QString {
  switch (problem) {
    case KeyGroupMetadataProblem::kNone:
      return {};

    case KeyGroupMetadataProblem::kNameTooShort:
      return QCoreApplication::translate(
          "GpgFrontend::UI::KeyGroupMetadataRules",
          "Name must contain at least five characters.");

    case KeyGroupMetadataProblem::kEmailMalformed:
      return QCoreApplication::translate(
          "GpgFrontend::UI::KeyGroupMetadataRules",
          "Email does not look like an address. Leave it empty if the group "
          "has none.");
  }

  return {};
}

KeyGroupRepository::KeyGroupRepository(int channel)
    : SingletonFunctionObject<KeyGroupRepository>(channel) {
  fetch_key_groups();
}

auto KeyGroupRepository::Fetch() -> QList<QSharedPointer<GpgKeyGroup>> {
  QMutexLocker locker(&mutex_);
  QList<QSharedPointer<GpgKeyGroup>> ret;
  for (const auto& node : key_groups_forest_) {
    ret.push_back(node->key_group);
  }
  return ret;
}

auto KeyGroupRepository::Remove(const QString& id) -> bool {
  {
    QMutexLocker locker(&mutex_);
    if (id.isEmpty() || !key_groups_forest_.contains(id)) return false;

    detach_key_group(id);
    flush_cache();
  }
  // The user's note goes with the group, as a key's does. Not under the lock:
  // the two stores never wait on each other.
  KeyNoteRepository::GetInstance(GetChannel()).RemoveNotes({id});
  return true;
}

auto KeyGroupRepository::detach_key_group(const QString& id)
    -> QList<GpgKeyGroupTreeNode*> {
  auto target_node = key_groups_forest_.value(id);
  if (target_node == nullptr) return {};
  auto* target = target_node.get();

  // Both loops iterate over copies: RemoveChildren() mutates the very
  // containers we are walking.
  const auto parents = target->parents;
  QList<GpgKeyGroupTreeNode*> former_parents;
  for (auto* parent : parents) {
    if (parent == target) continue;
    parent->RemoveChildren(target);
    former_parents.push_back(parent);
  }

  // Children keep a raw back-pointer to this node. Dropping the last shared
  // pointer below frees it, so the back-pointers have to go first.
  const auto children = target->children;
  for (auto* child : children) {
    if (child == target) continue;
    child->parents.removeAll(target);
  }
  target->children.clear();

  key_groups_forest_.remove(id);
  return former_parents;
}

auto KeyGroupRepository::Rename(const QString& id, const QString& name)
    -> bool {
  QMutexLocker locker(&mutex_);
  if (!key_groups_forest_.contains(id)) return false;

  const auto node = key_groups_forest_.value(id);
  if (ValidateKeyGroupMetadata(name, node->key_group->Email()) !=
      KeyGroupMetadataProblem::kNone) {
    return false;
  }

  // A new object, never the one handed out: see GpgKeyGroupTreeNode::key_group.
  auto key_group = SecureCreateSharedObject<GpgKeyGroup>(*node->key_group);
  key_group->SetName(name);
  node->key_group = key_group;
  persist_key_groups();
  return true;
}

auto KeyGroupRepository::UpdateMetadata(const QString& id, const QString& name,
                                        const QString& email,
                                        const QString& comment) -> bool {
  QMutexLocker locker(&mutex_);
  if (!key_groups_forest_.contains(id) ||
      ValidateKeyGroupMetadata(name, email) != KeyGroupMetadataProblem::kNone) {
    return false;
  }

  const auto node = key_groups_forest_.value(id);
  auto key_group = SecureCreateSharedObject<GpgKeyGroup>(*node->key_group);
  key_group->SetName(name);
  key_group->SetEmail(email);
  key_group->SetComment(comment);
  node->key_group = key_group;

  // Membership did not change, so a full FlushCache() (Apply() on every node
  // plus a keyring-wide revalidation) would be pure cost here.
  persist_key_groups();
  return true;
}

auto KeyGroupRepository::Contains(const QString& id, const QString& key_id)
    -> bool {
  QMutexLocker locker(&mutex_);
  if (!key_groups_forest_.contains(id)) return false;

  // GpgKeyGroupTreeNode::KeyIds() is direct membership only; it never
  // flattens nested groups.
  return key_groups_forest_.value(id)->KeyIds().contains(key_id);
}

auto KeyGroupRepository::IsAncestorOf(const QString& ancestor_id,
                                      const QString& descendant_id) -> bool {
  QMutexLocker locker(&mutex_);
  if (ancestor_id.isEmpty() || descendant_id.isEmpty()) return false;
  if (!key_groups_forest_.contains(descendant_id)) return false;

  // Iterative, with a visited set: GpgKeyGroupTreeNode::HasAncestor() recurses
  // without one and degrades badly on a wide DAG.
  QSet<GpgKeyGroupTreeNode*> seen;
  QList<GpgKeyGroupTreeNode*> pending;
  pending.push_back(key_groups_forest_.value(descendant_id).get());

  while (!pending.isEmpty()) {
    auto* node = pending.takeLast();
    if (node == nullptr || seen.contains(node)) continue;
    seen.insert(node);

    for (auto* parent : node->parents) {
      if (parent == nullptr) continue;
      if (parent->key_group != nullptr &&
          parent->key_group->ID() == ancestor_id) {
        return true;
      }
      pending.push_back(parent);
    }
  }

  return false;
}

auto KeyGroupRepository::CanAddKeyToKeyGroup(const QString& id,
                                             const QString& key_id) -> bool {
  QMutexLocker locker(&mutex_);
  if (!key_groups_forest_.contains(id) || key_id.isEmpty()) return false;
  if (key_id == id) return false;
  if (Contains(id, key_id)) return false;

  if (!IsKeyGroupID(key_id)) return true;

  // Nesting a group is only legal when it is not already an ancestor of the
  // target, which is what AddChildren() checks after the fact.
  if (!key_groups_forest_.contains(key_id)) return false;
  return !IsAncestorOf(key_id, id);
}

auto KeyGroupRepository::ParentsOf(const QString& id) -> QStringList {
  QMutexLocker locker(&mutex_);
  if (!key_groups_forest_.contains(id)) return {};

  QStringList ret;
  for (auto* parent : key_groups_forest_.value(id)->parents) {
    if (parent == nullptr || parent->key_group == nullptr) continue;
    ret.push_back(parent->key_group->ID());
  }
  return ret;
}

void KeyGroupRepository::fetch_key_groups() {
  QMutexLocker locker(&mutex_);
  key_groups_forest_.clear();
  auto json =
      LoadKeyDatabaseScopedCache(cm_, "kgs", ctx_.KeyDBId(), ctx_.KeyDBName());
  if (!json) return;

  auto key_groups = KeyGroupsCO(*json);

  for (const auto& key_group : key_groups.key_groups) {
    if (key_group.id.isEmpty()) continue;

    LOG_D() << "load raw key group:" << key_group.id
            << "key ids: " << key_group.key_ids;

    auto node =
        SecureCreateSharedObject<GpgKeyGroupTreeNode>(GpgKeyGroup{key_group});
      key_groups_forest_.insert(key_group.id, node);
  }

  build_gpg_key_group_tree();
  check_all_key_groups();
}

void KeyGroupRepository::persist_key_groups() {
  // A retired channel's copy was loaded before the Runtime that replaced it,
  // which has its own copy of the same database's entry by now. Work still
  // finishing here must not write the older one over it.
  if (IsRetiredChannelHandle(GetChannel())) {
    LOG_W() << "not persisting from a retired channel:" << GetChannel();
    return;
  }

  KeyGroupsCO key_groups;
  key_groups.key_db_name = ctx_.KeyDBName();

  for (const auto& node : key_groups_forest_) {
    if (node->key_group == nullptr) continue;
    LOG_D() << "persist key group: " << node->key_group->ID()
            << "key ids:" << node->key_group->KeyIds();
    key_groups.key_groups.push_back(node->key_group->ToCacheObject());
  }

  SaveKeyDatabaseScopedCache(cm_, "kgs", ctx_.KeyDBId(), ctx_.KeyDBName(),
                             key_groups.ToJson());
}

auto KeyGroupRepository::KeyGroup(const QString& id)
    -> QSharedPointer<GpgKeyGroup> {
  QMutexLocker locker(&mutex_);
  if (!key_groups_forest_.contains(id)) return nullptr;
  return key_groups_forest_.value(id)->key_group;
}

void KeyGroupRepository::check_key_group(
    const QSharedPointer<GpgKeyGroupTreeNode>& node,
    QSet<GpgKeyGroupTreeNode*>& checked) {
  // Marked before the walk: a nested group reached again through another path
  // has its answer already, and a ring (which AddChildren() refuses) could not
  // loop here either.
  if (node == nullptr || checked.contains(node.get())) return;
  checked.insert(node.get());

  for (const auto& key_id : node->KeyIds()) {
    assert(key_id != node->key_group->ID());
    if (key_id == node->key_group->ID()) continue;

    if (IsKeyGroupID(key_id)) {
      auto s_node = key_groups_forest_.value(key_id, nullptr);
      if (s_node == nullptr) continue;

      check_key_group(s_node, checked);

      if (s_node->disabled) {
        node->disabled = true;
        return;
      }

    } else {
      auto key = GpgKeyRepository::GetInstance(GetChannel()).GetKeyPtr(key_id);
      if (key == nullptr || !key->IsHasEncrCap()) {
        node->disabled = true;
        return;
      }
    }
  }
}

void KeyGroupRepository::check_all_key_groups() {
  for (const auto& node : key_groups_forest_) node->disabled = false;

  QSet<GpgKeyGroupTreeNode*> checked;
  for (const auto& node : key_groups_forest_) {
    check_key_group(node, checked);

    assert(node->key_group != nullptr);
    LOG_D() << "key group" << node->key_group->ID()
            << "ids: " << node->key_group->KeyIds()
            << "status: " << node->disabled;
  }

  // The answer goes on the group itself, so reading it later asks no engine.
  // A group already handed out is a snapshot others may be reading, as in
  // GpgKeyGroupTreeNode::Apply(): a changed answer goes on a copy.
  for (const auto& node : key_groups_forest_) {
    if (node->key_group->IsDisabled() == node->disabled) continue;
    auto stamped = SecureCreateSharedObject<GpgKeyGroup>(*node->key_group);
    stamped->SetDisabled(node->disabled);
    node->key_group = stamped;
  }
}

auto KeyGroupRepository::FlushCache() -> bool {
  QMutexLocker locker(&mutex_);
  flush_cache();
  return true;
}

void KeyGroupRepository::flush_cache() {
  for (const auto& node : key_groups_forest_.values()) {
    node->Apply();
  }

  check_all_key_groups();
  persist_key_groups();
}

void KeyGroupRepository::build_gpg_key_group_tree() {
  for (const auto& node : key_groups_forest_) {
    LOG_D() << "load key group: " << node->key_group->ID()
            << "ids: " << node->key_group->KeyIds();
    for (const auto& key_id : node->key_group->KeyIds()) {
      if (!IsKeyGroupID(key_id) || !key_groups_forest_.contains(key_id)) {
        continue;
      }

      auto target = key_groups_forest_.value(key_id);
      if (!node->AddChildren(target.get())) {
        LOG_E() << "found ring in key groups relations, key group:"
                << node->key_group->ID() << "child: " << key_id;
        continue;
      }
    }
    node->Apply();
  }
}

void KeyGroupRepository::AddKeyGroup(const GpgKeyGroup& key_group) {
  QMutexLocker locker(&mutex_);
  auto node = SecureCreateSharedObject<GpgKeyGroupTreeNode>(key_group);

  // Overwriting the map entry alone would free the old node while its parents
  // and children still point at it.
  QList<GpgKeyGroupTreeNode*> former_parents;
  if (key_groups_forest_.contains(node->key_group->ID())) {
    LOG_W() << "replacing key group with the same id:" << node->key_group->ID();
    former_parents = detach_key_group(node->key_group->ID());
  }

  key_groups_forest_.insert(node->key_group->ID(), node);
  LOG_D() << "add new key group" << key_group.ID()
          << "key ids:" << key_group.KeyIds();

  for (const auto& key_id : node->key_group->KeyIds()) {
    if (!IsKeyGroupID(key_id) || !key_groups_forest_.contains(key_id)) continue;

    auto target = key_groups_forest_.value(key_id);
    node->AddChildren(target.get());
  }
  for (auto* parent : former_parents) parent->AddChildren(node.get());
  node->Apply();
  flush_cache();
}

auto KeyGroupRepository::AddKey2KeyGroup(const QString& id,
                                         const GpgAbstractKeyPtr& key) -> bool {
  QMutexLocker locker(&mutex_);
  if (key == nullptr || !key_groups_forest_.contains(id)) return false;
  auto key_group = key_groups_forest_.value(id);

  if (key->KeyType() != GpgAbstractKeyType::kGPG_KEYGROUP) {
    auto ret = key_group->AddNonKeyGroupKey(key);
    if (ret) flush_cache();
    return ret;
  }

  if (!key_groups_forest_.contains(key->ID())) {
    LOG_E() << "try adding invalid key group id:" << key->ID();
    return false;
  }

  auto s_key_group = key_groups_forest_.value(key->ID());
  auto ret = key_group->AddChildren(s_key_group.get());
  if (ret) flush_cache();
  return ret;
}

auto KeyGroupRepository::RemoveKeyFromKeyGroup(const QString& id,
                                               const QString& key_id) -> bool {
  QMutexLocker locker(&mutex_);
  if (!key_groups_forest_.contains(id)) return false;
  auto key_group = key_groups_forest_.value(id);

  if (!IsKeyGroupID(key_id)) {
    LOG_D() << "removing non key group id" << key_id << "form key group" << id;
    key_group->RemoveNonKeyGroupKey(key_id);
    flush_cache();
    return true;
  }

  if (!key_groups_forest_.contains(key_id)) {
    LOG_E() << "try remove invalid key group id:" << key_id;
    return false;
  }

  auto s_key_group = key_groups_forest_.value(key_id);
  auto ret = key_group->RemoveChildren(s_key_group.get());
  if (ret) flush_cache();
  return ret;
}

GpgKeyGroupTreeNode::GpgKeyGroupTreeNode(GpgKeyGroup kg)
    : key_group(SecureCreateSharedObject<GpgKeyGroup>(kg)) {
  for (const auto& key_id : key_group->KeyIds()) {
    if (!IsKeyGroupID(key_id)) {
      non_key_group_ids.push_back(key_id);
    }
  }
}

void GpgKeyGroupTreeNode::Apply() {
  auto key_ids = KeyIds();
  if (key_group->KeyIds() == key_ids) return;

  auto updated = SecureCreateSharedObject<GpgKeyGroup>(*key_group);
  updated->SetKeyIds(std::move(key_ids));
  key_group = updated;
}

auto GpgKeyGroupTreeNode::AddNonKeyGroupKey(const GpgAbstractKeyPtr& key)
    -> bool {
  if (key->KeyType() == GpgAbstractKeyType::kGPG_KEYGROUP ||
      non_key_group_ids.contains(key->ID())) {
    return false;
  }
  non_key_group_ids.push_back(key->ID());
  non_key_group_ids.removeDuplicates();
  Apply();
  return true;
}

auto GpgKeyGroupTreeNode::HasAncestor(GpgKeyGroupTreeNode* target) -> bool {
  // Iterative with a visited set: recursing into every parent walks a shared
  // ancestor once per path to it, which doubles with each diamond level.
  QSet<GpgKeyGroupTreeNode*> seen;
  QList<GpgKeyGroupTreeNode*> pending = parents;
  while (!pending.isEmpty()) {
    auto* node = pending.takeLast();
    if (node == nullptr || seen.contains(node)) continue;
    if (node == target) return true;
    seen.insert(node);
    pending.append(node->parents);
  }
  return false;
}

auto GpgKeyGroupTreeNode::AddChildren(GpgKeyGroupTreeNode* target) -> bool {
  if (target == this || children.contains(target) || HasAncestor(target)) {
    return false;
  }

  children.push_back(target);
  target->parents.push_back(this);
  Apply();
  return true;
}

auto GpgKeyGroupTreeNode::RemoveChildren(GpgKeyGroupTreeNode* target) -> bool {
  if (!children.contains(target)) return false;
  children.removeAll(target);
  target->parents.removeAll(this);
  Apply();
  return true;
}

auto GpgKeyGroupTreeNode::RemoveNonKeyGroupKey(const QString& key) -> bool {
  if (!non_key_group_ids.contains(key)) return false;
  non_key_group_ids.removeAll(key);
  Apply();
  return true;
}

auto KeyGroupRepository::IsKeyGroupDisabled(const QString& id) -> bool {
  QMutexLocker locker(&mutex_);
  if (!key_groups_forest_.contains(id)) return false;
  auto node = key_groups_forest_.value(id);
  return node->disabled;
}

auto GpgKeyGroupTreeNode::KeyIds() const -> QStringList {
  QStringList ret;
  for (const auto& child : children) {
    ret.push_back(child->key_group->ID());
  }
  ret.append(non_key_group_ids);
  return ret;
}
}  // namespace GpgFrontend