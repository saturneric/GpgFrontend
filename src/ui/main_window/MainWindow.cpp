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

#include "MainWindow.h"

#include <algorithm>

#include "core/function/GlobalSettingStation.h"
#include "core/function/SettingCatalog.h"
#include "core/function/openpgp/ChannelHandle.h"
#include "core/function/openpgp/KeyCategoryRepository.h"
#include "core/function/openpgp/support/KeyManagementOpSupport.h"
#include "core/model/SettingsObject.h"
#include "core/module/ModuleManager.h"
#include "core/utils/GpgUtils.h"
#include "shell/models/GpgKeyTableModel.h"
#include "shell/rules/KeyCategoryRules.h"
#include "ui/GpgFrontendApplication.h"
#include "ui/UIModuleManager.h"
#include "ui/UISignalStation.h"
#include "ui/dialog/KeyCategoryEditDialog.h"
#include "ui/function/ApplicationRestart.h"
#include "ui/function/KeyDatabaseRefresh.h"
#include "ui/function/ProfileController.h"
#include "ui/lua/LuaPlacements.h"
#include "ui/main_window/GeneralMainWindow.h"
#include "ui/main_window/ToolBarHelper.h"
#include "ui/struct/settings_object/AppearanceSO.h"
#include "ui/widgets/InfoBoardWidget.h"
#include "ui/widgets/KeyList.h"
#include "ui/widgets/StatusDockPresenter.h"
#include "ui/widgets/TextEdit.h"
#include "ui/widgets/TextEditTabWidget.h"

