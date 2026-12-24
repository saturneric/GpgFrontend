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

#include "GFShellExport.h"

/**
 * @brief
 *
 */

#include "core/model/GpgAbstractKey.h"
#include "core/model/GpgKey.h"
#include "core/typedef/GpgTypedef.h"

namespace GpgFrontend {

// Defined ahead of the typed enums below: lupdate's C++ parser mis-tracks
// the namespace scope when a class/struct definition sits between a typed enum
// and a following Q_OBJECT class, which would strip the GpgFrontend:: prefix
// from GpgKeyTreeModel's translation context and break its tr() lookups at
// runtime.
class GF_SHELL_EXPORT GpgKeyTreeItem {
 public:
  GpgKeyTreeItem() = default;

  /**
   * @brief Construct a tree item for @p key.
   *
   * @param key the key (or subkey) the row stands for
   * @param data the row's column values
   */
  explicit GpgKeyTreeItem(QSharedPointer<GpgAbstractKey> key,
                          QVariantList data);

  /**
   * @brief
   *
   * @param child
   */
  void AppendChild(const QSharedPointer<GpgKeyTreeItem> &child);

  /**
   * @brief
   *
   * @param row
   * @return GpgKeyTreeItem*
   */
  auto Child(int row) -> GpgKeyTreeItem *;

  /**
   * @brief
   *
   * @return qsizetype
   */
  [[nodiscard]] auto ChildCount() const -> qsizetype;

  /**
   * @brief
   *
   * @return qsizetype
   */
  [[nodiscard]] auto ColumnCount() const -> qsizetype;

  /**
   * @brief
   *
   * @param column
   * @return QVariant
   */
  [[nodiscard]] auto Data(qsizetype column) const -> QVariant;

  /**
   * @brief
   *
   * @return qsizetype
   */
  [[nodiscard]] auto Row() const -> qsizetype;

  /**
   * @brief
   *
   * @return GpgKeyTreeItem*
   */
  auto ParentItem() -> GpgKeyTreeItem *;

  /**
   * @brief
   *
   * @return bool
   */
  [[nodiscard]] auto Checked() const -> bool;

  /**
   * @brief Set the Checked object
   *
   * @return true
   * @return false
   */
  void SetChecked(bool);

  /**
   * @brief
   *
   * @return bool
   */
  [[nodiscard]] auto Checkable() const -> bool;

  /**
   * @brief
   *
   * @return bool
   */
  void SetCheckable(bool);

  /**
   * @brief
   *
   * @return bool
   */
  [[nodiscard]] auto Enable() const -> bool;

  /**
   * @brief
   *
   * @return bool
   */
  void SetEnable(bool);

  /**
   * @brief
   *
   * @return bool
   */
  [[nodiscard]] auto Key() const -> GpgAbstractKey *;

  /**
   * @brief
   *
   * @return GpgAbstractKeyPtr
   */
  [[nodiscard]] auto SharedKey() const -> GpgAbstractKeyPtr;

