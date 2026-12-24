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

#include <array>

#include "GFShellExport.h"

/**
 * @brief
 *
 */
#include "core/typedef/GpgTypedef.h"

namespace GpgFrontend {

class GpgKey;
class GpgKeyGroup;

// Defined ahead of the typed enums below: lupdate's C++ parser mis-tracks the
// namespace scope when a class/struct definition sits between a typed enum and
// a following Q_OBJECT class, which would strip the GpgFrontend:: prefix from
// GpgKeyTableModel's translation context and break its tr() lookups at runtime.
class GF_SHELL_EXPORT GpgKeyTableItem {
 public:
  GpgKeyTableItem() = default;

  explicit GpgKeyTableItem(GpgAbstractKeyPtr key);

  GpgKeyTableItem(const GpgKeyTableItem &);

  /**
   * @brief
   *
   * @return GpgAbstractKey*
   */
  [[nodiscard]] auto Key() const -> GpgAbstractKey *;

  /**
   * @brief
   *
   * @return GpgAbstractKeyPtr
   */
  [[nodiscard]] auto SharedKey() const -> GpgAbstractKeyPtr;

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

 private:
  GpgAbstractKeyPtr key_;
  bool checked_ = false;
};

enum class GpgKeyTableColumn : unsigned int {
  kNONE = 0,
  kTYPE = 1 << 0,
  kNAME = 1 << 1,
  kEMAIL_ADDRESS = 1 << 2,
  kUSAGE = 1 << 3,
  kKEY_ID = 1 << 4,
  kOWNER_TRUST = 1 << 5,
  kCREATE_DATE = 1 << 6,
  kALGO = 1 << 7,
  kSUBKEYS_NUMBER = 1 << 8,
  kCOMMENT = 1 << 9,
  kEXPIRE_DATE = 1 << 10,
  kSTATUS = 1 << 11,
  kALL = ~0U
};

inline auto operator|(GpgKeyTableColumn lhs, GpgKeyTableColumn rhs)
    -> GpgKeyTableColumn {
  using T = std::underlying_type_t<GpgKeyTableColumn>;
  return static_cast<GpgKeyTableColumn>(static_cast<T>(lhs) |
                                        static_cast<T>(rhs));
}

inline auto operator|=(GpgKeyTableColumn &lhs, GpgKeyTableColumn rhs)
    -> GpgKeyTableColumn & {
  lhs = lhs | rhs;
  return lhs;
}

inline auto operator&(GpgKeyTableColumn lhs, GpgKeyTableColumn rhs)
    -> GpgKeyTableColumn {
  using T = std::underlying_type_t<GpgKeyTableColumn>;
  return static_cast<GpgKeyTableColumn>(static_cast<T>(lhs) &
                                        static_cast<T>(rhs));
}

inline auto operator&=(GpgKeyTableColumn &lhs, GpgKeyTableColumn rhs)
    -> GpgKeyTableColumn & {
  lhs = lhs & rhs;
  return lhs;
}

inline auto operator~(GpgKeyTableColumn hs) -> GpgKeyTableColumn {
  using T = std::underlying_type_t<GpgKeyTableColumn>;
  return static_cast<GpgKeyTableColumn>(~static_cast<T>(hs));
}

enum class GpgKeyTableDisplayMode : unsigned int {
  kNONE = 0,
  kPUBLIC_KEY = 1 << 0,
  kPRIVATE_KEY = 1 << 1,
  kALL = ~0U
};

inline auto operator|(GpgKeyTableDisplayMode lhs, GpgKeyTableDisplayMode rhs)
    -> GpgKeyTableDisplayMode {
  using T = std::underlying_type_t<GpgKeyTableDisplayMode>;
  return static_cast<GpgKeyTableDisplayMode>(static_cast<T>(lhs) |
                                             static_cast<T>(rhs));
}

inline auto operator|=(GpgKeyTableDisplayMode &lhs, GpgKeyTableDisplayMode rhs)
    -> GpgKeyTableDisplayMode & {
  lhs = lhs | rhs;
  return lhs;
}

inline auto operator&(GpgKeyTableDisplayMode lhs, GpgKeyTableDisplayMode rhs)
    -> bool {
  using T = std::underlying_type_t<GpgKeyTableDisplayMode>;
  return (static_cast<T>(lhs) & static_cast<T>(rhs)) != 0;
}

class GF_SHELL_EXPORT GpgKeyTableModel : public QAbstractTableModel {
  Q_OBJECT
 public:
  /**
   * @brief Role carrying a comparable value for the column, when its display
   * text does not sort the way a reader expects.
   *
   * Trust reads as a word but ranks as a level, "Never" is an expiry date that
   * belongs after every real one, and a subkey count is a number that would
   * otherwise sort "10" before "2". The proxy sorts on this role and falls
   * back to the display text wherever it is unset.
   */
  static constexpr int kSortKeyRole = Qt::UserRole + 1;

