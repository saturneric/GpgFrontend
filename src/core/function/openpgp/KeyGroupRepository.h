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

#include "core/function/CacheManager.h"
#include "core/function/basic/GpgFunctionObject.h"
#include "core/function/openpgp/OpenPGPContext.h"
#include "core/model/GpgKeyGroup.h"
#include "core/typedef/GpgTypedef.h"

namespace GpgFrontend {

/// What is wrong with a key group's name and email, if anything.
enum class KeyGroupMetadataProblem {
  kNone,           ///< the metadata is usable
  kNameTooShort,   ///< the name is blank or shorter than the minimum
  kEmailMalformed  ///< an email was given but does not look like one
};

/**
 * @brief Check the metadata a user typed for a key group, as every surface
 * that makes or edits one does.
 *
 * Leading and trailing spaces do not count towards the name length (at least
 * five characters), and an empty email is allowed.
 *
 * @param name display name
 * @param email email address, may be empty
 * @return the first problem found, or kNone
 */
auto GF_CORE_EXPORT ValidateKeyGroupMetadata(const QString& name,
                                             const QString& email)
    -> KeyGroupMetadataProblem;

/**
 * @brief The message to show for a metadata problem.
 *
 * @param problem as returned by ValidateKeyGroupMetadata()
 * @return a translated message, or an empty string for kNone
 */
auto GF_CORE_EXPORT
DescribeKeyGroupMetadataProblem(KeyGroupMetadataProblem problem) -> QString;

/**
 * @brief A node in the key group dependency tree.
 *
 * Each node wraps a GpgKeyGroup and tracks its parent and child nodes in the
 * group hierarchy. A node may also hold individual GPG key IDs that belong
 * to this group but are not themselves key groups.
 */
struct GF_CORE_EXPORT GpgKeyGroupTreeNode {
  // Parent nodes in the key group hierarchy.
  QList<GpgKeyGroupTreeNode*> parents;
  // Child nodes in the key group hierarchy.
  QList<GpgKeyGroupTreeNode*> children;
  // The key group this node represents. Handed out by Fetch() and KeyGroup()
  // and read without the lock, so it is never changed in place: a change
  // replaces it with a new object.
  QSharedPointer<GpgKeyGroup> key_group;

  // Individual key IDs that belong to this group but are not key groups.
  QStringList non_key_group_ids;
  // True if this key group cannot be encrypted to: a member key is missing or
  // cannot encrypt, or a nested group is disabled.
  bool disabled = false;

  /**
   * @brief Construct an empty node with no key group.
   */
  GpgKeyGroupTreeNode() = default;

  /**
   * @brief Construct a tree node for the given key group.
   *
   * @param kg key group to wrap
   */
  explicit GpgKeyGroupTreeNode(GpgKeyGroup kg);

  /**
   * @brief Resolve and apply the key group's member list from the current
   * keyring.
   */
  void Apply();

  /**
   * @brief Add an individual key (not a key group) to this node.
   *
   * @param key abstract key pointer to add
   * @return true if the key was added, false if it was already present
   */
  auto AddNonKeyGroupKey(const GpgAbstractKeyPtr& key) -> bool;

  /**
   * @brief Return whether @p target is an ancestor of this node in the
   * hierarchy.
   *
   * Walks the parents once each, so a wide diamond-shaped hierarchy costs
   * as much as it has nodes.
   *
   * @param target node to test
   * @return true if @p target is a direct or indirect parent
   */
  auto HasAncestor(GpgKeyGroupTreeNode* target) -> bool;

  /**
   * @brief Add @p target as a child of this node.
   *
   * @param target child node to add
   * @return true if added, false if @p target is already a child or would
   * create a cycle
   */
  auto AddChildren(GpgKeyGroupTreeNode* target) -> bool;

  /**
   * @brief Remove @p target from this node's children.
   *
   * @param target child node to remove
   * @return true if the child was found and removed, false if not present
   */
  auto RemoveChildren(GpgKeyGroupTreeNode* target) -> bool;

