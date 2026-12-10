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

#include "core/module/Module.h"

namespace GpgFrontend::UI {

/**
 * @brief Roles carried by every item of the module list model.
 */
enum ModuleItemRole {
  kModuleIdRole = Qt::UserRole + 1,  ///< module identifier
  kModuleNameRole,                   ///< display name from metadata
  kModuleDescriptionRole,            ///< description from metadata
  kModuleAuthorRole,                 ///< author from metadata
  kModuleVersionRole,                ///< module version
  kModuleIntegratedRole,             ///< true if built-in
  kModuleActiveRole,                 ///< true if currently activated
  kModuleAutoActivateRole,           ///< true if activated on start
  kModuleSearchTextRole,             ///< joined text used by the search filter
  kModulePackagedRole,               ///< true if loaded from a signed package

  /// True for an item that was discovered and NOT loaded.
  ///
  /// These have no ModuleProvenance and are not registered anywhere: before
  /// this they simply did not appear, so an application that came up missing
  /// a module had nothing to show for it. An external module awaiting the
  /// user's decision is the same shape as a broken one, and the difference is
  /// kModulePendingUserActionRole below.
  kModuleRefusedRole,

  /// True when the refusal is waiting on a person rather than on a fix.
  kModulePendingUserActionRole,

  /// Why it was refused. Already a sentence.
  kModuleReasonRole,

  /// The publisher key an external descriptor carried, raw bytes, when there
  /// was one. The fingerprint is derived for display and never stored.
  kModulePublisherKeyRole,

  /// The descriptor a refused item came from. Its identity may be empty --
  /// a descriptor that did not parse has none -- so this is what identifies
  /// the row.
  kModuleRefusedDescriptorRole,

  /// What tells a row from every other: a refusal may carry the id of a
  /// registered module, or no id at all, so the id cannot.
  kModuleRowKeyRole,
};

/**
 * @brief Category quick-filter applied on top of the text filter.
 */
enum class ModuleCategory {
  kAll,
  kActive,
  kInactive,
  kIntegrated,
  kExternal,
  kPending,  ///< discovered and not loaded, for any reason
};

/**
 * @brief Item delegate painting a module as a small card.
 *
 * Line 1: status dot, name, version. Line 2: description. Line 3: chips.
 */
class ModuleItemDelegate : public QStyledItemDelegate {
  Q_OBJECT
 public:
  explicit ModuleItemDelegate(QObject* parent = nullptr);

  void paint(QPainter* painter, const QStyleOptionViewItem& option,
             const QModelIndex& index) const override;

  [[nodiscard]] auto sizeHint(const QStyleOptionViewItem& option,
                              const QModelIndex& index) const -> QSize override;
};

/**
 * @brief Filter proxy combining a free-text search and a category filter.
 */
class ModuleListProxyModel : public QSortFilterProxyModel {
  Q_OBJECT
 public:
  explicit ModuleListProxyModel(QObject* parent = nullptr);

  void SetCategory(ModuleCategory category);

 protected:
  [[nodiscard]] auto filterAcceptsRow(int source_row,
                                      const QModelIndex& source_parent) const
      -> bool override;

  /**
   * @brief Order: active first, then integrated, then by name.
   */
  [[nodiscard]] auto lessThan(const QModelIndex& left,
                              const QModelIndex& right) const -> bool override;

 private:
  ModuleCategory category_ = ModuleCategory::kAll;
};

class ModuleListView : public QListView {
  Q_OBJECT
 public:
  explicit ModuleListView(QWidget* parent);

  auto GetCurrentModuleID() -> Module::ModuleIdentifier;

  /**
   * @brief The refused item currently selected, if the selection is one.
   *
   * A separate accessor rather than more arguments on SignalSelectModule,
   * because a refused row may have NO module identifier at all -- a
   * descriptor that failed to parse never got one -- so the identifier alone
   * cannot say which row is selected, or whether it is a refusal.
   */
  struct SelectedRefusal {
    bool valid = false;
    bool pending_user_action = false;
    QString module_id;
    QString descriptor_path;
    QString reason;
    QByteArray publisher_key;
  };

  auto GetCurrentRefusal() -> SelectedRefusal;

  /**
   * @brief Reload all module information, restoring the current selection.
   */
  void Refresh();

  /**
   * @brief Apply a case-insensitive free-text filter.
   */
  void SetSearchFilter(const QString& text);

  /**
   * @brief Apply a category quick-filter.
   */
  void SetCategoryFilter(ModuleCategory category);

  /**
   * @brief Select the given module if it is currently visible.
   */
  void SelectModule(const Module::ModuleIdentifier& module_id);

 signals:
  void SignalSelectModule(Module::ModuleIdentifier);

  /**
   * @brief Emitted after a reload with the total and active module counts.
   */
  void SignalCountsChanged(int total, int active);

 protected:
  void currentChanged(const QModelIndex& current,
                      const QModelIndex& previous) override;

 private:
  QStandardItemModel* model_;
  ModuleListProxyModel* proxy_model_;

  void init_view_style();
  void load_module_information();

  /// The kModuleRowKeyRole of the selected row; empty when none is.
  auto current_row_key() -> QString;

  /**
   * @brief Select the row @p row_key again after the list changed.
   *
   * @param row_key current_row_key() from before the change
   * @param module_id the module id of that row, tried when the row is gone
   *        and @p by_id_too: a refused package the user approved comes back
   *        as a registered module
   */
  void restore_selection(const QString& row_key,
                         const Module::ModuleIdentifier& module_id,
                         bool by_id_too);
};
};  // namespace GpgFrontend::UI
