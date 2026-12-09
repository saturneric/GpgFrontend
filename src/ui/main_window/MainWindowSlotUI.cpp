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
#include "core/GFConstants.h"
#include "core/function/GlobalSettingStation.h"
#include "core/function/openpgp/ChannelHandle.h"
#include "core/function/openpgp/support/KeyGenerationOpSupport.h"
#include "core/model/SettingsObject.h"
#include "core/module/ModuleManager.h"
#include "core/profile/ProfileLock.h"
#include "core/profile/ProfilePackage.h"
#include "core/profile/ProfileSession.h"
#include "core/struct/settings_object/KeyDatabaseListSO.h"
#include "core/thread/Task.h"
#include "core/thread/TaskRunnerGetter.h"
#include "core/utils/AsyncUtils.h"
#include "core/utils/BuildInfoUtils.h"
#include "core/utils/CommonUtils.h"
#include "core/utils/GpgUtils.h"
#include "sdk/GFSDKTypes.h"
#include "shell/rules/EncryptBlockReason.h"
#include "ui/GpgFrontendApplication.h"
#include "ui/UISignalStation.h"
#include "ui/dialog/LogViewDialog.h"
#include "ui/dialog/MetaListDialog.h"
#include "ui/dialog/Wizard.h"
#include "ui/dialog/profile/ProfileExportDialog.h"
#include "ui/dialog/settings/SettingsDialog.h"
#include "ui/function/FilePanelPath.h"
#include "ui/function/GpgOperaHelper.h"
#include "ui/function/KeyDatabaseRefresh.h"
#include "ui/function/ProfileController.h"
#include "ui/lua/LuaMounts.h"
#include "ui/main_window/KeyMgmt.h"
#include "ui/widgets/KeyList.h"
#include "ui/widgets/PlainTextEditorPage.h"
#include "ui/widgets/StatusDockPresenter.h"
#include "ui/widgets/StatusIndicatorBar.h"
#include "ui/widgets/TextEdit.h"

