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

#include <optional>

#include "core/function/SettingCatalog.h"
#include "core/function/openpgp/ChannelHandle.h"
#include "core/function/openpgp/KeyCategoryRepository.h"
#include "shell/models/GpgKeyTableModel.h"
#include "shell/rules/KeyCategoryRules.h"
#include "ui/widgets/KeyTable.h"

class Ui_KeyList;

namespace GpgFrontend::UI {

/**
 * @brief
 *
 */
enum class KeyMenuAbility : unsigned int {
  kNONE = 0,
  kREFRESH = 1 << 0,
  // 1 << 1 was kSYNC_PUBLIC_KEY; key-server sync is the module's now.
  kUNCHECK_ALL = 1 << 2,
  kCHECK_ALL = 1 << 3,
  kCOLUMN_FILTER = 1 << 4,
  kSEARCH_BAR = 1 << 5,
  kKEY_DATABASE = 1 << 6,
  kKEY_GROUP = 1 << 7,

  kALL = ~0U
};

inline auto operator|(KeyMenuAbility lhs, KeyMenuAbility rhs)
    -> KeyMenuAbility {
  using T = std::underlying_type_t<KeyMenuAbility>;
  return static_cast<KeyMenuAbility>(static_cast<T>(lhs) | static_cast<T>(rhs));
}

inline auto operator|=(KeyMenuAbility& lhs, KeyMenuAbility rhs)
    -> KeyMenuAbility& {
  lhs = lhs | rhs;
  return lhs;
}

inline auto operator&(KeyMenuAbility lhs, KeyMenuAbility rhs) -> bool {
  using T = std::underlying_type_t<KeyMenuAbility>;
  return (static_cast<T>(lhs) & static_cast<T>(rhs)) != 0;
}

inline auto operator~(KeyMenuAbility hs) -> KeyMenuAbility {
  using T = std::underlying_type_t<GpgKeyTableColumn>;
  return static_cast<KeyMenuAbility>(~static_cast<T>(hs));
}

/**
 * @brief Whether KeyList::CheckOnly() shows the primary tab before it sets
 * the ticks: some of the @p wanted fingerprints are not listed on the tab in
 * view (the Key Group tab lists no single key), so ticks set there would not
 * be the ones the next operation reads. Clearing needs no switch.
 *
 * @param wanted the fingerprints to tick
 * @param listed the fingerprints listed on the tab in view
 * @param on_primary the tab in view is the primary one already
 */
auto GF_UI_EXPORT CheckOnlyShowsPrimaryTab(const QStringList& wanted,
                                           const QStringList& listed,
                                           bool on_primary) -> bool;

/**
 * @brief
 *
 */
class KeyList : public QWidget {
  Q_OBJECT

 public:
  /**
   * @brief A key list over key database @p channel.
   *
   * @param channel the key database shown
   * @param menu_ability which tools and menus the list offers
   * @param fixed_columns_filter the columns this list can ever show
   * @param parent
   */
  explicit KeyList(
      int channel, KeyMenuAbility menu_ability,
      GpgKeyTableColumn fixed_columns_filter = GpgKeyTableColumn::kALL,
      QWidget* parent = nullptr);

  /**
   * @brief Scope under which this key list persists its tab order.
   *
   * Distinct key lists (e.g. the Key ToolBox dock and the Key Management
   * window) should use distinct keys so their tab orders do not interfere.
   *
   * @param settings_key QSettings key used to store the tab order
   */
  void SetTabOrderSettingsKey(const QString& settings_key);

  /**
   * @brief Let the host window own the insets of this widget and of its tool
   * row.
   *
   * A host that draws the tool row as part of its own chrome (the Key
   * Management window, whose tool bar sits directly above it) has to line the
   * two left edges up, and only the host knows where its tool bar's first item
   * starts. Never calling this leaves the designer defaults, which is what the
   * key list docked in the main window wants.
   *
   * @param outer margins around the whole key list
   * @param tool_row margins around the tool row and search bar
   */
  void SetChromeInset(const QMargins& outer, const QMargins& tool_row);

  /**
   * @brief Scope under which this key list persists its table layout (visible
   * columns and column widths) in the durable cache, and the default column set
   * to show when nothing is persisted yet.
   *
   * Distinct key lists (e.g. the Key ToolBox dock and the Key Management
   * window) should use distinct scopes so their layouts stay independent: the
   * ToolBox defaults to a compact, operation-focused column set and is narrow,
   * while the Key Management window keeps the full set and is wide. Within one
   * key list every category tab shares the same layout.
   *
   * Call before category tabs are added.
   *
   * @param scope scope name, e.g. "keymgmt"
   * @param default_columns columns shown when the scope has no stored value
   */
  void SetPersistenceScope(
      const QString& scope,
      GpgKeyTableColumn default_columns = GpgKeyTableColumn::kALL);