namespace GpgFrontend::UI {

MainWindow::MainWindow() : GeneralMainWindow("main_window") {
  this->setWindowTitle(qApp->applicationDisplayName());
  RegisterNamedQObject("main_window", this);
}

void MainWindow::Init() noexcept {
  try {
    /* get path where app was started */
    setCorner(Qt::BottomLeftCorner, Qt::LeftDockWidgetArea);
    setCorner(Qt::BottomRightCorner, Qt::RightDockWidgetArea);

    edit_ = new TextEdit(this);
    setCentralWidget(edit_);
    RegisterNamedQObject("main_window_edit", edit_);

    /* the list of Keys available*/
    m_key_list_ = new KeyList(
        UsableDefaultChannelHandle(),
        KeyMenuAbility::kREFRESH | KeyMenuAbility::kCHECK_ALL |
            KeyMenuAbility::kUNCHECK_ALL | KeyMenuAbility::kCOLUMN_FILTER |
            KeyMenuAbility::kSEARCH_BAR | KeyMenuAbility::kKEY_DATABASE |
            KeyMenuAbility::kKEY_GROUP,
        GpgKeyTableColumn::kTYPE | GpgKeyTableColumn::kNAME |
            GpgKeyTableColumn::kKEY_ID | GpgKeyTableColumn::kEMAIL_ADDRESS |
            GpgKeyTableColumn::kUSAGE | GpgKeyTableColumn::kOWNER_TRUST |
            GpgKeyTableColumn::kCOMMENT | GpgKeyTableColumn::kCREATE_DATE,
        this);

    info_board_ = new InfoBoardWidget(this);

    /* Whether a restart is needed */
    this->SlotSetRestartNeeded(0);

    // init menu bar
    this->setMenuBar(new QMenuBar());

    register_host_commands();
    create_actions();
    create_menus();
    create_tool_bars();
    create_status_bar();
    create_dock_windows();
    initWindowStyle();

    // show menu bar
    this->menuBar()->show();

    connect(this, &MainWindow::SignalRestartApplication,
            UISignalStation::GetInstance(),
            &UISignalStation::SignalRestartApplication);

    connect(this, &MainWindow::SignalUIRefresh, UISignalStation::GetInstance(),
            &UISignalStation::SignalUIRefresh);
    connect(this, &MainWindow::SignalKeyDatabaseRefresh,
            UISignalStation::GetInstance(),
            &UISignalStation::SignalKeyDatabaseRefresh);

    connect(edit_->TabWidget(), &TextEditTabWidget::currentChanged, this,
            &MainWindow::slot_switch_menu_control_mode);
    connect(edit_->TabWidget(),
            &TextEditTabWidget::SignalCurrentPageViewMounted, this,
            &MainWindow::sync_status_dock_context);
    // A mode picked from the editor's own context menu has to move the check
    // mark in the View menu too.
    connect(edit_->TabWidget(),
            &TextEditTabWidget::SignalTextDirectionModeChanged, this,
            &MainWindow::sync_text_direction_action);
    // A mounted tab view can offer the crypto operations from inside the
    // document itself. It only names one; running it stays here, so there is
    // exactly one implementation of each.
    connect(edit_->TabWidget(),
            &TextEditTabWidget::SignalCryptoOperationRequested, this,
            &MainWindow::slot_page_requested_crypto_operation);
    // What a message IS decides what may be done to it, and that changes
    // under us: decrypting one turns it into an ordinary document.
    connect(edit_->TabWidget(),
            &TextEditTabWidget::SignalCryptoOperationsChanged, this,
            &MainWindow::slot_page_crypto_operations_changed);
    // A mounted view that runs its own crypto (a note) is reported exactly
    // as the Host's own Encrypt and Decrypt are.
    connect(edit_->TabWidget(), &TextEditTabWidget::SignalModuleResult, this,
            &MainWindow::slot_result_analyse_show_helper);
    // A module page moved on to another subject: what the Status Panel says
    // is about the one it left.
    connect(edit_->TabWidget(),
            &TextEditTabWidget::SignalCurrentPageSubjectChanged, this,
            [this]() {
              if (info_board_ != nullptr) info_board_->SlotReset();
            });
    connect(UISignalStation::GetInstance(),
            &UISignalStation::SignalRefreshStatusBar, this,
            [=](const QString& message, int timeout) {
              statusBar()->showMessage(message, timeout);
            });
    connect(
        UISignalStation::GetInstance(),
        &UISignalStation::SignalMainWindowUpdateBasicOperaMenu, this,
        [=](unsigned int mask) {
          operations_menu_mask_ = mask;
          slot_update_operations_menu_by_checked_keys(operations_menu_mask_);
        });
    connect(UISignalStation::GetInstance(),
            &UISignalStation::SignalMainWindowOpenFile, this,
            &MainWindow::SlotOpenFile);

    // Launch Services reuses a running instance rather than starting a second
    // one, so a double-clicked package reaches this process as an event instead
    // of some new process's command line. Routed through the same call the
    // Profiles menu uses, so the two cannot drift apart.
    if (auto* gf_app = qobject_cast<GpgFrontendApplication*>(qApp);
        gf_app != nullptr) {
      connect(gf_app, &GpgFrontendApplication::SignalDocumentPending, this,
              &MainWindow::slot_drain_pending_documents);

      // Whatever arrived while this window was being built emitted its signal
      // before the connection above existed. Deferred rather than called here,
      // because the drain can put a modal box on screen and this window has not
      // been shown yet.
      QTimer::singleShot(0, this, &MainWindow::slot_drain_pending_documents);
    }

#ifndef Q_OS_WINDOWS
    // check if GnuPG is configured to use a GUI pinentry, and if not, show a
    // warning message to the user
    if (GetGSS().IsEngineSupported(OpenPGPEngine::kGNUPG)) {
      connect(this, &MainWindow::SignalLoaded, this, [=]() {
        QTimer::singleShot(3000, [self = QPointer<MainWindow>(this)]() -> void {
          if (self && DecidePinentry().isEmpty()) {
            QMessageBox::warning(
                self, tr("GUI Pinentry Not Found"),
                tr("No suitable *graphical* Pinentry program was found on your "
                   "system.\n\n"
                   "Please install a GUI-based Pinentry (e.g., 'pinentry-qt', "
                   "'pinentry-gnome3', or 'pinentry-mac' on macOS).\n\n"
                   "Without a GUI Pinentry, GnuPG cannot prompt you for "
                   "passwords or passphrases.\n\n"
                   "After installing it, please restart GpgFrontend. The "
                   "configuration file will be updated automatically."));
          }
        });
      });
    }
#endif

    popup_menu_ = new QMenu(this);

    popup_menu_->addAction(append_selected_keys_act_);
    popup_menu_->addAction(append_key_create_date_to_editor_act_);
    popup_menu_->addAction(append_key_expire_date_to_editor_act_);
    popup_menu_->addAction(append_key_fingerprint_to_editor_act_);
    popup_menu_->addSeparator();
    popup_menu_->addAction(copy_mail_address_to_clipboard_act_);
    popup_menu_->addAction(copy_key_default_uid_to_clipboard_act_);
    popup_menu_->addAction(copy_key_id_to_clipboard_act_);
    popup_menu_->addAction(set_owner_trust_of_key_act_);

    add_key_2_category_menu_ = popup_menu_->addMenu(tr("Add To Category"));

    popup_menu_->addSeparator();
    popup_menu_->addAction(show_key_details_act_);

    Lua::LuaPlacements::AttachMenu("key.list.context", popup_menu_, [this]() {
      return Lua::LuaPlacements::KeyListContext(m_key_list_);
    });

    connect(m_key_list_, &KeyList::SignalRequestContextMenu, this,
            &MainWindow::slot_popup_menu_by_key_list);
    connect(m_key_list_, &KeyList::SignalRefreshDatabase, this,
            [=]() { slot_update_engine_status(); });

    // A key database can also be switched or reloaded without the key list
    // asking for it, and the engine reading would sit there stale.
    connect(UISignalStation::GetInstance(),
            &UISignalStation::SignalKeyDatabaseRefreshDone, this,
            [this]() { slot_update_engine_status(); });

    // Nor when a new set of key databases replaces the one in use: the key
    // list moves to its new channel first (it connected first), then this
    // reads it.
    connect(UISignalStation::GetInstance(),
            &UISignalStation::SignalKeyDatabaseRuntimeChanged, this,
            [this]() { slot_update_engine_status(); });
    connect(UISignalStation::GetInstance(),
            &UISignalStation::SignalKeyDatabaseChannelsSuspended, this,
            [this]() { slot_update_engine_status(); });

    connect(this, &MainWindow::SignalLoaded, this, [this]() {
      QTimer::singleShot(100, this,
                         [self = QPointer<MainWindow>(this)]() -> void {
                           if (self == nullptr) return;
                           self->slot_maybe_show_wizard();
                         });
    });

    // restore settings and window state
    restore_settings();

    // Important: restore window geometry before restoring QMainWindow dock
    // state. Otherwise docks may be restored against a too-small default window
    // size.
    RestoreSettingsOnce();

    // If no previous state is saved, apply a default layout after the event
    // loop starts.
    const bool state_restored = restoreWindowState();
    QTimer::singleShot(0, this, [this, state_restored]() -> void {
      if (!state_restored) {
        apply_default_layout();
      }
    });

    info_board_->AssociateTabWidget(edit_->TabWidget());

    slot_switch_menu_control_mode(0);

    // check for invalid key databases and notify the user
    check_and_notify_invalid_key_dbs();

    // update the OpenPGP engine status in the status bar
    slot_update_engine_status();

    // loading process is done
    emit SignalLoaded();

    // notify other modules that application is loaded
    Module::TriggerEvent("APPLICATION_LOADED");
    Lua::LuaPlacements::Notify("app.ui_ready", edit_->CurTextPage());

    // The UI events a module's script may subscribe to. A closed set, fed
    // from the Host's own signals; see LuaModuleRuntime::Events().
    connect(edit_->TabWidget(), &TextEditTabWidget::currentChanged, this,
            [this](int) {
              Lua::LuaPlacements::Notify("document.activated",
                                         edit_->CurTextPage());
            });
    connect(UISignalStation::GetInstance(),
            &UISignalStation::SignalKeyDatabaseRefreshDone, this, [this]() {
              Lua::LuaPlacements::Notify("key_database.refreshed",
                                         edit_->CurTextPage());
            });
  } catch (...) {
    LOG_W() << tr("A critical error occurred while loading GpgFrontend.");
    QMessageBox::critical(
        nullptr, tr("Loading Failed"),
        tr("A critical error occurred while loading GpgFrontend."));
    // Out through the event loop about to start, so the core and the profile
    // are shut down in order. exit() here ran the static destructors under a
    // core still at work, and left a profile opened from a file on disk.
    LeaveApplication(kNonRestartCode);
  }
}

void MainWindow::restore_settings() {
  auto settings = GetSettings();
  if (!settings.contains(SettingItems::kNonAsciiAtFileOperation.key)) {
    SettingItems::kNonAsciiAtFileOperation.Write(settings, true);
  }

  show_wizard_on_startup_ = SettingItems::kShowWizard.Read(settings);

  AppearanceSO const appearance(SettingsObject("general_settings_state"));

  // icon_size_ / icon_style_ come from the same settings object; the base class
  // owns that read so every main window agrees on the metrics.
  reloadAppearanceSettings();

  crypt_tool_bar_->clear();
  for (const auto& button : crypt_family_buttons_) {
    if (button != nullptr) button->deleteLater();
  }
  crypt_family_buttons_.clear();

  // Which actions the user offered themselves; the toolbar shows exactly the
  // ones whose bit is set, the variants of one operation behind one button.
  const std::array<std::pair<GpgOperation, QAction*>, 7> operas{{
      {kENCRYPT, encrypt_act_},
      {kDECRYPT, decrypt_act_},
      {kSIGN, sign_act_},
      {kVERIFY, verify_act_},
      {kENCRYPT_SIGN, encrypt_sign_act_},
      {kDECRYPT_VERIFY, decrypt_verify_act_},
      {kSYMMETRIC_ENCRYPT, sym_encrypt_act_},
  }};
  const auto action_of = [&operas](GpgOperation opera) -> QAction* {
    for (const auto& [o, act] : operas) {
      if (o == opera) return act;
    }
    return nullptr;
  };

  for (const auto& family :
       GroupCryptoOperas(appearance.tool_bar_crypto_operas_type,
                         appearance.tool_bar_crypto_default_operas)) {
    QList<QAction*> actions;
    for (const auto opera : family) actions.append(action_of(opera));

    if (actions.size() == 1) {
      crypt_tool_bar_->addAction(actions.front());
      continue;
    }

    // GroupCryptoOperas() keeps them last, so they are the tail.
    const auto faces = std::count_if(
        family.cbegin(), family.cend(),
        [](GpgOperation o) { return (kNeverDefaultOperas & o) == 0; });

    auto* button = new QToolButton(this);
    SetupActionFamilyToolButton(button, actions, faces, icon_style_,
                                icon_size_);
    crypt_tool_bar_->addWidget(button);
    crypt_family_buttons_.append(button);
  }

  apply_tool_bar_appearance();
}

void MainWindow::closeEvent(QCloseEvent* event) {
  // Not while key database changes are being applied: closing tears the core
  // down under a folder being moved, and the stored list would name a folder
  // that is not there yet. Closed once they are.
  if (IsApplyingKeyDatabaseChanges()) {
    event->ignore();
    static const auto kPendingName = QStringLiteral("gf-pending-close");
    delete findChild<QObject*>(kPendingName, Qt::FindDirectChildrenOnly);
    auto* once = new QObject(this);
    once->setObjectName(kPendingName);
    connect(UISignalStation::GetInstance(),
            &UISignalStation::SignalKeyDatabaseChangesApplied, once,
            [this, once]() {
              once->deleteLater();
              close();
            });
    return;
  }

  if (!edit_->MaybeSaveAnyTab()) {
    event->ignore();
    return;
  }

  // After the tabs, and before anything is torn down: a profile opened from a
  // file is running out of a copy that this process deletes on the way out, so
  // this is the last moment the changes can be kept. Packing takes long enough
  // to need a progress dialog, so the close is held and repeated from the
  // callback rather than run inside this handler.
  if (!MaybeWriteBackPackageSession(this, [this]() { close(); })) {
    event->ignore();
    return;
  }

  // A temporary profile has no file to go back into: everything in it goes
  // with this window, so the only question is whether to go ahead.
  if (!ConfirmDiscardTemporarySession(this)) {
    event->ignore();
    return;
  }

  // Only now that the close is certain. Both of the paths above can refuse
  // or defer the close, so telling modules earlier would be telling them
  // something that may not happen -- and this event is deliberately not a
  // veto, so it must only ever fire when the answer is already yes.
  Module::TriggerEvent("MAIN_WINDOW_CLOSING");

  // The write-back above can defer the close and call back into close(), and
  // blanking the pages before that would throw the content away under a close
  // that had not been decided yet.
  edit_->WipeAllTabs();
  info_board_->SlotReset();

  // A collapsed panel is saved at its expanded height; see the guard.
  const StatusDockPresenter::ExpandedForSaveGuard expanded_for_save(
      status_dock_presenter_);
  GeneralMainWindow::closeEvent(event);
}

auto MainWindow::create_action(const QString& id, const QString& name,
                               const QString& icon, const QString& too_tip,
                               const QList<QKeySequence>& shortcuts)
    -> QAction* {
  auto* action = new QAction(name, this);
  // Reachable by id from outside the class: buffered_actions_ is private, and
  // the menu text is translated.
  action->setObjectName(id);

  if (!icon.isEmpty()) {
    action->setIcon(QIcon(icon));
  }

  action->setToolTip(too_tip);
  action->setStatusTip(too_tip);

  if (!shortcuts.isEmpty()) {
    action->setShortcuts(
        QList<QKeySequence>{shortcuts.cbegin(), shortcuts.cend()});
  }

  buffered_actions_.insert(id, {action});
  return action;
}

void MainWindow::slot_popup_menu_by_key_list(QContextMenuEvent* event,
                                             KeyTable* key_table) {
  if (event == nullptr || key_table == nullptr) return;

  const auto key_table_name = key_table->objectName();

  LOG_D() << "current key table object name: " << key_table_name;

  auto if_owner_trust_level_supported = IsOpSupported<SetOwnerTrustLevelOpTag>(
      m_key_list_->GetCurrentGpgContextChannel());
  set_owner_trust_of_key_act_->setVisible(if_owner_trust_level_supported);

  populate_key_category_menu(m_key_list_->GetCurrentGpgContextChannel(),
                             key_table_name);

  popup_menu_->popup(event->globalPos());
}

void MainWindow::populate_key_category_menu(int channel,
                                            const QString& current_tab_id) {
  if (add_key_2_category_menu_ == nullptr) return;
  add_key_2_category_menu_->clear();

  auto key = m_key_list_->GetSelectedKey();
  add_key_2_category_menu_->setDisabled(key == nullptr);
  if (key == nullptr) return;

  const auto key_id = key->ID();
  auto& repo = KeyCategoryRepository::GetInstance(channel);

  // Asked when an entry is chosen, not when the menu was filled: a reload of
  // the key databases can land while the menu or the name prompt is open, and
  // the channel it was filled from is then reclaimed. The same database is
  // found again by id; -1 when it is gone.
  const auto database_id = LookupChannelHandle(channel).database_id;
  const auto live_channel = [channel, database_id]() -> int {
    if (!IsRetiredChannelHandle(channel)) return channel;
    return database_id.isEmpty() ? -1 : ResolveDatabaseHandle(database_id);
  };

  // When viewing a custom category tab, offer to remove the key from it.
  if (IsCustomCategoryId(current_tab_id) &&
      repo.Contains(current_tab_id, key_id)) {
    auto* remove_act =
        add_key_2_category_menu_->addAction(tr("Remove From This Category"));
    connect(remove_act, &QAction::triggered, this, [=]() {
      const auto target = live_channel();
      if (target < 0) return;
      KeyCategoryRepository::GetInstance(target).RemoveKeyFromCategory(
          current_tab_id, key_id);
      emit UISignalStation::GetInstance() -> SignalKeyCategoriesChanged();
      emit SignalUIRefresh();
    });
    add_key_2_category_menu_->addSeparator();
  }

  for (const auto& c : repo.Fetch()) {
    if (c.builtin) continue;  // built-in tabs are not repository categories

    auto* act = add_key_2_category_menu_->addAction(c.name);
    act->setCheckable(true);
    act->setChecked(repo.Contains(c.id, key_id));
    const auto category_id = c.id;
    connect(act, &QAction::triggered, this, [=](bool checked) {
      const auto target = live_channel();
      if (target < 0) return;
      auto& r = KeyCategoryRepository::GetInstance(target);
      if (checked) {
        r.AddKey2Category(category_id, key_id);
      } else {
        r.RemoveKeyFromCategory(category_id, key_id);
      }
      emit UISignalStation::GetInstance() -> SignalKeyCategoriesChanged();
      emit SignalUIRefresh();
    });
  }

  add_key_2_category_menu_->addSeparator();
  auto* new_act = add_key_2_category_menu_->addAction(tr("New Category..."));
  connect(new_act, &QAction::triggered, this, [=]() {
    const auto target = live_channel();
    if (target < 0) return;
    auto* dialog = new KeyCategoryEditDialog(
        target, {}, {key_id}, m_key_list_->GetCategoryColors(), this);
    connect(dialog, &KeyCategoryEditDialog::SignalSaved, this,
            &MainWindow::SignalUIRefresh);
    dialog->show();
  });
}

auto MainWindow::GetCurrentGpgContextChannel() const -> int {
  return m_key_list_->GetCurrentGpgContextChannel();
}

auto MainWindow::check_and_notify_invalid_key_dbs() -> void {
  auto key_dbs = GetAllKeyDatabaseInfoBySettings();
  auto active_dbs = GetGpgKeyDatabaseInfos();

  // 1. Filter and identify invalid databases
  QString details;
  int invalid_count = 0;

  for (const auto& key_db : key_dbs) {
    bool is_active = std::find_if(active_dbs.begin(), active_dbs.end(),
                                  [key_db](const KeyDatabaseInfo& i) -> bool {
                                    return i.name == key_db.name;
                                  }) != active_dbs.end();

    if (!key_db.valid || !is_active) {
      invalid_count++;
      details +=
          tr("Name: %1").arg(KeyDatabaseDisplayName(key_db.id, key_db.name)) +
          "\n" + tr("Path: %1").arg(key_db.origin_path) + "\n\n";
    }
  }

  // If everything is valid, just log and exit
  if (invalid_count == 0) {
    LOG_D() << "No invalid key databases detected.";
    return;
  }

  // 2. Configure the Message Box
  auto* msg_box = new QMessageBox(this);
  msg_box->setIcon(QMessageBox::Warning);
  msg_box->setWindowTitle(tr("Invalid Key Databases"));
  msg_box->setAttribute(Qt::WA_DeleteOnClose);

  // Main summary text (Large font)
  msg_box->setText(
      tr("Detected %n invalid key database(s).", nullptr, invalid_count));
  // Secondary description text
  msg_box->setInformativeText(
      tr("The application cannot load these databases. "
         "Please review the details below and fix the issues in the GnuPG "
         "Controller."));

  // Technical details hidden behind the "Show Details..." button
  msg_box->setDetailedText(details);
  msg_box->addButton(QMessageBox::Ignore);

  // 3. Execute and Handle Interaction
  LOG_W() << "invalid key databases detected, count:" << invalid_count;
  msg_box->show();
}

void MainWindow::ApplyAppearanceSettingsToOpenedWidgets() {
  if (edit_ != nullptr && edit_->TabWidget() != nullptr) {
    auto* tab_widget = edit_->TabWidget();

    for (int i = 0; i < tab_widget->count(); ++i) {
      auto* page = qobject_cast<PlainTextEditorPage*>(tab_widget->widget(i));
      if (page == nullptr) continue;

      page->ApplyAppearanceSettings();
    }
  }

  if (info_board_ != nullptr) info_board_->ApplyAppearanceSettings();

  sync_text_direction_action();

  // Reaches the main windows this one does not own, first among them the key
  // management window.
  emit UISignalStation::GetInstance() -> SignalAppearanceSettingsChanged();
}

}  // namespace GpgFrontend::UI