  /**
   * @brief The source columns, in the order the table has them.
   *
   * The column menu hides them by their GpgKeyTableColumn flag, whose bits are
   * not in column order: ColumnFlag() maps one to the other.
   */
  enum Column : int {
    kSELECT_COLUMN = 0,  ///< the check box, holding the row number
    kTYPE_COLUMN,
    kNAME_COLUMN,
    kEMAIL_ADDRESS_COLUMN,
    kUSAGE_COLUMN,
    kOWNER_TRUST_COLUMN,
    kKEY_ID_COLUMN,
    kCREATE_DATE_COLUMN,
    kEXPIRE_DATE_COLUMN,
    kALGO_COLUMN,
    kSUBKEYS_NUMBER_COLUMN,
    kCOMMENT_COLUMN,
    kSTATUS_COLUMN,
    kCOLUMN_COUNT,
  };

  /**
   * @brief The flag that shows or hides source column @p column.
   *
   * @return kNONE for the select column, which is never hidden, and for a
   *         column that does not exist
   */
  static constexpr auto ColumnFlag(int column) -> GpgKeyTableColumn {
    constexpr std::array<GpgKeyTableColumn, kCOLUMN_COUNT> kFlags{
        GpgKeyTableColumn::kNONE,           GpgKeyTableColumn::kTYPE,
        GpgKeyTableColumn::kNAME,           GpgKeyTableColumn::kEMAIL_ADDRESS,
        GpgKeyTableColumn::kUSAGE,          GpgKeyTableColumn::kOWNER_TRUST,
        GpgKeyTableColumn::kKEY_ID,         GpgKeyTableColumn::kCREATE_DATE,
        GpgKeyTableColumn::kEXPIRE_DATE,    GpgKeyTableColumn::kALGO,
        GpgKeyTableColumn::kSUBKEYS_NUMBER, GpgKeyTableColumn::kCOMMENT,
        GpgKeyTableColumn::kSTATUS,
    };
    return column >= 0 && column < kCOLUMN_COUNT
               ? kFlags[static_cast<std::size_t>(column)]
               : GpgKeyTableColumn::kNONE;
  }

  /**
   * @brief Construct a new Gpg Key Table Model object
   *
   * @param keys
   * @param parent
   */
  explicit GpgKeyTableModel(int channel, const GpgAbstractKeyPtrList &keys,
                            QObject *parent = nullptr);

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
   * @brief Get the All Key Ids object
   *
   * @return auto
   */
  [[nodiscard]] auto GetAllKeys() const -> GpgAbstractKeyPtrList;

  /**
   * @brief Ids of every checked item, in model order.
   *
   * Works on the whole model, so keys hidden by a view's proxy filter are
   * included as well.
   *
   * @return QStringList
   */
  [[nodiscard]] auto GetCheckedKeyIds() const -> QStringList;

  /**
   * @brief Check exactly the items whose key id appears in ids, unchecking
   * every other item. Ids that no longer exist are ignored.
   *
   * @param ids key ids to check
   */
  void SetCheckedKeyIds(const QStringList &ids);

  /**
   * @brief Allow at most one checked item at a time. While enabled, checking
   * an item unchecks every other one, and SetCheckedKeyIds() keeps only the
   * first match. Enabling it collapses an existing multi-check to the first
   * checked item.
   *
   * Recipient privacy: a recipient left checked from an earlier message would
   * otherwise silently become a recipient of the next one.
   *
   * @param exclusive true for single-check mode
   */
  void SetExclusiveCheck(bool exclusive);

  /**
   * @brief Whether single-check mode is enabled.
   *
   * @return bool
   */
  [[nodiscard]] auto IsExclusiveCheck() const -> bool;

  /**
   * @brief
   *
   * @return int
   */
  [[nodiscard]] auto GetGpgContextChannel() const -> int;

  /**
   * @brief Tell the views that the names may read differently: the user's
   * nicknames, which are shown in their place, have changed. Only the rows
   * whose nickname did are announced: each is sorted in anew.
   */
  void RefreshNames();

 private:
  QStringList column_headers_;
  int gpg_context_channel_;

  /// The user's own note on @p key as tooltip lines; none without one.
  [[nodiscard]] auto tooltip_note_lines(const GpgAbstractKey *key) const
      -> QStringList;

  auto table_tooltip_by_gpg_key(const QModelIndex &index,
                                const GpgKey *key) const -> QVariant;

  [[nodiscard]] auto table_data_by_gpg_key(const QModelIndex &index,
                                           const GpgAbstractKeyPtr &key) const
      -> QVariant;

  [[nodiscard]] auto table_data_by_gpg_key_group(
      const QModelIndex &index, const GpgAbstractKeyPtr &key) const -> QVariant;

  /**
   * @brief Comparable value for the column, or an invalid QVariant when the
   * display text already sorts correctly.
   */
  [[nodiscard]] auto sort_key_by_key(const QModelIndex &index,
                                     const GpgAbstractKeyPtr &key) const
      -> QVariant;

  QList<GpgKeyTableItem> cached_items_;
  QStringList nicknames_;  ///< per row, as last announced
  bool exclusive_check_ = false;

  /**
   * @brief Uncheck every item except keep (may be nullptr).
   *
   * @return true if any item changed
   */
  auto uncheck_all_except(const GpgKeyTableItem *keep) -> bool;

  void emit_all_check_state_changed();
};

/**
 * @brief A table of every key in the key database on @p channel, for a view.
 *
 * @param channel the key database's channel
 * @return the model
 */
auto GF_SHELL_EXPORT MakeGpgKeyTableModel(int channel)
    -> QSharedPointer<GpgKeyTableModel>;

}  // namespace GpgFrontend