  /**
   * @brief Remove an individual key from this node's non-group key list.
   *
   * @param key key ID string to remove
   * @return true if the key was found and removed
   */
  auto RemoveNonKeyGroupKey(const QString& key) -> bool;

  /**
   * @brief Return the combined list of all key IDs belonging to this node.
   *
   * Includes both individual keys and the resolved keys of child groups.
   *
   * @return list of key ID strings
   */
  [[nodiscard]] auto KeyIds() const -> QStringList;
};

/**
 * @brief Singleton repository for managing GPG key groups on a given channel.
 *
 * Key groups are named collections of keys (and other key groups). This
 * repository loads groups from the durable cache, maintains a dependency tree,
 * and persists changes back to the cache.
 *
 * Every public function takes the repository's lock, so a refresh on a task
 * runner and a page reading the groups on the interface thread never walk the
 * tree while the other rebuilds it. The GpgKeyGroup objects handed out are
 * shared, not copied.
 */
class GF_CORE_EXPORT KeyGroupRepository
    : public SingletonFunctionObject<KeyGroupRepository> {
 public:
  /// Belongs to one key database's context: released with its channel once
  /// that channel is retired and nothing holds it any more.
  static constexpr bool kEngineScoped = true;

  /**
   * @brief Construct the repository for the given singleton channel.
   *
   * @param channel singleton channel identifier
   */
  explicit KeyGroupRepository(
      int channel = SingletonFunctionObject::GetDefaultChannel());

  /**
   * @brief Return all key groups known to this channel.
   *
   * @return list of shared pointers to all GpgKeyGroup objects
   */
  auto Fetch() -> QList<QSharedPointer<GpgKeyGroup>>;

  /**
   * @brief Flush the key group cache, reloading from persistent storage on the
   * next Fetch().
   *
   * @return true if the cache was flushed successfully
   */
  auto FlushCache() -> bool;

  /**
   * @brief Add a new key group to the repository and persist it.
   *
   * A group whose id is already known replaces the stored one: the old node
   * is detached first, and the groups that held it as a member hold the new
   * one instead.
   *
   * @param group key group to add
   */
  void AddKeyGroup(const GpgKeyGroup& group);

  /**
   * @brief Add a key to an existing key group.
   *
   * @param id key group identifier
   * @param key abstract key pointer to add
   * @return true if the key was added, false if the group was not found or the
   * key is already a member
   */
  auto AddKey2KeyGroup(const QString& id, const GpgAbstractKeyPtr& key) -> bool;

  /**
   * @brief Remove a key from an existing key group.
   *
   * @param id key group identifier
   * @param key_id key ID to remove
   * @return true if the key was removed, false if the group or key was not
   * found
   */
  auto RemoveKeyFromKeyGroup(const QString& id, const QString& key_id) -> bool;

  /**
   * @brief Delete the key group with the given identifier.
   *
   * The group is detached from every parent and from every child before it is
   * dropped, so no surviving node keeps a pointer to it. Member keys are not
   * touched; only the grouping is removed.
   *
   * @param id key group identifier to remove
   * @return true if the group existed and was removed
   */
  auto Remove(const QString& id) -> bool;

  /**
   * @brief Replace the display name of a key group.
   *
   * @param id key group identifier
   * @param name new display name, checked as ValidateKeyGroupMetadata() does
   * @return true if the group was found and renamed
   */
  auto Rename(const QString& id, const QString& name) -> bool;

  /**
   * @brief Replace all display fields of a key group at once.
   *
   * Membership is untouched, so only the metadata is re-persisted.
   *
   * @param id key group identifier
   * @param name new display name
   * @param email new email address, may be empty
   * @param comment new comment, may be empty
   * @return true if the group was found and updated; false also when the name
   * or email fails ValidateKeyGroupMetadata()
   */
  auto UpdateMetadata(const QString& id, const QString& name,
                      const QString& email, const QString& comment) -> bool;

  /**
   * @brief Return whether @p key_id is a *direct* member of the group.
   *
   * A key reachable only through a nested group is not contained.
   *
   * @param id key group identifier
   * @param key_id key or key group ID to test
   * @return true if the id is a direct member
   */
  auto Contains(const QString& id, const QString& key_id) -> bool;

  /**
   * @brief Return whether @p ancestor_id is a direct or indirect parent of
   * @p descendant_id.
   *
   * @param ancestor_id key group identifier to look for
   * @param descendant_id key group identifier to start from
   * @return true if the ancestor relation holds
   */
  auto IsAncestorOf(const QString& ancestor_id, const QString& descendant_id)
      -> bool;

  /**
   * @brief Return whether a key or key group may be added to a group.
   *
   * False when the group is unknown, when the candidate is the group itself,
   * when it is already a direct member, or when adding it would create a
   * cycle. This is the same rule AddKey2KeyGroup() enforces, exposed up front
   * so callers can filter instead of failing.
   *
   * @param id key group identifier
   * @param key_id candidate key or key group ID
   * @return true if the candidate can be added
   */
  auto CanAddKeyToKeyGroup(const QString& id, const QString& key_id) -> bool;

  /**
   * @brief Return the IDs of the key groups holding this one as a direct
   * member.
   *
   * @param id key group identifier
   * @return list of parent key group IDs, empty if there are none
   */
  auto ParentsOf(const QString& id) -> QStringList;

  /**
   * @brief Return the key group with the given identifier.
   *
   * @param id key group identifier
   * @return shared pointer to the key group, or nullptr if not found
   */
  auto KeyGroup(const QString& id) -> QSharedPointer<GpgKeyGroup>;

  /**
   * @brief Return whether the key group with the given identifier is disabled.
   *
   * A group is disabled when any member key is missing or cannot encrypt, or
   * when a nested group is disabled: encrypting to it would leave someone out.
   *
   * @param id key group identifier
   * @return true if the group is disabled
   */
  auto IsKeyGroupDisabled(const QString& id) -> bool;

 private:
  // OpenPGP context for resolving keys within groups.
  OpenPGPContext& ctx_ =
      OpenPGPContext::GetInstance(SingletonFunctionObject::GetChannel());
  // Cache manager used to persist and restore key group data.
  //
  // The process-wide one, not one per channel: every instance reads and
  // rewrites the same on-disk registry of durable keys, so a second instance
  // would drop from it whatever the first had added since it was loaded.
  // What is kept here is keyed by the database's id anyway.
  CacheManager& cm_ = CacheManager::GetInstance();

  // Guards key_groups_forest_ and every node in it. Recursive: a group's
  // IsDisabled() asks this repository back from inside a locked call.
  mutable QRecursiveMutex mutex_;

  // Forest of key group tree nodes indexed by group ID.
  QMap<QString, QSharedPointer<GpgKeyGroupTreeNode>> key_groups_forest_;

  // Load key groups from the durable cache into key_groups_forest_.
  void fetch_key_groups();

  // Write key_groups_forest_ back to the durable cache.
  void persist_key_groups();

  // Validate all key groups and update their disabled state.
  void check_all_key_groups();

  // Validate a single key group node and update its disabled state. A node in
  // @p checked has been decided already and is not walked again, so a group
  // nested in many places is checked once.
  void check_key_group(const QSharedPointer<GpgKeyGroupTreeNode>& node,
                       QSet<GpgKeyGroupTreeNode*>& checked);

  // Detach @p id from every parent and child and drop it from the forest.
  // Returns the parents it had.
  auto detach_key_group(const QString& id) -> QList<GpgKeyGroupTreeNode*>;

  // FlushCache() for a caller that holds mutex_.
  void flush_cache();

  // Build the dependency tree across all key groups in key_groups_forest_.
  void build_gpg_key_group_tree();
};

}  // namespace GpgFrontend
