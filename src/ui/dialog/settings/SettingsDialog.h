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

#include "ui/dialog/GeneralDialog.h"
#include "ui/dialog/settings/SettingsPageOrder.h"

namespace GpgFrontend::UI {

namespace Lua {
class NativeSettingsPage;
}

class GeneralTab;
class AppearanceTab;
class NetworkTab;
class KeyDatabasesTab;
class KeyGenerationTab;
class GnuPGTab;
class RpgpTab;
class AdvancedTab;

/**
 * @brief
 *
 */
class SettingsDialog : public GeneralDialog {
  Q_OBJECT

 public:
  /**
   * @brief Construct a new Settings Dialog object
   *
   * @param parent
   */
  explicit SettingsDialog(QWidget* parent = nullptr);

  /**
   * @brief Deletes the pages never shown, which the dialog may not own yet.
   */
  ~SettingsDialog() override;

  GeneralTab* general_tab_;        ///<
  AppearanceTab* appearance_tab_;  ///<
  NetworkTab* network_tab_;        ///<
  KeyDatabasesTab* key_dbs_tab_;   ///<
  KeyGenerationTab* key_gen_tab_;  ///<
  GnuPGTab* gnupg_tab_{};          ///< null without the GnuPG engine
  RpgpTab* rpgp_tab_;              ///<
  AdvancedTab* advanced_tab_;      ///<

  /**
   * @brief The name of the language entry that follows the system.
   *
   * @return the translated "System Default"
   */
  static auto SystemDefaultLanguageName() -> QString;

 public slots:

  /**
   * @brief
   *
   */
  void SlotAccept();

 private slots:

  /**
   * @brief Record a restart declared by a module-owned page.
   *
   * Module pages are not known at compile time, so this is connected by
   * introspection to whichever of them declares SignalRestartNeeded(int); the
   * page is identified through sender().
   *
   * @param mode restart depth the page is asking for
   */
  void slot_module_restart_needed(int mode);

 signals:

  /**
   * @brief
   *
   * @param needed
   */
  void SignalRestartNeeded(int);

  /**
   * @brief Emitted after appearance settings are applied.
   */
  void SignalAppearanceChanged();

 protected:
  /**
   * @brief
   *
   * @param event
   */
  void showEvent(QShowEvent* event) override;

  /**
   * @brief Keep the search field's keys from reaching the dialog.
   *
   * QLineEdit ignores Return, so without this Enter would fall through to the
   * default button and close the dialog on someone who was only searching. The
   * arrow keys are forwarded to the list, so a search can be finished with the
   * keyboard alone.
   *
   * @param watched the search field
   * @param event the event being delivered
   * @return true when the event was consumed here
   */
  auto eventFilter(QObject* watched, QEvent* event) -> bool override;

 private:
  /**
   * @brief Record that an edit on a page only takes effect after a restart.
   *
   * Keeps the deepest restart requested — a later shallow change must never
   * downgrade a pending deep restart.
   *
   * @param mode restart depth this change needs
   * @param page tab title, listed back to the user on confirmation
   */
  void declare_restart(int mode, const QString& page);

  /**
   * @brief Ask the user whether to save the changes that need a restart.
   *
   * @return true to go ahead and save, false to discard the pending changes
   */
  auto confirm_restart() -> bool;

  /**
   * @brief Ask whether to apply although operations will be left finishing on
   * databases the change removes or points elsewhere.
   *
   * @param running what OperationsLeftRunning() reported
   * @return true to apply
   */
  auto confirm_operations_left_running(const QStringList& running) -> bool;

  /**
   * @brief Reload every tab from the settings store, dropping pending edits.
   */
  void revert_all_tabs();

  /**
   * @brief Whether @p page was given a place in the dialog.
   *
   * A page that was not (Network in a sandbox, an engine this build lacks) is
   * hidden, and neither applied nor reloaded.
   */
  [[nodiscard]] auto is_offered(QWidget* page) const -> bool;

  /**
   * @brief Collect the settings pages module UI scripts mounted.
   *
   * Each mount's native widget is created once, here, producing a page that
   * belongs to this dialog instance.
   *
   * @return QList<SettingsPageDescriptor> the pages, in mount order
   */
  auto collect_module_pages() -> QList<SettingsPageDescriptor>;

  /**
   * @brief One navigable page of the dialog.
   *
   * Pages are registered in display order; the section a page belongs to is
   * carried here rather than in a separate structure so a section header can
   * be emitted lazily, when its first available page shows up. Which pages are
   * available depends on the sandbox and on engine support.
   */
  struct SettingsPage {
    QWidget* page;         ///< the page widget itself
    QString title;         ///< sidebar row, heading, restart confirmation
    QString section;       ///< group header this page lives under
    QStringList keywords;  ///< extra search terms, beyond the title
  };

  /**
   * @brief Register @p page and give it a row in the navigation list.
   *
   * Inserts the section header first if this is the section's first page.
   *
   * @param page the page widget, wrapped in a scroll area for the stack
   * @param title display name
   * @param section group header text
   * @param keywords additional terms the search should match on
   */
  void add_page(QWidget* page, const QString& title, const QString& section,
                const QStringList& keywords);

  /**
   * @brief Put the page at stack @p index into its scroll area, if it is not
   * there yet.
   *
   * Pages join the dialog the first time they are shown. A page in a scroll
   * area is laid out when it is put there, and the off-screen first render
   * before the dialog maps (GeneralDialog) delivers pending resize events to
   * every widget in the dialog, hidden pages included: with all twelve pages
   * in, those two were most of what opening Settings still cost, for pages
   * the user may never look at.
   */
  void attach_page(int index);

  /**
   * @brief Give every page not yet shown the dialog as its parent, hidden.
   *
   * Done before the pages apply or revert: one may ask the user something
   * (Key Databases, about a list it cannot read), and a page with no parent
   * would anchor that question to no window at all.
   */
  void adopt_pending_pages();

  /**
   * @brief Show only the rows matching @p text, hiding emptied sections.
   *
   * Only the list is filtered: every page stays alive in the stack, so edits
   * made on a page that later gets filtered out are still applied on OK.
   *
   * @param text what the user typed, empty to show everything
   */
  void filter_pages(const QString& text);

  /**
   * @brief Select the first page row that is currently visible.
   */
  void select_first_visible_page();

  QListWidget* nav_list_;                 ///< sections + page rows
  QStackedWidget* page_stack_;            ///< scroll-wrapped pages
  QLineEdit* search_edit_;                ///< filters nav_list_
  QLabel* page_title_label_;              ///< heading above the page
  QList<SettingsPage> pages_;             ///< registered pages, in order
  QHash<QWidget*, int> nav_row_of_page_;  ///< page widget -> nav row
  /// Stack index -> a page not yet shown, so not yet in its scroll area.
  QHash<int, QWidget*> pending_pages_;
  QDialogButtonBox* button_box_;          ///<
  /// Module-owned pages, guarded: a page is destroyed with the stack it sits
  /// in, and apply runs while the dialog is on its way out.
  QList<QPointer<Lua::NativeSettingsPage>> native_pages_;
  QHash<QWidget*, QString> module_page_titles_;  ///< for restart confirmation
  int restart_mode_{kNonRestartCode};            ///<
  QStringList restart_pages_;                    ///< pages with such a change
  bool suppress_restart_declaration_{false};     ///< set while reverting
  bool accepting_{false};                        ///< inside SlotAccept()
  /// A page changed something that takes effect when the key databases are
  /// opened again; applied live on OK, see ApplyKeyDatabaseChanges().
  bool runtime_apply_needed_{false};
};

}  // namespace GpgFrontend::UI