 private:
  QList<QSharedPointer<GpgKeyTreeItem>> children_;
  QVariantList data_;
  bool checked_ = false;
  bool checkable_ = false;
  bool enable_ = false;
  QSharedPointer<GpgAbstractKey> key_;
  GpgKeyTreeItem *parent_ = nullptr;
};

enum class GpgKeyTreeColumn : unsigned int {
  kNONE = 0,
  kTYPE = 1 << 1,
  kIDENTITY = 1 << 2,
  kKEY_ID = 1 << 3,
  kUSAGE = 1 << 4,
  kALGO = 1 << 5,
  kCREATE_DATE = 1 << 6,
  kALL = ~0U
};

inline auto operator|(GpgKeyTreeColumn lhs, GpgKeyTreeColumn rhs)
    -> GpgKeyTreeColumn {
  using T = std::underlying_type_t<GpgKeyTreeColumn>;
  return static_cast<GpgKeyTreeColumn>(static_cast<T>(lhs) |
                                       static_cast<T>(rhs));
}

inline auto operator|=(GpgKeyTreeColumn &lhs, GpgKeyTreeColumn rhs)
    -> GpgKeyTreeColumn & {
  lhs = lhs | rhs;
  return lhs;
}

inline auto operator&(GpgKeyTreeColumn lhs, GpgKeyTreeColumn rhs)
    -> GpgKeyTreeColumn {
  using T = std::underlying_type_t<GpgKeyTreeColumn>;
  return static_cast<GpgKeyTreeColumn>(static_cast<T>(lhs) &
                                       static_cast<T>(rhs));
}

inline auto operator&=(GpgKeyTreeColumn &lhs, GpgKeyTreeColumn rhs)
    -> GpgKeyTreeColumn & {
  lhs = lhs & rhs;
  return lhs;
}

inline auto operator~(GpgKeyTreeColumn hs) -> GpgKeyTreeColumn {
  using T = std::underlying_type_t<GpgKeyTreeColumn>;
  return static_cast<GpgKeyTreeColumn>(~static_cast<T>(hs));
}

enum class GpgKeyTreeDisplayMode : unsigned int {
  kNONE = 0,
  kPUBLIC_KEY = 1 << 0,
  kPRIVATE_KEY = 1 << 1,
  kALL = ~0U
};

inline auto operator|(GpgKeyTreeDisplayMode lhs, GpgKeyTreeDisplayMode rhs)
    -> GpgKeyTreeDisplayMode {
  using T = std::underlying_type_t<GpgKeyTreeDisplayMode>;
  return static_cast<GpgKeyTreeDisplayMode>(static_cast<T>(lhs) |
                                            static_cast<T>(rhs));
}

inline auto operator|=(GpgKeyTreeDisplayMode &lhs, GpgKeyTreeDisplayMode rhs)
    -> GpgKeyTreeDisplayMode & {
  lhs = lhs | rhs;
  return lhs;
}

inline auto operator&(GpgKeyTreeDisplayMode lhs, GpgKeyTreeDisplayMode rhs)
    -> bool {
  using T = std::underlying_type_t<GpgKeyTreeDisplayMode>;
  return (static_cast<T>(lhs) & static_cast<T>(rhs)) != 0;
}

/**
 * @brief How GpgKeyTreeModel turns the keys it is given into a tree.
 */
enum class GpgKeyTreeBuildMode : unsigned int {
  // Only kGPG_KEY roots are built, each with its subkeys as children. Key
  // groups are dropped. This is what the key pickers use.
  kKEYS_AND_SUBKEYS = 0,
  // The roots are exactly the keys handed in, key groups included, and a key
  // group expands into its own members recursively. Only depth-0 rows are
  // checkable and only they enter the flat lookup cache, so a key reachable
  // through several nested groups can never be reported twice.
  kKEY_GROUP_MEMBERS = 1,
};

class GF_SHELL_EXPORT GpgKeyTreeModel : public QAbstractItemModel {
  Q_OBJECT
 public:
  using Detector = std::function<bool(GpgAbstractKey *)>;

  /**
   * @brief Construct a new Gpg Key Table Model object
   *
   * @param keys
   * @param parent
   */
  explicit GpgKeyTreeModel(
      int channel, const GpgAbstractKeyPtrList &keys, Detector checkable,
      QObject *parent = nullptr,
      GpgKeyTreeBuildMode mode = GpgKeyTreeBuildMode::kKEYS_AND_SUBKEYS);

  /**
   * @brief
   *
   * @param row
   * @param column
   * @param parent
   * @return QModelIndex
   */
  [[nodiscard]] auto index(int row, int column, const QModelIndex &parent) const
      -> QModelIndex override;

  /**
   * @brief
   *
   * @param parent
   * @return int
   */
  [[nodiscard]] auto rowCount(const QModelIndex &parent) const -> int override;

  /**
   * @brief
   *
   * @param parent
   * @return int
   */
  [[nodiscard]] auto columnCount(const QModelIndex &parent) const
      -> int override;

  /**
   * @brief
   *
   * @param index
   * @param role
   * @return QVariant
   */
  [[nodiscard]] auto data(const QModelIndex &index, int role) const
      -> QVariant override;

  /**
   * @brief
   *
   * @param section
   * @param orientation
   * @param role
   * @return QVariant
   */
  [[nodiscard]] auto headerData(int section, Qt::Orientation orientation,
                                int role) const -> QVariant override;

  /**
   * @brief Set the Data object
   *
   * @param index
   * @param value
   * @param role
   * @return true
   * @return false
   */
  auto setData(const QModelIndex &index, const QVariant &value, int role)
      -> bool override;

  /**
   * @brief
   *
   * @param index
   * @return Qt::ItemFlags
   */
  [[nodiscard]] auto flags(const QModelIndex &index) const
      -> Qt::ItemFlags override;

