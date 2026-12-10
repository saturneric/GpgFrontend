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

#include "core/model/GpgKey.h"
#include "shell/models/GpgKeyTableModel.h"
#include "ui/model/GpgKeyTableProxyModel.h"

namespace GpgFrontend::UI {

/**
 * @brief
 *
 */
struct GF_UI_EXPORT KeyTable : public QTableView {
  Q_OBJECT
 public:
  using KeyTableFilter = std::function<bool(const GpgKey&, const KeyTable&)>;

  /**
   * @brief Construct a new Key Table object
   *
   * @param _key_list
   * @param _select_type
   * @param _info_type
   * @param _filter
   */
  KeyTable(
      QWidget* parent, QSharedPointer<GpgKeyTableModel> model,
      GpgKeyTableDisplayMode _select_type, GpgKeyTableColumn _info_type,
      GpgKeyTableProxyModel::KeyFilter _filter =
          [](const GpgAbstractKey*) -> bool { return true; },
      const QString& category_id = {});

  /**
   * @brief
   *
   * @param model
   */
  void RefreshModel(QSharedPointer<GpgKeyTableModel> model);

  /**
   * @brief Get the Checked object
   *
   * @return KeyIdArgsListPtr&
   */
  [[nodiscard]] auto GetCheckedKeys() const -> GpgAbstractKeyPtrList;

  /**
   * @brief Whether any row shown by this table is checked.
   *
   * Cheap counterpart of GetCheckedKeys() for the checked-keys indicators: it
   * stops at the first checked row instead of collecting every key.
   */
  [[nodiscard]] auto HasCheckedKeys() const -> bool;

  /**
   * @brief
   *
   */
  void SetFilterKeyword(const QString& keyword);

  /**
   * @brief
   *
   * @param row
   * @return true
   * @return false
   */
  [[nodiscard]] auto IsRowChecked(int row) const -> bool;

  /**
   * @brief Checks @p row.
   *
   * @param row
   */
  void SetRowChecked(int row) const;

  /**
   * @brief Checks every row in @p rows as one change: SignalKeyChecked is
   *        emitted once, not once per row (each one is persisted).
   */
  void SetRowsChecked(const QList<int>& rows);

  /**
   * @brief Flip the check state of every selected row.
   *
   * One decision for the whole selection: if any selected row is unchecked,
   * all of them become checked. What Space does.
   */
  void ToggleSelectedRowsChecked();

  /**
   * @brief Set the Row Checked object
   *
   * @param row
   */
  [[nodiscard]] auto GetRowSelected() const -> int;

  /**
   * @brief Get the Row Count object
   *
   * @return auto
   */
  [[nodiscard]] auto GetRowCount() const -> int;

  /**
   * @brief
   *
   * @param index
   * @return GpgAbstractKeyPtr
   */
  [[nodiscard]] auto GetKeyByIndex(QModelIndex index) const
      -> GpgAbstractKeyPtr;

  /**
   * @brief Get the Selected Keys object
   *
   * @param index
   * @return GpgAbstractKeyPtrList
   */
  [[nodiscard]] auto GetSelectedKeys() const -> GpgAbstractKeyPtrList;

  /**
   * @brief
   *
   */
  void CheckAll();

  /**
   * @brief
   *
   */
  void UncheckAll();

  /**
   * @brief
   *
   */
  void SetFilter(const GpgKeyTableProxyModel::KeyFilter&);

  /**
   * @brief
   *
   */
  void RefreshProxyModel();

  /**
   * @brief Set the scope under which this table's column widths are persisted
   * in the durable cache, then reload and apply them.
   *
   * Widths are stored per host window (Key Management, main-window dock, ...)
   * and shared by every category tab of that window.
   *
   * @param scope scope name, e.g. "keymgmt"
   */
  void SetColumnWidthsScope(const QString& scope);

  /**
   * @brief Override the message drawn when the table filters everything out.
   *
   * The shared wording explains an empty tab in terms of the keyring, which is
   * wrong when the table is offering candidates for something.
   *
   * @param text message to draw, empty restores the shared wording
   */
  void SetFilteredOutText(const QString& text);

  /**
   * @brief Re-read the persisted column widths and apply them. Used to keep
   * sibling tabs of the same key list in sync after a resize.
   */
  void ReloadColumnWidths();

  /**
   * @brief Discard the persisted column widths and fall back to the automatic
   * layout.
   */
  void ResetColumnWidths();