namespace GpgFrontend::UI {

namespace {

/// How many profiles the recent list offers. Long enough to be useful, short
/// enough that the menu stays a shortcut rather than a second profile manager.
constexpr int kRecentProfileLimit = 8;

}  // namespace

void MainWindow::SlotSetStatusBarText(const QString& text) {
  statusBar()->showMessage(text, 20000);
}

void MainWindow::slot_start_wizard() {
  auto* wizard = new Wizard(this);
  wizard->setAttribute(Qt::WA_DeleteOnClose);
  wizard->setWindowModality(Qt::ApplicationModal);

#ifdef Q_OS_MACOS
  wizard->setWindowFlag(Qt::Dialog, true);
#endif

  // Picking a language in the wizard only reaches the rest of the interface
  // after a reload, handled the same way as the settings dialog so unsaved
  // tabs still get their prompt first.
  connect(wizard, &Wizard::SignalRestartNeeded, this,
          &MainWindow::SlotSetRestartNeeded);

  connect(wizard, &QDialog::finished, this, [this]() {
    if (restart_mode_ == kNonRestartCode) return;

    auto ok = edit_->MaybeSaveAnyTab();
    if (ok) emit SignalRestartApplication(restart_mode_);

    // The wizard is reachable from the menu at any time, so a declined save
    // must not leave a restart armed for whatever closes next.
    restart_mode_ = kNonRestartCode;
  });

  wizard->open();

  QTimer::singleShot(0, wizard, [wizard]() {
    wizard->raise();
    wizard->activateWindow();
  });
}

void MainWindow::slot_maybe_show_wizard() {
  if (wizard_checked_) {
    return;
  }
  wizard_checked_ = true;

  if (!show_wizard_on_startup_) {
    LOG_D() << "Wizard on startup is disabled. Skipping wizard.";
    return;
  }

  if (!isVisible()) {
    LOG_W() << "Main window is not visible yet. Skipping startup wizard.";
    return;
  }

  slot_start_wizard();
}

void MainWindow::slot_show_log_view() {
  auto* dialog = new LogViewDialog(this);
  dialog->setAttribute(Qt::WA_DeleteOnClose);
  dialog->show();
  dialog->raise();
}

void MainWindow::slot_open_key_management() {
  auto* dialog = new KeyMgmt(this);
  dialog->setWindowModality(Qt::ApplicationModal);
  dialog->show();
  dialog->raise();
}

void MainWindow::slot_default_file_tab() {
  edit_->SlotOpenDefaultFileBrowserTab();
}

void MainWindow::slot_open_file_tab() { edit_->SlotNewFileBrowserTab(); }

void MainWindow::slot_open_file_tab_with_directory() {
  edit_->SlotNewFileBrowserTabWithDirectory();
}

void MainWindow::slot_open_profile_package() {
  const auto path = QFileDialog::getOpenFileName(this, tr("Open Profile File"),
                                                 GetDefaultUserFilePath(),
                                                 ProfilePackageNameFilter());
  if (path.isEmpty()) return;

  open_profile_package_path(path);
}

void MainWindow::slot_drain_pending_documents() {
  auto* app = qobject_cast<GpgFrontendApplication*>(qApp);
  if (app == nullptr) return;

  // Still drained where profiles are not offered, just not acted on: the queue
  // would otherwise grow for the life of the process. Nothing is said to the
  // user either, because such a build does not claim the document type in the
  // first place — anything arriving here came from a file manager that has not
  // caught up yet.
  const auto profiles_offered = !IsRunningInAppSandbox();

  for (auto path = app->TakePendingProfilePackage(); !path.isEmpty();
       path = app->TakePendingProfilePackage()) {
    if (profiles_offered) open_profile_package_path(path);
  }
}

void MainWindow::open_profile_package_path(const QString& path) {
  // Double-clicking the file this window is already showing should bring that
  // window forward, not report that it is open in another window and name this
  // very process as the other one.
  if (IsCurrentPackageSession(path)) {
    raise();
    activateWindow();
    return;
  }

  const auto result = OpenProfileInNewWindow({.package_path = path});
  if (!result.Ok()) {
    QMessageBox::warning(this, tr("Cannot Open Profile"), result.detail,
                         QMessageBox::Ok);
  }
}

void MainWindow::handle_profile_package_from_file_view(const QString& path) {
  // The file this window is already running: raising it is the whole answer,
  // and asking open-or-import here would be a question with no right answer.
  if (IsCurrentPackageSession(path)) {
    raise();
    activateWindow();
    return;
  }

  switch (AskProfilePackageAction(this, path)) {
    case ProfilePackageAction::kOPEN:
      open_profile_package_path(path);
      break;
    case ProfilePackageAction::kIMPORT:
      ImportProfileInteractive(this, path);
      break;
    case ProfilePackageAction::kCANCEL:
      break;
  }
}

void MainWindow::slot_refresh_recent_profiles() {
  // Null where profiles are not offered, and the only connection to this slot
  // is made alongside the menu itself — so this is unreachable there rather
  // than merely unlikely. Guarded anyway: a slot is reachable by name.
  if (recent_profile_menu_ == nullptr) return;

  recent_profile_menu_->clear();

  const auto recent = RecentProfiles(kRecentProfileLimit);
  if (recent.isEmpty()) {
    // A disabled row rather than an empty menu: an empty menu reads as broken,
    // and on a fresh installation there genuinely is nothing to list yet.
    auto* empty = recent_profile_menu_->addAction(tr("Nothing opened yet"));
    empty->setEnabled(false);
    return;
  }

  for (const auto& entry : recent) {
    auto* act = recent_profile_menu_->addAction(entry.name);
    act->setToolTip(entry.root);

    // Said here rather than discovered on click: the launch would refuse, and
    // a menu entry that only ever fails is worse than one that explains itself.
    if (ProfileLock::Probe(entry.root).status ==
        ProfileLockStatus::kHELD_ELSEWHERE) {
      act->setText(tr("%1  (open in another window)").arg(entry.name));
      act->setEnabled(false);
      continue;
    }

    const auto id = entry.id;
    connect(act, &QAction::triggered, this, [this, id]() {
      const auto result = OpenProfileInNewWindow({.profile_id = id});
      if (!result.Ok()) {
        QMessageBox::warning(this, tr("Cannot Open Profile"), result.detail,
                             QMessageBox::Ok);
      }
    });
  }
}

void MainWindow::slot_export_profile() {
  // The storage, not the root: the sizes shown come from areas the accessor
  // knows about, one of which is not on the filesystem at all. Shown rather
  // than exec()'d, so nothing waits in a nested event loop.
  auto* dialog = new ProfileExportDialog(
      CurrentProfileDisplayName(), ProfileSession::Instance().Accessor(), this);
  dialog->setAttribute(Qt::WA_DeleteOnClose);
  connect(dialog, &QDialog::accepted, this,
          [this, dialog]() { export_profile(dialog); });
  dialog->open();
}

void MainWindow::export_profile(const ProfileExportDialog* dialog) {
  // Gathered by the core, which the phone application's export shares.
  auto request = GatherOpenProfileExport(CurrentProfileDisplayName());
  request.dest_path = dialog->DestinationPath();
  request.include_workspace = dialog->IncludeWorkspace();
  request.protection = dialog->Protection();
  request.passphrase = dialog->Passphrase();

  if (request.secure_members.isEmpty()) {
    QMessageBox::critical(
        this, tr("Cannot Export Profile"),
        tr("The application key is not available, so the profile could not be "
           "packed."),
        QMessageBox::Ok);
    return;
  }

  auto result = std::make_shared<ProfilePackageWriteResult>();
  GpgOperaHelper::WaitForOpera(
      this, tr("Exporting Profile"), [=](const OperaWaitingHd& op_hd) {
        RunOperaAsync(
            [=](const DataObjectPtr&) -> GFOperaStatus {
              *result = ExportProfilePackage(request);
              return result->ok ? 0 : -1;
            },
            [=](GFOperaStatus, const DataObjectPtr&) {
              op_hd();

              if (!result->ok) {
                QMessageBox::critical(this, tr("Cannot Export Profile"),
                                      result->error, QMessageBox::Ok);
                return;
              }

              // Named in rows rather than in a paragraph: where the file is
              // and how big it came out, now that both are facts.
              const QFileInfo written(request.dest_path);
              MetaListDialog done(tr("Profile Exported"),
                                  tr("\"%1\" was saved as an encrypted backup.")
                                      .arg(request.manifest.display_name),
                                  this);
              done.AddSection(
                  {}, BuildProfileExportDoneRows(
                          written, written.exists() ? written.size() : -1));

              // What never travels was said on the wizard's first page, in
              // words; the raw top-level names are internal file names that
              // read as noise here, so they go to the log instead.
              if (!result->skipped.isEmpty()) {
                LOG_I() << "profile export left out:" << result->skipped;
              }

              done.AddNote(
                  tr("Keep your passphrase safe. Without it, this file "
                     "cannot be opened, and it cannot be recovered."));
              done.AddButton(tr("Done"), QDialogButtonBox::AcceptRole);
              const auto show_folder = done.AddButton(
                  tr("Show in Folder"), QDialogButtonBox::ActionRole);
              done.exec();

              if (done.Choice() == show_folder) {
                QDesktopServices::openUrl(
                    QUrl::fromLocalFile(written.absolutePath()));
              }
            },
            "export_profile_package");
      });
}

void MainWindow::sync_status_dock_context() {
  // Opted into by the page's document view, never inferred from having one.
  if (status_dock_presenter_ == nullptr) return;
  const auto* text_page = edit_->CurPageTextEdit();
  const auto* module_page = edit_->TabWidget()->CurModulePage();
  status_dock_presenter_->SetPage(
      edit_->CurPage(),
      (text_page != nullptr && text_page->PrefersCompactStatusDock()) ||
          (module_page != nullptr && module_page->PrefersCompactStatusDock()));
}

void MainWindow::slot_switch_menu_control_mode(int index) {
  auto disable = false;
  if (index == -1) disable = true;
  if (edit_->CurFilePage() != nullptr) disable = true;
  // A module's page (a mailbox) has no text to edit, print, save or find in.
  // Only the crypto actions may apply, to its subject, and the mask below
  // decides those.
  const auto* module_page = edit_->TabWidget()->CurModulePage();
  if (module_page != nullptr) disable = true;

  print_act_->setDisabled(disable);
  // A document its module keeps may have nothing to save yet -- a note
  // still encrypted, say -- and says so.
  const auto* module_doc = edit_->CurPageTextEdit();
  const bool save_refused =
      module_doc != nullptr &&
      ((module_doc->IsModulePersisted() && !module_doc->ModuleSaveAllowed()) ||
       module_doc->AwaitsModule());
  // A file still being read, or one that could not be read, is not the file
  // yet: it is neither saved over it nor operated on.
  const bool unread = module_doc != nullptr && !module_doc->ReadDone();
  save_act_->setDisabled(disable || save_refused || unread);
  save_as_act_->setDisabled(disable || save_refused || unread);
  cut_act_->setDisabled(disable);
  copy_act_->setDisabled(disable);
  paste_act_->setDisabled(disable);
  // A page closes like any tab; a file page keeps its old rule.
  close_tab_act_->setDisabled(index == -1 ||
                              (disable && module_page == nullptr));
  // Every tab, whatever the current one is.
  close_all_tabs_act_->setDisabled(index == -1);
  show_open_tabs_act_->setDisabled(index == -1);
  select_all_act_->setDisabled(disable);
  find_act_->setDisabled(disable);
  verify_act_->setDisabled(disable);
  sign_act_->setDisabled(disable);
  encrypt_act_->setDisabled(disable);
  encrypt_sign_act_->setDisabled(disable);
  decrypt_act_->setDisabled(disable);
  decrypt_verify_act_->setDisabled(disable);
  sym_encrypt_act_->setDisabled(disable);

  // Text surgery on a structured document corrupts it: quoting a message
  // prefixes "> " to its headers as readily as to its body.
  const bool plain_text = edit_->CurPageIsPlainText();
  quote_act_->setDisabled(disable || !plain_text);
  clean_double_line_breaks_act_->setDisabled(disable || !plain_text);

  redo_act_->setDisabled(disable);
  undo_act_->setDisabled(disable);
  zoom_out_act_->setDisabled(disable);
  zoom_in_act_->setDisabled(disable);
  import_key_from_edit_act_->setDisabled(disable);

  sync_text_direction_action();

  sync_status_dock_context();

  if (edit_->CurFilePage() != nullptr) {
    // A file page describes its own capabilities completely, through the mask
    // it is about to emit. Leaving a document tab's restriction latched here
    // would subtract from that -- an encrypted message's "decrypt only" would
    // follow the user onto the file browser.
    tab_type_menu_mask_ = ~0;
    // Nor does a note's own meaning for Encrypt or Decrypt follow it there.
    set_action_context_tip(encrypt_act_, std::nullopt);
    set_action_context_tip(decrypt_act_, std::nullopt);

    auto* file_page = edit_->CurFilePage();
    emit file_page->SignalCurrentTabChanged();
  } else {
    // A file page sets this from its own selection, and clears it outright
    // when nothing is selected. Leaving that value latched would carry a file
    // tab's "nothing selected" over onto a document tab, where it means
    // nothing, and disable the whole crypto menu.
    operations_menu_mask_ = ~0;

    auto* page = edit_->CurPage();
    // A page's operations are those of the document type it borrows
    // (crypto_type); one that borrows none offers nothing.
    QString type = QStringLiteral("text");
    if (module_page != nullptr) {
      type = module_page->CryptoType();
    } else if (page != nullptr) {
      type = page->property("type").toString();
    }

    // Kept out of operations_menu_mask_ on purpose: that member is overwritten
    // wholesale every time the key list changes, which would silently lift the
    // restriction this tab's type imposes.
    // A document its module keeps is no event's to answer: its view says
    // what it does (Encrypt, at most), and that alone decides.
    const auto* text_page = edit_->CurPageTextEdit();
    if (module_page != nullptr && type.isEmpty()) {
      tab_type_menu_mask_ = 0;
    } else if (text_page != nullptr &&
               (text_page->IsModulePersisted() || text_page->AwaitsModule())) {
      tab_type_menu_mask_ = ~0U;
    } else {
      tab_type_menu_mask_ = OperationsMaskForTabType(
          type, [](const QString& id) { return Module::IsEventListening(id); });
    }

    // ...and narrowed again by what the open document actually admits of.
    // There is nothing to decrypt in a message that is not encrypted.
    tab_type_menu_mask_ &= current_page_state_mask();

    // With no tab at all, or a file not yet read in full, there is nothing to
    // operate on: checking a key must not bring back what was disabled above.
    if (page == nullptr || unread) tab_type_menu_mask_ = 0;

    slot_update_operations_menu_by_checked_keys(operations_menu_mask_);
  }
}

void MainWindow::sync_text_direction_action() {
  auto* page = edit_->CurTextPage();

  // clear() only deletes the actions the menu owns. These are owned by the
  // page, and are in its editor's context menu at the same time, so they
  // survive being taken out of here and put back.
  text_direction_menu_->clear();
  text_direction_menu_->menuAction()->setVisible(page != nullptr);
  if (page == nullptr) return;

  auto* source = page->TextDirectionMenuAction();
  text_direction_menu_->setTitle(source->text());
  text_direction_menu_->addActions(source->menu()->actions());
}

SettingsDialog* MainWindow::open_settings_dialog() {
  auto* dialog = new SettingsDialog(this);

  connect(dialog, &SettingsDialog::SignalAppearanceChanged, this,
          [this]() { ApplyAppearanceSettingsToOpenedWidgets(); });

  connect(dialog, &SettingsDialog::finished, this, [this]() {
    restore_settings();
    m_key_list_->ReloadSettings();

    if (restart_mode_ == kNonRestartCode) return;

    // Taken and disarmed here, as the wizard does: `finished` fires on Cancel
    // too, so a restart left armed after a declined save prompt went off the
    // next time Settings was closed, whatever the user did there.
    const auto mode = restart_mode_;
    restart_mode_ = kNonRestartCode;
    auto restart = [this, mode]() {
      if (edit_->MaybeSaveAnyTab()) emit SignalRestartApplication(mode);
    };

    // Not while key database changes are still being applied: the restart
    // would tear the core down under a folder being moved.
    if (!IsApplyingKeyDatabaseChanges()) {
      restart();
      return;
    }
    // One pending restart at most, however often Settings is closed meanwhile.
    static const auto kPendingName =
        QStringLiteral("gf-pending-settings-restart");
    delete findChild<QObject*>(kPendingName, Qt::FindDirectChildrenOnly);
    auto* once = new QObject(this);
    once->setObjectName(kPendingName);
    connect(UISignalStation::GetInstance(),
            &UISignalStation::SignalKeyDatabaseChangesApplied, once,
            [once, restart]() {
              once->deleteLater();
              restart();
            });
  });

  return dialog;
}

void MainWindow::slot_open_settings_dialog() { open_settings_dialog(); }

void MainWindow::slot_clean_double_line_breaks() {
  // Collapsing blank lines in a structured document destroys the empty line
  // that separates its headers from its body, and with it any signature.
  if (edit_->TabCount() == 0 || !edit_->CurPageIsPlainText()) {
    return;
  }

  auto content = edit_->CurPlainText();
  content.replace("\n\n", "\n");
  edit_->SlotFillTextEditWithText(content);
}

void MainWindow::SlotSetRestartNeeded(int mode) { this->restart_mode_ = mode; }

namespace {

struct CryptoOperation {
  const char* name;    ///< as a tab view names it
  const char* suffix;  ///< as the module event id spells it
  unsigned int bit;    ///< as the menu mask holds it
};

/// The six operations the host routes per tab type, in one place so a view's
/// name, a module's event id and a menu bit can never drift apart.
auto CryptoOperationTable() -> const std::array<CryptoOperation, 6>& {
  static const std::array<CryptoOperation, 6> kOperations{{
      {"encrypt", "ENCRYPT", MainWindow::OperationMenu::kEncrypt},
      {"decrypt", "DECRYPT", MainWindow::OperationMenu::kDecrypt},
      {"sign", "SIGN", MainWindow::OperationMenu::kSign},
      {"verify", "VERIFY", MainWindow::OperationMenu::kVerify},
      {"encrypt_sign", "ENCRYPT_SIGN",
       MainWindow::OperationMenu::kEncryptAndSign},
      {"decrypt_verify", "DECRYPT_VERIFY",
       MainWindow::OperationMenu::kDecryptAndVerify},
  }};
  return kOperations;
}

auto CustomOpEventIdFor(const QString& type, const CryptoOperation& operation)
    -> QString {
  return QString("EDIT_TAB_TYPE_%1_OP_%2")
      .arg(type.toUpper(), operation.suffix);
}

/// The mask for a set of operation names, ignoring any name we do not know.
auto MaskFromOperationNames(const QStringList& names) -> unsigned int {
  unsigned int mask = MainWindow::OperationMenu::kNone;
  for (const auto& operation : CryptoOperationTable()) {
    if (names.contains(QLatin1StringView(operation.name)))
      mask |= operation.bit;
  }
  return mask;
}

}  // namespace

auto MainWindow::OperationsMaskForTabType(
    const QString& type,
    const std::function<bool(const QString&)>& is_listening) -> unsigned int {
  // The ordinary editor has always been able to do everything; nothing about
  // a plain text document restricts it.
  if (type == "text") return ~0U;

  // A module tab can do exactly what its module registered a handler for.
  // Offering the rest and then apologising afterwards teaches the user to
  // ignore the menu; this makes the menu the truth.
  unsigned int mask = OperationMenu::kNone;
  for (const auto& operation : CryptoOperationTable()) {
    if (is_listening(CustomOpEventIdFor(type, operation))) {
      mask |= operation.bit;
    }
  }

  // Never symmetric encryption: there is no module event to route it to, so
  // it could only ever be performed against the raw document.
  return mask & ~static_cast<unsigned int>(OperationMenu::kSymmetricEncrypt);
}

auto MainWindow::custom_op_event_id(const QString& type,
                                    OperationMenu::OperationType operation)
    -> QString {
  for (const auto& entry : CryptoOperationTable()) {
    if (entry.bit == operation) return CustomOpEventIdFor(type, entry);
  }
  assert(false && "not a routed crypto operation");
  return {};
}

void MainWindow::slot_page_crypto_operations_changed() {
  // The open document became a different kind of thing -- decrypted, signed,
  // or had its signature taken off -- so the menu has to be worked out again
  // rather than describing the message as it was when the tab was opened.
  slot_switch_menu_control_mode(edit_->TabWidget()->currentIndex());
}

auto MainWindow::current_page_state_mask() const -> unsigned int {
  bool has_opinion = false;
  const auto operations = edit_->CurPageCryptoOperations(has_opinion);

  // A tab whose view does not answer -- an ordinary text tab, or a module
  // that does not implement this -- is not restricted by state at all. Only a
  // view that DID answer can narrow the menu, so silence never disables
  // anything.
  if (!has_opinion) return ~0U;

  return MaskFromOperationNames(operations);
}

void MainWindow::slot_page_requested_crypto_operation(
    const QString& operation) {
  // Through the Operations menu's own entry, and only while it is enabled: a
  // view asking for an operation gets exactly what the menu and the toolbar
  // would give it now, the checked keys included, and never a second way in.
  const std::array<std::pair<const char*, QAction*>, 6> actions = {{
      {"encrypt", encrypt_act_},
      {"decrypt", decrypt_act_},
      {"sign", sign_act_},
      {"verify", verify_act_},
      {"encrypt_sign", encrypt_sign_act_},
      {"decrypt_verify", decrypt_verify_act_},
  }};

  for (const auto& [name, action] : actions) {
    if (operation != QLatin1StringView(name)) continue;
    if (action == nullptr || !action->isEnabled()) {
      LOG_I() << "a tab view asked for" << operation
              << "while the Operations menu does not offer it";
      return;
    }
    action->trigger();
    return;
  }

  LOG_W() << "a tab view asked for an unknown operation:" << operation;
}

void MainWindow::slot_update_crypto_operations_menu(unsigned int mask) {
  OperationMenu::OperationType opera_type = mask;

  // refresh status to disable all
  verify_act_->setDisabled(true);
  sign_act_->setDisabled(true);
  encrypt_act_->setDisabled(true);
  encrypt_sign_act_->setDisabled(true);
  decrypt_act_->setDisabled(true);
  decrypt_verify_act_->setDisabled(true);
  sym_encrypt_act_->setDisabled(true);

  // gnupg operations
  if ((opera_type & OperationMenu::kVerify) != 0U) {
    verify_act_->setDisabled(false);
  }
  if ((opera_type & OperationMenu::kSign) != 0U) {
    sign_act_->setDisabled(false);
  }
  if ((opera_type & OperationMenu::kEncrypt) != 0U) {
    encrypt_act_->setDisabled(false);
  }
  if ((opera_type & OperationMenu::kEncryptAndSign) != 0U) {
    encrypt_sign_act_->setDisabled(false);
  }
  if ((opera_type & OperationMenu::kDecrypt) != 0U) {
    decrypt_act_->setDisabled(false);
  }
  if ((opera_type & OperationMenu::kDecryptAndVerify) != 0U) {
    decrypt_verify_act_->setDisabled(false);
  }
  if (SymmetricEncryptApplies(opera_type, edit_->CurPageIsPlainText(),
                              edit_->CurFilePage() != nullptr)) {
    sym_encrypt_act_->setDisabled(false);
  }
}

auto MainWindow::SymmetricEncryptApplies(unsigned int mask,
                                         bool plain_text_page, bool file_page)
    -> bool {
  // Symmetric encryption replaces the editor's text with an armored blob, so
  // on a document tab it only means anything when the document IS that text.
  // A file tab encrypts the selected files instead, and qualifies as well.
  return (plain_text_page || file_page) &&
         (mask & OperationMenu::kSymmetricEncrypt) != 0U;
}

void MainWindow::dispatch_general_op(
    const char* operation, const std::function<void(FilePage*)>& on_file,
    const std::function<void()>& on_text,
    const std::function<void(const QString&)>& on_custom) {
  // No tab at all is a state the window can be in; host commands are refused
  // before they get here, but a menu action must not assume it.
  auto* page = edit_->CurPage();
  if (page == nullptr) return;

  // A module's page: its subject, through the handlers of the document type
  // it borrows, and only for what the page says applies to it now. Its
  // subject is read, never replaced, so encrypting or signing it is refused
  // here even when a host command asks.
  if (const auto* module_page = edit_->TabWidget()->CurModulePage()) {
    bool has_opinion = false;
    const auto allowed = edit_->CurPageCryptoOperations(has_opinion);
    if (module_page->CryptoType().isEmpty() ||
        !allowed.contains(QLatin1StringView(operation))) {
      return;
    }
    // Several messages selected, say: the page runs it on each itself.
    if (edit_->TabWidget()->CurPageCryptoRequested(
            QString::fromLatin1(operation))) {
      return;
    }
    on_custom(module_page->CryptoType());
    return;
  }

  // By what the page is, not by what its "type" says: a restored tab carries
  // whatever type it was saved with.
  if (auto* file_page = qobject_cast<FilePage*>(page)) {
    on_file(file_page);
    return;
  }

  // Held for a module that is not running: the page holds the module's own
  // record, and no Host operation runs on it.
  if (const auto* text_page = edit_->CurPageTextEdit();
      text_page != nullptr && text_page->AwaitsModule()) {
    return;
  }

  const auto type = page->property("type").toString();
  if (type == "text") {
    on_text();
    return;
  }
  on_custom(type);
}

void MainWindow::SlotGeneralEncrypt(bool) {
  // A document its module keeps: the view encrypts it, by the same rule
  // (the checked keys, or a passphrase when none are).
  if (auto* page = edit_->CurPageTextEdit();
      page != nullptr && page->IsModulePersisted()) {
    page->ModuleEncryptRequested();
    return;
  }
  dispatch_general_op(
      "encrypt", [this](FilePage* p) { run_file_selection(p, kENCRYPT); },
      [this]() { SlotEncrypt(); },
      [this](const QString& type) { SlotCustomEncrypt(type); });
}

void MainWindow::SlotGeneralDecrypt(bool) {
  // A document its module keeps: what Decrypt means there is the view's.
  if (auto* page = edit_->CurPageTextEdit();
      page != nullptr && page->IsModulePersisted()) {
    page->ModuleDecryptRequested();
    return;
  }
  dispatch_general_op(
      "decrypt", [this](FilePage* p) { run_file_selection(p, kDECRYPT); },
      [this]() { SlotDecrypt(); },
      [this](const QString& type) { SlotCustomDecrypt(type); });
}

void MainWindow::SlotGeneralSign(bool) {
  dispatch_general_op(
      "sign", [this](FilePage* p) { run_file_selection(p, kSIGN); },
      [this]() { SlotSign(); },
      [this](const QString& type) { SlotCustomSign(type); });
}

void MainWindow::SlotGeneralVerify(bool) {
  dispatch_general_op(
      "verify", [this](FilePage* p) { run_file_selection(p, kVERIFY); },
      [this]() { SlotVerify(); },
      [this](const QString& type) { SlotCustomVerify(type); });
}

void MainWindow::SlotGeneralEncryptSign(bool) {
  dispatch_general_op(
      "encrypt_sign",
      [this](FilePage* p) { run_file_selection(p, kENCRYPT_SIGN); },
      [this]() { SlotEncryptSign(); },
      [this](const QString& type) { SlotCustomEncryptSign(type); });
}

void MainWindow::SlotGeneralDecryptVerify(bool) {
  dispatch_general_op(
      "decrypt_verify",
      [this](FilePage* p) { run_file_selection(p, kDECRYPT_VERIFY); },
      [this]() { SlotDecryptVerify(); },
      [this](const QString& type) { SlotCustomDecryptVerify(type); });
}

auto MainWindow::OperationsMaskForCheckedKeys(const GpgAbstractKeyPtrList& keys,
                                              bool view_encrypts,
                                              QString* block_reason)
    -> unsigned int {
  unsigned int temp = ~0;
  if (keys.isEmpty()) {
    // Nothing checked means a passphrase to a view that encrypts itself.
    if (view_encrypts) return temp;
    temp &= ~(OperationMenu::kEncrypt | OperationMenu::kEncryptAndSign |
              OperationMenu::kSign);

  } else {
    temp &= ~OperationMenu::kSymmetricEncrypt;

    for (const auto& key : keys) {
      if (key == nullptr) continue;

      // The same rule the encryption itself and the phone apply: a disabled
      // key or key group cannot be encrypted to either.
      if (!Shell::CollectEncryptKeyFacts(key).usable) {
        temp &= ~(OperationMenu::kEncrypt | OperationMenu::kEncryptAndSign);
        if (block_reason != nullptr && block_reason->isEmpty()) {
          *block_reason = Shell::DescribeEncryptBlock(key);
        }
      }
      if (!key->IsHasSignCap()) {
        temp &= ~(OperationMenu::kSign);
      }
    }
  }
  return temp;
}

void MainWindow::slot_update_operations_menu_by_checked_keys(
    unsigned int mask) {
  const auto* page = edit_->CurPageTextEdit();
  QString encrypt_block_reason;
  const auto temp = OperationsMaskForCheckedKeys(
      m_key_list_->GetCheckedKeys(),
      page != nullptr && (page->IsModulePersisted() || page->AwaitsModule()),
      &encrypt_block_reason);

  slot_update_crypto_operations_menu(operations_menu_mask_ &
                                     tab_type_menu_mask_ & mask & temp);

  // A greyed-out Encrypt says nothing on its own; name the recipient that
  // blocks it (typically an expired key) where the user is already looking.
  for (auto* act : {encrypt_act_, encrypt_sign_act_}) {
    set_action_block_reason(act, encrypt_block_reason);
  }

  // A document its module keeps may give Encrypt or Decrypt its own meaning
  // (Decrypt takes the encryption off a note, say); the tooltip says which.
  const bool module_page = page != nullptr && page->IsModulePersisted();
  set_action_context_tip(
      encrypt_act_,
      module_page ? page->ModuleCryptoTip(GF_CRYPTO_OP_ENCRYPT) : std::nullopt);
  std::optional<QString> decrypt_tip;
  if (module_page) {
    decrypt_tip = page->ModuleCryptoTip(GF_CRYPTO_OP_DECRYPT);
  } else if (const auto* tab = edit_->TabWidget()->CurModulePage()) {
    decrypt_tip = tab->CryptoOperationTip(GF_CRYPTO_OP_DECRYPT);
  }
  set_action_context_tip(decrypt_act_, decrypt_tip);
}

namespace {

constexpr const char* kBaseToolTip = "gf_base_tool_tip";
constexpr const char* kContextToolTip = "gf_context_tool_tip";
constexpr const char* kBlockReason = "gf_block_reason";

/// The action's tooltip from its parts: what it does here (the context tip,
/// else its usual tooltip) and why it is unavailable, if it is.
void RefreshActionToolTip(QAction* act) {
  if (!act->property(kBaseToolTip).isValid()) {
    act->setProperty(kBaseToolTip, act->toolTip());
  }
  const auto context = act->property(kContextToolTip).toString();
  const auto base =
      context.isEmpty() ? act->property(kBaseToolTip).toString() : context;
  const auto reason = act->property(kBlockReason).toString();
  act->setToolTip(reason.isEmpty() ? base
                                   : QString("%1\n\n%2").arg(base, reason));
}

}  // namespace

void MainWindow::set_action_block_reason(QAction* act, const QString& reason) {
  if (act == nullptr) return;
  act->setProperty(kBlockReason, reason);
  RefreshActionToolTip(act);
}

void MainWindow::set_action_context_tip(QAction* act,
                                        const std::optional<QString>& tip) {
  if (act == nullptr) return;
  act->setProperty(kContextToolTip, tip.value_or(QString()));
  RefreshActionToolTip(act);
}

void MainWindow::slot_update_engine_status() {
  const auto channel = m_key_list_->GetCurrentGpgContextChannel();

  // Whether keys can be generated is the database's engine's to say, and it
  // was only read once at startup: switching to a database whose engine
  // cannot left New Keypair enabled, or the other way round.
  if (generate_key_pair_act_ != nullptr) {
    generate_key_pair_act_->setDisabled(
        !IsOpSupported<GenerateKeyTag>(channel));
  }
  if (quick_generate_key_act_ != nullptr && generate_key_pair_act_ != nullptr) {
    quick_generate_key_act_->setDisabled(!generate_key_pair_act_->isEnabled());
  }

  if (status_indicator_bar_ == nullptr) return;
  auto& ctx = OpenPGPContext::GetInstance(channel);

  const auto engine = ctx.Engine();
  const auto db_name = KeyDatabaseDisplayName(ctx.KeyDBId(), ctx.KeyDBName());
  const auto db_path = ctx.KeyDBPath();

  // What is known without asking anyone goes up now. The version is a round
  // trip to gpg-agent with no timeout, and an agent that accepts the
  // connection but never answers would otherwise freeze this whole window.
  status_indicator_bar_->SetEngine(DescribeEngineIndicator(
      engine, engine_versions_.value(channel), db_name, db_path));

  if (engine_versions_.contains(channel)) return;

  // Held by the probe, so a reload of the key databases cannot reclaim the
  // context while it asks; a database that is already gone is not asked. A
  // handle nothing ever registered is asked as before, as RunGpgOperaAsync()
  // does.
  EngineAccessError why{};
  const auto lease = TryAcquireEngineLease(channel, &why);
  if (!lease.has_value() && why != EngineAccessError::kUNKNOWN) return;

  const auto generation = ++engine_status_generation_;
  auto version = QSharedPointer<QString>::create();

  // Not through RunGpgOperaAsync(): its engine check asks for this very
  // version, on this thread, which is the wait this probe keeps off it.
  auto* task = new Thread::Task(
      [channel, version, lease](const DataObjectPtr&) -> int {
        (void)lease;
        *version = OpenPGPContext::GetInstance(channel).EngineVersion();
        return 0;
      },
      "fetch_engine_version", TransferParams(),
      [self = QPointer<MainWindow>(this), channel, generation, engine, db_name,
       db_path, version](int, const DataObjectPtr&) {
        if (self == nullptr) return;

        // An empty answer is not cached: a failed probe is retried at the next
        // refresh rather than leaving the version off for the whole session.
        if (!version->isEmpty()) {
          self->engine_versions_.insert(channel, *version);
        }

        // A later refresh or a channel switch: what this answer was for is no
        // longer on screen.
        if (self->status_indicator_bar_ == nullptr ||
            generation != self->engine_status_generation_) {
          return;
        }

        self->status_indicator_bar_->SetEngine(
            DescribeEngineIndicator(engine, *version, db_name, db_path));
      });

  Thread::TaskRunnerGetter::GetInstance()
      .GetTaskRunner(Thread::TaskRunnerGetter::kTaskRunnerType_GPG)
      ->PostTask(task);
}

}  // namespace GpgFrontend::UI