  /**
   * @brief
   *
   * @param index
   * @return QModelIndex
   */
  [[nodiscard]] auto parent(const QModelIndex &index) const
      -> QModelIndex override;

  /**
   * @brief
   *
   * @return int
   */
  [[nodiscard]] auto GetGpgContextChannel() const -> int;

  /**
   * @brief Get the All Checked Key Ids object
   *
   * @return KeyIdArgsList
   */
  auto GetAllCheckedKeyIds() -> KeyIdArgsList;

  /**
   * @brief Get the All Checked Sub Key object
   *
   * @return QList<GpgSubKey>
   */
  auto GetAllCheckedSubKey() -> QList<GpgSubKey>;

  /**
   * @brief Get the All Checked Keys object
   *
   * @return GpgAbstractKeyPtrList
   */
  auto GetAllCheckedKeys() -> GpgAbstractKeyPtrList;

  /**
   * @brief Check again the rows of keys that were checked before a rebuild.
   *
   * A row is matched by its kind and ID, so a primary key and its own primary
   * subkey stay apart. A key that is gone, or that can no longer be checked,
   * stays unchecked. Meant for a model that is not yet on show: it emits
   * nothing.
   *
   * @param keys the keys checked in the old model
   */
  void RestoreCheckedKeys(const GpgAbstractKeyPtrList &keys);

  /**
   * @brief Get the Key By Index object
   *
   * @return GpgAbstractKey*
   */
  auto GetKeyByIndex(QModelIndex) -> GpgAbstractKey *;

  /**
   * @brief Tell the views that the names may read differently: the user's
   * nicknames, which are shown in their place, have changed. What is checked
   * or expanded stays.
   *
   * @param parent the rows under it, and under those
   */
  void RefreshNames(const QModelIndex &parent = {});

 signals:

  /**
   * @brief A row's check box changed.
   *
   * @param key the key of the row
   * @param checked whether it is checked now
   */
  void SignalKeyCheckedChanged(GpgAbstractKey *key, bool checked);

 private:
  int gpg_context_channel_;
  QVariantList column_headers_;
  Detector checkable_detector_;
  GpgKeyTreeBuildMode build_mode_;

  QSharedPointer<GpgKeyTreeItem> root_;
  QList<QSharedPointer<GpgKeyTreeItem>> cached_items_;

  /**
   * @brief
   *
   */
  void setup_model_data(const GpgAbstractKeyPtrList &keys);

  /**
   * @brief Build the tree item for a root key, dispatching on the build mode.
   *
   * @param key key to build a row for
   * @param depth nesting depth, 0 for a root row
   * @param visiting key group ids already on the current path, used to stop
   * the recursion on a malformed (cyclic) group forest
   * @return the new item, or nullptr if this key gets no row
   */
  auto create_tree_items(const GpgAbstractKeyPtr &key, int depth,
                         const QSet<QString> &visiting)
      -> QSharedPointer<GpgKeyTreeItem>;

  /**
   * @brief Create a gpg key tree items object
   *
   * @param key
   * @param depth nesting depth, 0 for a root row
   * @return QSharedPointer<GpgKeyTreeItem>
   */
  auto create_gpg_key_tree_items(const GpgAbstractKeyPtr &key, int depth)
      -> QSharedPointer<GpgKeyTreeItem>;

  /**
   * @brief Create the row for a key group and, unless the recursion has been
   * stopped, rows for each of its members.
   *
   * @param key key group to build a row for
   * @param depth nesting depth, 0 for a root row
   * @param visiting key group ids already on the current path; passed by value
   * so it tracks the path rather than the whole traversal, which lets a group
   * that legitimately has several parents appear under each of them
   * @return QSharedPointer<GpgKeyTreeItem>
   */
  auto create_key_group_tree_items(const GpgAbstractKeyPtr &key, int depth,
                                   QSet<QString> visiting)
      -> QSharedPointer<GpgKeyTreeItem>;

  /**
   * @brief Apply the checkability and enabled state for a freshly built item
   * and, when it takes part in checked-key lookups, cache it.
   *
   * @param item item to finish
   * @param depth nesting depth of the item
   */
  void finish_tree_item(const QSharedPointer<GpgKeyTreeItem> &item, int depth);
};

}  // namespace GpgFrontend