  /**
   * @brief Let this key list remember which keys are checked across restarts,
   * stored per persistence scope and gpg context channel.
   *
   * Opt-in per key list: only the main-window key dock, whose checked keys are
   * the everyday working set, uses it. The Key Management window and the
   * transient dialogs always start clean. The user-facing setting
   * (basic/remember_checked_keys, off by default) still has the final say.
   *
   * Call after SetPersistenceScope().
   *
   * @param enabled true to restore and persist the checked keys
   */
  void SetRememberCheckedKeys(bool enabled = true);

  /**
   * @brief Let this key list honour the single-recipient setting
   * (basic/single_recipient_mode, off by default): while it is on, checking a
   * key unchecks every other key and the Check All button is hidden.
   *
   * Opt-in per key list: only the main-window key dock picks recipients, so
   * the Key Management window and the dialogs keep plain multi-check.
   *
   * @param allowed true to follow the user setting
   */
  void SetSingleCheckAllowed(bool allowed = true);

  /**
   * @brief Re-read the user settings this key list follows. Call after the
   * settings dialog applied changes.
   */
  void ReloadSettings();

  /**
   * @brief Render the category strip as a compact colour rail (a swatch of the
   * category colour with the name in a tooltip) instead of the default
   * full-width text list.
   *
   * Intended for the space-constrained main-window dock; the Key Management
   * window keeps the text list. Call before category tabs are added.
   *
   * @param compact true for the colour rail, false for the text list
   */
  void SetCategoryRailCompact(bool compact = true);

  /**
   * @brief Show or hide the category rail.
   *
   * A host with a single fixed tab has nothing to switch between, so the rail
   * is pure chrome there.
   *
   * @param visible whether the rail is shown
   */
  void SetCategoryRailVisible(bool visible);

  /**
   * @brief Override the message every page draws when it filters everything
   * out.
   *
   * @param text message to draw, empty restores the shared wording
   */
  void SetFilteredOutText(const QString& text);

  /**
   * @brief Enable the full category-management affordances on this key list:
   * an add-category (+) button and a context menu offering New / Rename /
   * Set Colour / Manage Members / Delete.
   *
   * Intended for the Key Management window; the main-window rail stays a simple
   * switcher. Call before category tabs are added.
   *
   * @param enabled true to expose the management tools
   */
  void SetCategoryManagementEnabled(bool enabled = true);

  /**
   * @brief Add a page of keys to the list, with its entry in the category rail.
   *
   * @param name the page's title
   * @param id the page's id (its object name and settings key)
   * @param display_mode which keys the page lists
   * @param search_filter which of those keys are shown
   * @param custom_columns_filter the columns the page shows
   * @param category_id the user category the page stands for, empty for a
   * built-in page
   * @param color_hint the category's colour in the rail, empty for none
   * @return the page's key table
   */
  auto AddListGroupTab(
      const QString& name, const QString& id,
      GpgKeyTableDisplayMode display_mode =
          GpgKeyTableDisplayMode::kPRIVATE_KEY,
      GpgKeyTableProxyModel::KeyFilter search_filter =
          [](const GpgAbstractKey*) -> bool { return true; },
      GpgKeyTableColumn custom_columns_filter = GpgKeyTableColumn::kALL,
      const QString& category_id = {}, const QString& color_hint = {})
      -> KeyTable*;

  /**
   * @brief Synchronise the user-defined category tabs with the repository.
   *
   * Appends a tab for every custom category that has no tab yet and removes
   * tabs whose category no longer exists, leaving all other tabs untouched so
   * membership-only changes never disturb the current tab, selection, or
   * scroll position.
   */
  void RebuildCategoryTabs();

  /**
   * @brief Get the Checked Keys object
   *
   * @return QStringList
   */
  auto GetCheckedKeys() -> GpgAbstractKeyPtrList;

  /**
   * @brief Check the key on the current tab when it is the only one there.
   *
   * For pickers whose usual case is a single candidate, such as the signer
   * of a certification: one key needs no choosing.
   *
   * @return true when a key was checked
   */
  auto CheckSoleKey() -> bool;