 signals:

  /**
   * @brief
   *
   */
  void SignalColumnTypeChange(GpgKeyTableColumn);

  /**
   * @brief
   *
   */
  void SignalKeyChecked();

  /**
   * @brief Emitted after the user drags a section divider and the new width is
   * persisted.
   */
  void SignalColumnWidthChanged();

  /**
   * @brief Emitted whenever the set of selected rows changes.
   *
   * What the host window hangs its per-key actions off: without it the menu bar
   * has no way to know a different key is now in front of the user.
   */
  void SignalSelectionChanged();

  /**
   * @brief The user pressed Enter on a row.
   */
  void SignalRequestShowDetails();

  /**
   * @brief The user right-clicked the table.
   *
   * Emitted even when nothing is selected: right-clicking empty space is
   * exactly when an empty keyring needs to offer Generate and Import.
   */
  void SignalRequestContextMenu(QContextMenuEvent* event);

 protected:
  void showEvent(QShowEvent* event) override;
  void resizeEvent(QResizeEvent* event) override;
  void keyPressEvent(QKeyEvent* event) override;
  void contextMenuEvent(QContextMenuEvent* event) override;
  void paintEvent(QPaintEvent* event) override;

 private:
  QSharedPointer<GpgKeyTableModel> model_;
  GpgKeyTableProxyModel proxy_model_;
  GpgKeyTableColumn column_filter_;
  bool bulk_checking_ = false;

  ///< Durable-cache scope holding this table's column widths.
  QString column_widths_scope_ = "global";

  ///< Persisted widths, keyed by *source* column index. The proxy hides columns
  ///< dynamically, so visible indices are not stable across column toggles.
  QHash<int, int> saved_widths_;

  ///< True while apply_column_sizing() drives the header, so its own
  ///< resizeSection() calls are not mistaken for user drags.
  bool applying_sizing_ = false;

  ///< Set when apply_column_sizing() was asked for while the table was hidden;
  ///< showEvent() then does the sizing that was skipped.
  bool column_sizing_pending_ = false;

  ///< Last keyword handed to SetFilterKeyword(). Kept so an empty table can say
  ///< whether it is empty because of the search or because there is nothing to
  ///< show.
  QString current_keyword_;
  QString filtered_out_text_;

  ///< False until the first model arrives. Only then is the default sort
  ///< applied; every later refresh restores whatever the user had chosen.
  bool sort_initialised_ = false;

  ///< Whether this tab restricts to a category, which changes what an empty
  ///< table means.
  bool has_category_filter_ = false;

  /**
   * @brief Sort by Name, mapping through the proxy so hiding a column cannot
   * change which column the default sort lands on.
   */
  void apply_default_sort();

  /**
   * @brief Ids of the currently selected keys, for restoring a selection across
   * a model reset.
   */
  [[nodiscard]] auto selected_key_ids() const -> QStringList;

  /**
   * @brief Re-select the rows holding these key ids, ignoring ids that are
   * gone.
   */
  void restore_selection_by_ids(const QStringList& ids);

  /**
   * @brief Construct a new Init Table Style object
   *
   */
  void init_table_style();

  /**
   * @brief Apply per-column sizing so long identity columns elide and share the
   * available width instead of expanding to fit and pushing the short,
   * decision-relevant columns (Type, Usage) off-screen.
   *
   * Every column is Interactive so the user can drag any divider. Widths the
   * user has chosen (saved_widths_) win; the rest fall back to the automatic
   * layout: Name / Email / Comment share the leftover width (and elide with an
   * ellipsis), every other visible column sizes to its content. Re-applied
   * whenever the visible column set or the model changes.
   */
  void apply_column_sizing();

  /**
   * @brief Cheap counterpart of apply_column_sizing() used on the resize path:
   * shares the leftover width out among the stretch columns while leaving the
   * content-fit columns at their current width, avoiding a full row scan on
   * every frame of a window drag-resize.
   */
  void redistribute_stretch_columns();

  /**
   * @brief Load saved_widths_ from the durable cache.
   */
  void load_column_widths();

  /**
   * @brief Persist saved_widths_ (keyed by source column index) to the durable
   * cache.
   *
   * @param flush true to write through to disk immediately; false to leave the
   * entry dirty for the cache manager's periodic flush. A drag emits a resize
   * per pixel, so the drag path must not flush.
   */
  void save_column_widths(bool flush = false);
};

}  // namespace GpgFrontend::UI