  /**
   * @brief Check exactly the keys with these primary fingerprints on the page
   * on screen, and uncheck the rest. When the page on screen does not list
   * them all, the primary page is shown first (CheckOnlyShowsPrimaryTab()).
   *
   * @return how many of @p fingerprints were found there
   */
  auto CheckOnly(const QStringList& fingerprints) -> int;

  /**
   * @brief Get the Selected Key object
   *
   * @return QString
   */
  auto GetSelectedKey() -> GpgAbstractKeyPtr;

  /**
   * @brief Get the Selected Keys object
   *
   * @return GpgAbstractKeyPtrList
   */
  auto GetSelectedKeys() -> GpgAbstractKeyPtrList;

  /**
   * @brief Get the Selected Key object
   *
   * @return QString
   */
  auto GetSelectedGpgKey() -> GpgKeyPtr;

  /**
   * @brief Get the Selected Keys object
   *
   * @return GpgAbstractKeyPtrList
   */
  auto GetSelectedGpgKeys() -> GpgKeyPtrList;

  /**
   * @brief Move keyboard focus into the search box and select what is there.
   *
   * So the host window can offer the Ctrl+F everyone expects; the search box is
   * not otherwise reachable without the mouse.
   */
  void FocusSearchBar();

  /**
   * @brief Id of the category tab currently on screen.
   *
   * Category membership is per tab — "remove from this category" only means
   * something relative to the one being looked at.
   *
   * @return the tab id, or an empty string when there is no current tab
   */
  [[nodiscard]] auto GetCurrentCategoryId() const -> QString;

  /**
   * @brief The colours of every category in the list, built-in tabs included,
   * as they are drawn.
   */
  [[nodiscard]] auto GetCategoryColors() const -> QList<QColor>;

  /**
   * @brief
   *
   */
  void UpdateKeyTableColumnType(GpgKeyTableColumn);

  /**
   * @brief
   *
   * @return int
   */
  [[nodiscard]] auto GetCurrentGpgContextChannel() const -> int;

  /**
   * @brief
   *
   * @param index
   */
  void RefreshKeyTable(int index);

 public slots:

  /**
   * @brief
   *
   */
  void SlotRefresh();

  /**
   * @brief
   *
   */
  void SlotRefreshUI();

 signals:
  /**
   * @brief
   *
   * @param message
   * @param timeout
   */
  void SignalRefreshStatusBar(const QString& message, int timeout);

  /**
   * @brief
   *
   */
  void SignalRefreshDatabase();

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
   * @brief
   *
   */
  void SignalRequestContextMenu(QContextMenuEvent* event, KeyTable*);

  /**
   * @brief Emitted whenever the selection of the current tab changes, including
   * when switching to a tab with a different selection.
   *
   * The host window drives its per-key actions off this.
   */
  void SignalSelectionChanged();

  /**
   * @brief The user pressed Enter on a row of the current tab.
   */
  void SignalRequestShowDetails();

 protected:
  /**
   * @brief
   *
   * @param event
   */
  void dragEnterEvent(QDragEnterEvent* event) override;

  /**
   * @brief
   *
   * @param event
   */
  void dropEvent(QDropEvent* event) override;

 private slots:

  /**
   * @brief
   *
   */
  void slot_new_key_group();

  /**
   * @brief React to a change of the selected category row: show the matching
   * key table page and refresh action state.
   *
   * @param row newly selected row in the category source list
   */
  void slot_current_category_changed(int row);

  /**
   * @brief Show a context menu for the category source list. User-defined
   * category rows (id prefixed "cat:") offer a "Delete Category" action.
   *
   * @param pos position within the source list viewport
   */
  void slot_category_context_menu(const QPoint& pos);

 private:
  QSharedPointer<Ui_KeyList> ui_;                                    ///<
  std::function<void(const GpgKey&, QWidget*)> m_action_ = nullptr;  ///<
  int current_gpg_context_channel_ = 0;

  /// The channel the category rail was last built from, -1 if it never was.
  /// Categories belong to one database, so a list that switches database has
  /// to rebuild the rail too, or it keeps showing the previous one's.
  int category_tabs_channel_ = -1;

  /// Keeps the shown database's objects alive while its model is attached,
  /// across a Runtime replacing it until this list has moved on.
  std::optional<EngineLease> channel_lease_;

  /// Shows the default database, whichever it is, until the user picks one
  /// from the menu; then shows that one, found again by id after a reload.
  bool follow_default_ = true;

  /**
   * @brief Move to the new Runtime's channel for the database shown, rebuild
   * the database menu, and reload the keys.
   */
  void follow_key_database_runtime();

  /// The channel this list stepped away from while its folder moved; its
  /// database is come back to once the new Runtime is published.
  int suspended_channel_ = -1;

  /**
   * @brief Step away from a channel retired so its folder can move: show
   * another open database meanwhile and let go of the retired one.
   */
  void suspend_key_database_channel();
  KeyMenuAbility menu_ability_ = KeyMenuAbility::kALL;  ///<
  QSharedPointer<GpgKeyTableModel> model_;
  GpgKeyTableColumn fixed_columns_filter_;
  GpgKeyTableColumn global_column_filter_;

  ///< Maps a category id (the KeyTable object name) to its page in keyStack.
  QHash<QString, KeyTable*> pages_;

  ///< When true the category strip is a compact colour rail (main-window dock);
  ///< otherwise a full-width text list (Key Management window, dialogs).
  bool compact_rail_ = false;

  ///< Id of the primary category (the first one added) that is always kept at
  ///< the top of the strip regardless of the persisted order.
  QString pinned_first_id_;

  ///< When true this key list exposes the full category-management tools
  ///< (add button + New/Rename/Manage/Delete menu); the main-window rail does
  ///< not.
  bool category_management_enabled_ = false;

  QAction* key_id_column_action_;
  QAction* algo_column_action_;
  QAction* create_date_column_action_;
  QAction* expire_date_column_action_;
  QAction* owner_trust_column_action_;
  QAction* subkeys_number_column_action_;
  QAction* comment_column_action_;
  QAction* status_column_action_;

  QTimer* search_timer_ = nullptr;
  bool applying_tab_order_ = false;
  QString tab_order_settings_key_ = SettingItems::kKeyTabOrder.key;
  ///< Durable-cache scope holding this key list's table layout.
  QString persistence_scope_ = "global";
  QString filtered_out_text_;

  ///< When true this key list restores and persists its checked keys (subject
  ///< to the user setting). See SetRememberCheckedKeys().
  bool remember_checked_keys_ = false;

  ///< When true this key list follows the single-recipient setting. See
  ///< SetSingleCheckAllowed().
  bool single_check_allowed_ = false;

  ///< True while restore_checked_keys() drives the model, so the check signals
  ///< it causes are not mistaken for user edits and written back.
  bool restoring_checked_keys_ = false;

  ///< The Uncheck All button's plain resource icon, kept so the checked-keys
  ///< badge can be painted on and taken off again.
  QIcon uncheck_base_icon_;

  ///< Category ids currently carrying a checked-keys dot on their swatch; used
  ///< to repaint the rail only when the marked set actually changes.
  QSet<QString> marked_categories_;

  /**
   * @brief
   *
   */
  void init();

  /**
   * @brief Persist the current tab order (by object name) to settings.
   */
  void save_tab_order();

  /**
   * @brief Reorder the tabs to match the persisted orders: the per-window
   * integrated order and the shared custom-category order, merged as the
   * integrated block (primary pinned first) followed by the custom block.
   */
  void apply_saved_tab_order();

  /**
   * @brief Refresh the graphical checked-keys indicators: the badge on the
   * Uncheck All button (plus its tooltip counts) and the dots on the category
   * swatches whose tab holds checked keys.
   */
  void update_checked_indicators();

  /**
   * @brief Copy of base with a small accent dot painted in its top-right
   * corner, used to badge the Uncheck All button while keys are checked.
   */
  [[nodiscard]] auto make_badged_icon(const QIcon& base) const -> QIcon;

  /**
   * @brief Paint the accent dot that marks a checked-keys selection, ringed in
   * the window colour so it reads on any background.
   *
   * @param p painter of the icon being built
   * @param center dot centre, in the icon's logical coordinates
   * @param radius dot radius
   */
  void paint_checked_dot(QPainter& p, const QPointF& center,
                         qreal radius) const;

  /**
   * @brief Restore the persisted checked keys into the current model.
   *
   * No-op unless this key list opted in (SetRememberCheckedKeys) and the user
   * setting is on. Called after every model swap, so a refresh or a key
   * database switch keeps the working set.
   */
  void restore_checked_keys();

  /**
   * @brief Persist the checked keys of the current model.
   *
   * No-op while restoring. When the user setting is off the stored entry is
   * dropped instead, so a set from an earlier session never resurfaces.
   */
  void save_checked_keys();

  /**
   * @brief Push the single-recipient mode into the current model and show or
   * hide the Check All button to match. Called after every model swap.
   */
  void apply_check_mode();

  /**
   * @brief Delete a user-defined category after confirmation.
   *
   * Removes the grouping only; the keys themselves are untouched.
   *
   * @param id category id (must be prefixed "cat:")
   * @param name display name shown in the confirmation prompt
   */
  void delete_category(const QString& id, const QString& name);

  /**
   * @brief The key table currently shown in the stacked pages, or nullptr.
   */
  [[nodiscard]] auto current_page() const -> KeyTable*;

  /**
   * @brief The key table page registered under a category id, or nullptr.
   */
  [[nodiscard]] auto page_for_id(const QString& id) const -> KeyTable*;

  /**
   * @brief Set the context button label to the given key database name.
   */
  /// Label the key database button and say, on hover, which database that name
  /// belongs to. @p description is rich text, empty before one is chosen.
  void set_context_button_text(const QString& db_name,
                               const QString& description);

  /**
   * @brief Apply the category strip styling for the current strip mode
   * (compact colour rail vs. full-width text list).
   */
  void apply_category_strip_style();

  /**
   * @brief Resolve the display colour for a category.
   *
   * Prefers an explicit stored colour hint, then a semantic colour for known
   * built-in categories, and finally a stable colour derived from the id.
   */
  [[nodiscard]] auto resolve_category_color(const QString& id,
                                            const QString& hint) const
      -> QColor;

  /**
   * @brief Build a colour-swatch icon for a category. Built-in categories are
   * drawn as rounded squares and custom ones as circles.
   *
   * @param color the swatch colour
   * @param custom true for a user-defined category
   * @param marked true to add a small accent dot marking that this category
   * holds checked keys
   */
  [[nodiscard]] auto make_category_icon(const QColor& color, bool custom,
                                        bool marked = false) const -> QIcon;

  /**
   * @brief Row size for a category strip item.
   *
   * Set explicitly on every row: left to the delegate, the height comes out of
   * the platform style's item metrics, which are noticeably taller on Windows
   * than on Linux and stretch the compact rail's swatch spacing.
   */
  [[nodiscard]] auto category_item_size_hint() const -> QSize;

  /**
   * @brief (Re-)apply category_item_size_hint() to every row in the strip.
   */
  void apply_category_item_metrics();

  /**
   * @brief Prompt for a colour and persist it as this category's user-chosen
   * colour; all open key lists refresh their swatches.
   *
   * @param id category id
   */
  void choose_category_color(const QString& id);

  /**
   * @brief The source-list row carrying the given category id, or nullptr.
   */
  [[nodiscard]] auto item_for_id(const QString& id) const -> QListWidgetItem*;

  /**
   * @brief Select the category row with the given id, if present.
   */
  void select_category(const QString& id);

  /**
   * @brief Re-render every row's colour swatch from the current settings
   * (used after a colour change so all open key lists stay consistent).
   */
  void refresh_category_icons();

  /**
   * @brief Ask for a name and colour and create a new custom category.
   */
  void new_category();

  /**
   * @brief Edit the name and colour of a custom category.
   */
  void edit_category(const QString& id);

  /**
   * @brief
   *
   */
  void uncheck_all();

  /**
   * @brief
   *
   */
  void check_all();

  /**
   * @brief
   *
   */
  void filter_by_keyword();

  /**
   * @brief Tell the user how many keys the current search matched.
   *
   * A search that matches nothing looks exactly like an empty keyring, so the
   * count goes to the status bar and the box itself turns red when nothing
   * matched.
   *
   * @param keyword the keyword just applied, already trimmed and lower-cased
   */
  void report_search_result(const QString& keyword);

  /**
   * @brief
   *
   */
  void init_ui_visibility();

  /**
   * @brief
   *
   */
  void init_ui_style();

  /**
   * @brief
   *
   */
  void init_context_menu();

  /**
   * @brief
   *
   */
  void init_column_menu();

  /**
   * @brief
   *
   */
  void init_signals();

  /**
   * @brief
   *
   */
  void init_texts();

  /**
   * @brief
   *
   */
  void update_action_state();

  /**
   * @brief
   *
   * @param ability
   * @return true
   * @return false
   */
  [[nodiscard]] auto has_ability(KeyMenuAbility ability) const -> bool;
};

}  // namespace GpgFrontend::UI
