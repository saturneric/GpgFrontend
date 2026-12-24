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
#include "core/function/GlobalSettingStation.h"
#include "core/function/SettingCatalog.h"
#include "core/function/openpgp/KeyCategoryRepository.h"
#include "core/function/openpgp/PassphraseService.h"
#include "core/function/openpgp/support/KeyGenerationOpSupport.h"
#include "core/module/ModuleManager.h"
#include "core/profile/Profile.h"
#include "core/profile/ProfileSession.h"
#include "core/utils/CommonUtils.h"
#include "core/utils/GpgUtils.h"
#include "sdk/GFSDKHostCommands.hpp"
#include "ui/UIModuleManager.h"
#include "ui/dialog/controller/ModuleControllerDialog.h"
#if GF_ENGINE_GNUPG
#include "ui/dialog/controller/SmartCardControllerDialog.h"
#endif
#include "shell/models/GpgKeyTableModel.h"
#include "shell/present/KeyStatus.h"
#include "ui/dialog/help/AboutDialog.h"
#include "ui/dialog/key_generate/KeyGenerateWizard.h"
#include "ui/dialog/profile/ProfileManagerDialog.h"
#include "ui/function/ImportKey.h"
#include "ui/function/KeyGenerateHelper.h"
#include "ui/function/ProfileController.h"
#include "ui/function/WindowGeometry.h"
#include "ui/lua/LuaPlacements.h"
#include "ui/main_window/ToolBarHelper.h"
#include "ui/widgets/KeyList.h"
#include "ui/widgets/StatusDockPresenter.h"
#include "ui/widgets/StatusIndicatorBar.h"
#include "ui/widgets/TextEdit.h"

namespace GpgFrontend::UI {

void MainWindow::create_actions() {
  new_tab_act_ = create_action(
      "new_tab", tr("New Text Editor"), ":/icons/misc_doc.png",
      tr("Open a new text editor"),
      {QKeySequence(Qt::CTRL | Qt::Key_N), QKeySequence(Qt::CTRL | Qt::Key_T)});
  connect(new_tab_act_, &QAction::triggered, this, [this]() {
    // A new plain-text document; the Host picks its title. Not the
    // current-document target the other menu commands take, which
    // document.new refuses.
    gf::cmd::EncodeState st;
    invoke_host_command(
        "org.gpgfrontend.document.new",
        gf::cmd::EncodeMap(
            gf::cmd::host::DocumentNew::Args{u"text"_s, QString()}, st));
  });

  browser_act_ = create_action(
      "file_browser_dir", tr("New File Panel"), ":/icons/file-operator.png",
      tr("Open a new file panel"), {QKeySequence(Qt::CTRL | Qt::Key_B)});
  connect(browser_act_, &QAction::triggered, this,
          &MainWindow::slot_default_file_tab);

  browser_file_act_ =
      create_action("file_browser", tr("File..."), ":/icons/file-operator.png",
                    tr("Open a file in the file panel"));
  connect(browser_file_act_, &QAction::triggered, this,
          &MainWindow::slot_open_file_tab);

  browser_dir_act_ = create_action(
      "open_directory_in_file_panel", tr("Directory..."),
      ":/icons/file-operator.png", tr("Open a directory in the file panel"));
  connect(browser_dir_act_, &QAction::triggered, this,
          &MainWindow::slot_open_file_tab_with_directory);

  save_act_ = create_action("save", tr("Save File"), ":/icons/filesave.png",
                            tr("Save the current File"), {QKeySequence::Save});
  connect(save_act_, &QAction::triggered, this,
          [this]() { invoke_host_command("org.gpgfrontend.document.save"); });

  save_as_act_ =
      create_action("save_as", tr("Save As") + "...", ":/icons/filesaveas.png",
                    tr("Save the current File as..."), {QKeySequence::SaveAs});
  connect(save_as_act_, &QAction::triggered, this, [this]() {
    invoke_host_command("org.gpgfrontend.document.save_as");
  });

  print_act_ = create_action("print", tr("Print"), ":/icons/fileprint.png",
                             tr("Print Document"), {QKeySequence::Print});
  connect(print_act_, &QAction::triggered, edit_, &TextEdit::SlotPrint);

  close_tab_act_ =
      create_action("close_tab", tr("Close Tab"), ":/icons/close.png",
                    tr("Close the current tab"), {QKeySequence::Close});
  connect(close_tab_act_, &QAction::triggered, this,
          [this]() { invoke_host_command("org.gpgfrontend.document.close"); });

  close_all_tabs_act_ = create_action("close_all_tabs", tr("Close All Tabs"),
                                      "", tr("Close every tab"));
  connect(close_all_tabs_act_, &QAction::triggered, edit_,
          &TextEdit::SlotCloseAllTabs);

  /* Profile Menu — profiles this computer keeps */
  //
  // Not built at all where profiles are not offered: opening one means a second
  // instance told which profile it is for, and LaunchServices will not pass
  // arguments on behalf of a sandboxed process, so every one of these actions
  // could only ever end in the successor colliding with this window's lock.
  if (!IsRunningInAppSandbox()) {
    open_profile_act_ = create_action(
        "profile_manager", tr("Manage Profiles..."), {},
        tr("See every profile on this computer, and open, rename or remove "
           "one"));
    connect(open_profile_act_, &QAction::triggered, this,
            [this]() { (new ProfileManagerDialog(this))->open(); });

    new_profile_act_ = create_action(
        "new_profile", tr("New Profile..."), {},
        tr("Start an empty profile on this computer, with its own settings and "
           "keys"));
    connect(new_profile_act_, &QAction::triggered, this,
            [this]() { CreateProfileInteractive(this); });

    new_temp_profile_act_ = create_action(
        "new_temp_profile", tr("New Temporary Profile"), {},
        tr("Start an empty, throwaway profile in a new window. Everything in "
           "it is destroyed when that window closes."));
    connect(new_temp_profile_act_, &QAction::triggered, this,
            [this]() { OpenTemporaryProfileInteractive(this); });

    /* Profile Menu — a profile file, worked in directly */
    //
    // The counterpart of opening a document: the file *is* the profile for as
    // long as the window is up, nothing is added to this computer, and closing
    // offers to write the changes back into the same file.
    open_package_act_ = create_action(
        "open_profile_package", tr("Open Profile File..."), {},
        tr("Work inside a profile file, leaving it a file. Nothing is added to "
           "this computer, and your changes go back into the same file."));
    connect(open_package_act_, &QAction::triggered, this,
            &MainWindow::slot_open_profile_package);

    /* Profile Menu — moving between a file and this computer */
    //
    // Import and export are conversions, and each other's inverse. Import ends
    // with a profile this computer keeps and the file no longer involved;
    // export ends with a file the computer does not track at all.
    import_profile_act_ = create_action(
        "import_profile", tr("Import Profile File..."), {},
        tr("Copy a profile file into a new profile kept on this computer. The "
           "file is not used again afterwards."));
    connect(import_profile_act_, &QAction::triggered, this,
            [this]() { ImportProfileInteractive(this); });

    export_profile_act_ = create_action(
        "export_profile", tr("Export This Profile..."), {},
        tr("Write the profile this window is using out to a new profile file, "
           "to carry elsewhere or keep as a backup"));
    connect(export_profile_act_, &QAction::triggered, this,
            &MainWindow::slot_export_profile);
  }

  quit_act_ = create_action("quit", tr("Quit"), ":/icons/exit.png",
                            tr("Quit Program"), {QKeySequence::Quit});
  connect(quit_act_, &QAction::triggered, this, &MainWindow::close);

  /* Edit Menu */
  undo_act_ = create_action("undo", tr("Undo"), ":/icons/undo.png",
                            tr("Undo Last Edit Action"), {QKeySequence::Undo});
  connect(undo_act_, &QAction::triggered, edit_, &TextEdit::SlotUndo);

  redo_act_ = create_action("redo", tr("Redo"), ":/icons/redo.png",
                            tr("Redo Last Edit Action"), {QKeySequence::Redo});
  connect(redo_act_, &QAction::triggered, edit_, &TextEdit::SlotRedo);

  zoom_in_act_ = create_action("zoom_in", tr("Zoom In"), ":/icons/zoomin.png",
                               tr("Zoom in"), {QKeySequence::ZoomIn});
  connect(zoom_in_act_, &QAction::triggered, edit_, &TextEdit::SlotZoomIn);

  zoom_out_act_ =
      create_action("zoom_out", tr("Zoom Out"), ":/icons/zoomout.png",
                    tr("Zoom out"), {QKeySequence::ZoomOut});
  connect(zoom_out_act_, &QAction::triggered, edit_, &TextEdit::SlotZoomOut);

  paste_act_ =
      create_action("paste", tr("Paste"), ":/icons/button_paste.png",
                    tr("Paste Text From Clipboard"), {QKeySequence::Paste});
  connect(paste_act_, &QAction::triggered, edit_, &TextEdit::SlotPaste);

  cut_act_ =
      create_action("cut", tr("Cut"), ":/icons/button_cut.png",
                    tr("Cut the current selection's contents to the clipboard"),
                    {QKeySequence::Cut});
  connect(cut_act_, &QAction::triggered, edit_, &TextEdit::SlotCut);

  copy_act_ = create_action(
      "copy", tr("Copy"), ":/icons/button_copy.png",
      tr("Copy the current selection's contents to the clipboard"),
      {QKeySequence::Copy});
  connect(copy_act_, &QAction::triggered, edit_, &TextEdit::SlotCopy);

  quote_act_ = create_action("quote", tr("Quote"), ":/icons/quote.png",
                             tr("Quote whole text"));
  connect(quote_act_, &QAction::triggered, edit_, &TextEdit::SlotQuote);

  select_all_act_ =
      create_action("select_all", tr("Select All"), ":/icons/edit.png",
                    tr("Select the whole text"), {QKeySequence::SelectAll});
  connect(select_all_act_, &QAction::triggered, edit_,
          &TextEdit::SlotSelectAll);

  find_act_ = create_action("find", tr("Find"), ":/icons/search.png",
                            tr("Find a word"), {QKeySequence::Find});
  connect(find_act_, &QAction::triggered, this, &MainWindow::slot_find);

  clean_double_line_breaks_act_ = create_action(
      "remove_spacing", tr("Remove spacing"),
      ":/icons/format-line-spacing-triple.png",
      tr("Remove double linebreaks, e.g. in pasted text from Web Mailer"));
  connect(clean_double_line_breaks_act_, &QAction::triggered, this,
          &MainWindow::slot_clean_double_line_breaks);

  open_settings_act_ =
      create_action("settings", tr("Settings"), ":/icons/setting.png",
                    tr("Open settings dialog"), {QKeySequence::Preferences});
  open_settings_act_->setMenuRole(QAction::PreferencesRole);
  connect(open_settings_act_, &QAction::triggered, this, [this]() {
    invoke_host_command("org.gpgfrontend.app.open_settings");
  });

  /*
   * Crypt Menu
   */
  encrypt_act_ = create_action("encrypt", tr("Encrypt"), ":/icons/lock.png",
                               tr("Encrypt Message"),
                               {QKeySequence(Qt::CTRL | Qt::Key_E)});
  connect(encrypt_act_, &QAction::triggered, this,
          [this]() { invoke_host_command("org.gpgfrontend.crypto.encrypt"); });

  encrypt_sign_act_ =
      create_action("encrypt_sign", tr("Encrypt && Sign"),
                    ":/icons/encr-sign.png", tr("Encrypt and Sign Message"),
                    {QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_E)});
  connect(encrypt_sign_act_, &QAction::triggered, this, [this]() {
    invoke_host_command("org.gpgfrontend.crypto.encrypt_sign");
  });

  decrypt_act_ = create_action("decrypt", tr("Decrypt"), ":/icons/unlock.png",
                               tr("Decrypt Message"),
                               {QKeySequence(Qt::CTRL | Qt::Key_D)});
  connect(decrypt_act_, &QAction::triggered, this,
          [this]() { invoke_host_command("org.gpgfrontend.crypto.decrypt"); });

  decrypt_verify_act_ =
      create_action("decrypt_verify", tr("Decrypt && Verify"),
                    ":/icons/decr-verify.png", tr("Decrypt and Verify Message"),
                    {QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_D)});
  connect(decrypt_verify_act_, &QAction::triggered, this, [this]() {
    invoke_host_command("org.gpgfrontend.crypto.decrypt_verify");
  });

  sign_act_ = create_action("sign", tr("Sign"), ":/icons/signature.png",
                            tr("Sign Message"),
                            {QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_I)});
  connect(sign_act_, &QAction::triggered, this,
          [this]() { invoke_host_command("org.gpgfrontend.crypto.sign"); });

  verify_act_ = create_action("verify", tr("Verify"), ":/icons/verify.png",
                              tr("Verify Message"),
                              {QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_V)});
  connect(verify_act_, &QAction::triggered, this,
          [this]() { invoke_host_command("org.gpgfrontend.crypto.verify"); });

  sym_encrypt_act_ = create_action(
      "symmetric_encryption", tr("Sym. Encrypt"),
      ":/icons/symmetric_encryption.png", tr("Encrypt Message (Symmetric)"),
      {QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_E)});
  connect(sym_encrypt_act_, &QAction::triggered, this,
          &MainWindow::SlotGeneralEncrypt);

  /*
   * Key Menu
   */

  generate_key_pair_act_ =
      create_action("generate_key_pair", tr("New Keypair"),
                    ":/icons/keypair-new.png", tr("Generate KeyPair"));
  connect(generate_key_pair_act_, &QAction::triggered, this, [=]() -> void {
    new KeyGenerateWizard(m_key_list_->GetCurrentGpgContextChannel(), this);
  });
  generate_key_pair_act_->setDisabled(!IsOpSupported<GenerateKeyTag>(
      m_key_list_->GetCurrentGpgContextChannel()));

  quick_generate_key_act_ = create_action(
      "quick_generate_key", tr("Quick Generate"), ":/icons/keypair-new.png",
      tr("Generate a key pair in one click, with the default profile and user "
         "ID pattern from Settings"));
  connect(quick_generate_key_act_, &QAction::triggered, this, [=]() -> void {
    QuickGenerateKey(m_key_list_->GetCurrentGpgContextChannel(), this);
  });
  quick_generate_key_act_->setDisabled(!generate_key_pair_act_->isEnabled());

  import_key_from_file_act_ = create_action("import_key_from_file", tr("File"),
                                            ":/icons/import_key_from_file.png",
                                            tr("Import New Key From File"));
  connect(import_key_from_file_act_, &QAction::triggered, this, [=]() {
    ImportKeyFromFile(this, m_key_list_->GetCurrentGpgContextChannel());
  });

  import_key_from_clipboard_act_ =
      create_action("import_key_from_clipboard", tr("Clipboard"),
                    ":/icons/import_key_from_clipboard.png",
                    tr("Import New Key From Clipboard"));
  connect(import_key_from_clipboard_act_, &QAction::triggered, this, [this]() {
    ImportKeyFromClipboard(this, m_key_list_->GetCurrentGpgContextChannel());
  });

  import_key_from_edit_act_ =
      create_action("import_key_from_edit", tr("Editor"), ":/icons/editor.png",
                    tr("Import New Key From Editor"));
  connect(import_key_from_edit_act_, &QAction::triggered, this,
          &MainWindow::slot_import_key_from_edit);

  open_key_management_act_ =
      create_action("open_key_management", tr("Manage Keys"),
                    ":/icons/keymgmt.png", tr("Open Key Management"));
  connect(open_key_management_act_, &QAction::triggered, this, [this]() {
    invoke_host_command("org.gpgfrontend.keys.open_manager");
  });

  // Whichever engine keeps them: the rPGP engine's cache and gpg-agent's.
  forget_passphrases_act_ = create_action(
      "forget_cached_passphrases", tr("Forget Cached Passphrases"), "",
      tr("Forget every passphrase kept in memory; the next operation asks "
         "for it again"));
  connect(forget_passphrases_act_, &QAction::triggered, this, [this]() {
    const bool told = ForgetCachedPassphrases();
    statusBar()->showMessage(
        told ? tr("Cached passphrases forgotten.")
             : tr("Cached passphrases forgotten, but GnuPG's agent could "
                  "not be told to forget its own."),
        5000);
  });

  module_controller_open_act_ =
      create_action("module_controller_open", tr("Open Module Controller"),
                    ":/icons/module.png", tr("Open Module Controller Dialog"));
  connect(module_controller_open_act_, &QAction::triggered, this,
          [this]() { (new ModuleControllerDialog(this))->exec(); });

#if GF_ENGINE_GNUPG
  smart_card_controller_open_act_ = create_action(
      "smart_card_controller_open", tr("Open Smart Card Controller"),
      ":/icons/smart-card.png", tr("Open Smart Card Controller Dialog"));
  connect(smart_card_controller_open_act_, &QAction::triggered, this,
          [this]() { (new SmartCardControllerDialog(this))->exec(); });
#endif

  /*
   * About Menu
   */
  about_act_ = create_action("about", tr("About"), ":/icons/help.png",
                             tr("Show the application's About box"));
  about_act_->setMenuRole(QAction::AboutRole);
  connect(about_act_, &QAction::triggered, this, [=]() {
    auto* dialog = new AboutDialog(0, this);
    dialog->show();
    dialog->raise();
    dialog->activateWindow();
  });

  start_wizard_act_ =
      create_action("start_wizard", tr("Open Wizard"), ":/icons/wizard.png",
                    tr("Open the wizard"));
  connect(start_wizard_act_, &QAction::triggered, this,
          &MainWindow::slot_start_wizard);

  show_log_view_act_ =
      create_action("show_log_view", tr("Show Application Log"),
                    ":/icons/log.png", tr("Show the application log view"));
  connect(show_log_view_act_, &QAction::triggered, this,
          &MainWindow::slot_show_log_view);

  append_selected_keys_act_ =
      create_action("append_selected_keys", tr("Append Public Key to Editor"),
                    "", tr("Append selected Keypair's Public Key to Editor"));
  connect(append_selected_keys_act_, &QAction::triggered, this,
          &MainWindow::slot_append_selected_keys);

  append_key_create_date_to_editor_act_ = create_action(
      "append_key_create_date", tr("Append Create DateTime to Editor"), "",
      tr("Append selected Key's creation date and time to Editor"));
  connect(append_key_create_date_to_editor_act_, &QAction::triggered, this,
          &MainWindow::slot_append_keys_create_datetime);

  append_key_expire_date_to_editor_act_ = create_action(
      "append_key_expire_date", tr("Append Expire DateTime to Editor"), "",
      tr("Append selected Key's expiration date and time to Editor"));
  connect(append_key_expire_date_to_editor_act_, &QAction::triggered, this,
          &MainWindow::slot_append_keys_expire_datetime);

  append_key_fingerprint_to_editor_act_ = create_action(
      "append_key_fingerprint", tr("Append Fingerprint to Editor"), "",
      tr("Append selected Key's Fingerprint to Editor"));
  connect(append_key_fingerprint_to_editor_act_, &QAction::triggered, this,
          &MainWindow::slot_append_keys_fingerprint);

  copy_mail_address_to_clipboard_act_ =
      create_action("copy_email", tr("Copy Email"), "",
                    tr("Copy selected Keypair's to clipboard"));
  connect(copy_mail_address_to_clipboard_act_, &QAction::triggered, this,
          &MainWindow::slot_copy_mail_address_to_clipboard);

  copy_key_default_uid_to_clipboard_act_ =
      create_action("copy_default_uid", tr("Copy Default UID"), "",
                    tr("Copy selected Keypair's default UID to clipboard"));
  connect(copy_key_default_uid_to_clipboard_act_, &QAction::triggered, this,
          &MainWindow::slot_copy_default_uid_to_clipboard);

  copy_key_id_to_clipboard_act_ =
      create_action("copy_key_id", tr("Copy Key ID"), "",
                    tr("Copy selected Keypair's ID to clipboard"));
  connect(copy_key_id_to_clipboard_act_, &QAction::triggered, this,
          &MainWindow::slot_copy_key_id_to_clipboard);

  show_key_details_act_ =
      create_action("show_key_details", tr("Show Key Details"), "",
                    tr("Show Details for this Key"));
  connect(show_key_details_act_, &QAction::triggered, this,
          &MainWindow::slot_show_key_details);

  key_notes_act_ = create_action("key_notes", tr("Notes"), "",
                                 tr("Read or write your notes on this key"));
  connect(key_notes_act_, &QAction::triggered, this,
          &MainWindow::slot_show_key_notes);

  set_owner_trust_of_key_act_ =
      create_action("set_owner_trust_level", tr("Set Owner Trust Level"), "",
                    tr("Set Owner Trust Level"));
  set_owner_trust_of_key_act_->setData(QVariant("set_owner_trust_level"));
  connect(set_owner_trust_of_key_act_, &QAction::triggered, this,
          &MainWindow::slot_set_owner_trust_level_of_key);

  /* Key-Shortcuts for Tab-Switching-Action */
  // Ctrl+Tab walks the tabs most recently used first, as long as Ctrl is
  // held; a quick tap goes back to the previous document.
  switch_tab_up_act_ =
      create_action("switch_tab_up", "", "", "", {QKeySequence::NextChild});
  connect(switch_tab_up_act_, &QAction::triggered, edit_,
          &TextEdit::SlotSwitchTabRecent);
  this->addAction(switch_tab_up_act_);

  switch_tab_down_act_ = create_action("switch_tab_down", "", "", "",
                                       {QKeySequence::PreviousChild});
  connect(switch_tab_down_act_, &QAction::triggered, edit_,
          &TextEdit::SlotSwitchTabRecentBack);
  this->addAction(switch_tab_down_act_);

  // By position, left to right, as the strip shows them.
  next_tab_act_ = create_action("next_tab", "", "", "",
                                {QKeySequence(Qt::CTRL | Qt::Key_PageDown)});
  connect(next_tab_act_, &QAction::triggered, edit_,
          &TextEdit::SlotSwitchTabUp);
  this->addAction(next_tab_act_);

  previous_tab_act_ = create_action("previous_tab", "", "", "",
                                    {QKeySequence(Qt::CTRL | Qt::Key_PageUp)});
  connect(previous_tab_act_, &QAction::triggered, edit_,
          &TextEdit::SlotSwitchTabDown);
  this->addAction(previous_tab_act_);

  show_open_tabs_act_ =
      create_action("show_open_tabs", tr("Show Open Tabs..."), "",
                    tr("Search the open tabs and switch to one"),
                    {QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_A)});
  connect(show_open_tabs_act_, &QAction::triggered, edit_,
          &TextEdit::SlotShowOpenTabs);

  // F11 everywhere but macOS, whose window already offers full screen. The
  // flag is flipped on the state the window has now, so leaving restores a
  // maximized window and the window manager's own toggle never desyncs it.
  full_screen_act_ = create_action("full_screen", tr("Full Screen"), "", "",
                                   {QKeySequence(Qt::Key_F11)});
  connect(full_screen_act_, &QAction::triggered, this,
          [this]() { setWindowState(windowState() ^ Qt::WindowFullScreen); });
}

void MainWindow::create_menus() {
  file_menu_ = menuBar()->addMenu(tr("File"));

  open_menu_ = file_menu_->addMenu(tr("Open"));
  open_menu_->setToolTipsVisible(true);
  open_menu_->addAction(browser_file_act_);
  open_menu_->addAction(browser_dir_act_);

  workspace_menu_ = file_menu_->addMenu(tr("Workspace"));
  workspace_menu_->setToolTipsVisible(true);
  workspace_menu_->addAction(browser_act_);
  workspace_menu_->addAction(new_tab_act_);

  file_menu_->addSeparator();

  file_menu_->addAction(save_act_);
  file_menu_->addAction(save_as_act_);
  file_menu_->addSeparator();
  file_menu_->addAction(print_act_);
  file_menu_->addSeparator();
  file_menu_->addAction(close_tab_act_);
  file_menu_->addAction(close_all_tabs_act_);
  file_menu_->addAction(quit_act_);

  // The empty editor offers New Text and the Workspace menu's ways to start a
  // document a module added (Note Editor, say), with their shortcuts.
  edit_->SetEmptyViewActions([this]() {
    QList<QAction*> actions{new_tab_act_};
    for (auto* act : workspace_menu_->actions()) {
      if (act == browser_act_ || act == new_tab_act_ || act->isSeparator() ||
          act->menu() != nullptr) {
        continue;
      }
      actions.append(act);
    }
    return actions;
  });

  edit_menu_ = menuBar()->addMenu(tr("Edit"));
  edit_menu_->addAction(undo_act_);
  edit_menu_->addAction(redo_act_);
  edit_menu_->addSeparator();
  edit_menu_->addAction(zoom_in_act_);
  edit_menu_->addAction(zoom_out_act_);
  edit_menu_->addSeparator();
  edit_menu_->addAction(copy_act_);
  edit_menu_->addAction(cut_act_);
  edit_menu_->addAction(paste_act_);
  edit_menu_->addAction(select_all_act_);
  edit_menu_->addAction(find_act_);
  edit_menu_->addSeparator();
  edit_menu_->addAction(quote_act_);
  edit_menu_->addAction(clean_double_line_breaks_act_);
  edit_menu_->addSeparator();
  edit_menu_->addAction(open_settings_act_);

  crypt_menu_ = menuBar()->addMenu(tr("Operations"));
  // Encrypt carries the reason it is greyed out in its tooltip.
  crypt_menu_->setToolTipsVisible(true);
  crypt_menu_->addAction(sym_encrypt_act_);
  crypt_menu_->addAction(encrypt_act_);
  crypt_menu_->addAction(encrypt_sign_act_);
  crypt_menu_->addAction(decrypt_act_);
  crypt_menu_->addAction(decrypt_verify_act_);
  crypt_menu_->addSeparator();
  crypt_menu_->addAction(sign_act_);
  crypt_menu_->addAction(verify_act_);
  crypt_menu_->addSeparator();

  key_menu_ = menuBar()->addMenu(tr("Keys"));
  key_menu_->addAction(generate_key_pair_act_);
  key_menu_->addAction(quick_generate_key_act_);
  import_key_menu_ = key_menu_->addMenu(tr("Import Key"));
  import_key_menu_->setIcon(QIcon(":/icons/key_import.png"));
  import_key_menu_->addAction(import_key_from_file_act_);
  import_key_menu_->addAction(import_key_from_edit_act_);
  import_key_menu_->addAction(import_key_from_clipboard_act_);
  key_menu_->addAction(open_key_management_act_);
  key_menu_->addSeparator();
  key_menu_->addAction(forget_passphrases_act_);

  // A menu of its own rather than a corner of File. A profile is the whole of
  // what this window is looking at — its settings, its keys, its saved state —
  // so every action that changes or produces one belongs together, and none of
  // them has anything to do with the document in front of the user.
  //
  // Three groups, because there are exactly three things a user can mean here,
  // and the two that get confused are the last two:
  //
  //   1. the profiles this computer keeps — pick one, or make one
  //   2. a profile *file*, worked in directly and left a file, exactly as a
  //      document is opened and saved back
  //   3. converting between the two — a file becomes a profile kept here, or
  //      this profile becomes a file
  //
  // "Open" and "Import" both start at a `.gfp` and are routinely read as
  // the same act. Separating them here is the only place the interface can say
  // that one leaves nothing behind and the other adds a profile permanently.
  //
  // Absent entirely where profiles are not offered — see create_actions().
  // Not built and then hidden, because every action it would hold is null
  // there.
  if (!IsRunningInAppSandbox()) {
    profile_menu_ = menuBar()->addMenu(tr("Profiles"));
    profile_menu_->setToolTipsVisible(true);

    profile_menu_->addAction(open_profile_act_);

    recent_profile_menu_ = profile_menu_->addMenu(tr("Open Recent"));
    recent_profile_menu_->setToolTipsVisible(true);
    // Filled on the way open, never cached: another window may have opened a
    // profile since this menu was built, and each process stamps its own
    // marker.
    connect(recent_profile_menu_, &QMenu::aboutToShow, this,
            &MainWindow::slot_refresh_recent_profiles);

    profile_menu_->addAction(new_profile_act_);
    profile_menu_->addAction(new_temp_profile_act_);

    profile_menu_->addSeparator();
    profile_menu_->addAction(open_package_act_);

    profile_menu_->addSeparator();
    profile_menu_->addAction(import_profile_act_);
    profile_menu_->addAction(export_profile_act_);
  }

  advance_menu_ = menuBar()->addMenu(tr("Advanced"));
  // The controllers are left out of any sandbox, where they are not useful and
  // may confuse users. The menu itself stays for the module entries on it (the
  // IMAP controller and the OpenPGP inspector).
  if (!IsRunningInSandBox()) {
    // Only show Smart Card Controller if GnuPG is supported, since it is not
    // useful for other engines.
#if GF_ENGINE_GNUPG
    if (GetGSS().IsEngineSupported(OpenPGPEngine::kGNUPG)) {
      advance_menu_->addAction(smart_card_controller_open_act_);
    }
#endif
    advance_menu_->addAction(module_controller_open_act_);
  }

  view_menu_ = menuBar()->addMenu(tr("View"));
  // The panel toggles are appended later, when the tool bars and docks are
  // built, so the text option keeps the top of the menu to itself.
  //
  // An empty submenu owned by the window, refilled by
  // sync_text_direction_action() with whichever page is current. Its title is
  // taken from that page so the label is translated in one place.
  text_direction_menu_ = view_menu_->addMenu(QString{});
  view_menu_->addSeparator();
  view_menu_->addAction(show_open_tabs_act_);
#if !defined(Q_OS_MACOS)
  // macOS adds its own "Enter Full Screen" to a menu called View.
  view_menu_->addAction(full_screen_act_);
#endif
  view_menu_->addSeparator();

  help_menu_ = menuBar()->addMenu(tr("Help"));
  help_menu_->addAction(start_wizard_act_);
  help_menu_->addAction(show_log_view_act_);
  help_menu_->addSeparator();

  help_menu_->addAction(about_act_);

  // The anchors module UI scripts attach to. The menus are the Host's; a
  // script only ever names the anchor.
  const auto ctx = [this]() {
    return Lua::LuaPlacements::EditorContext(edit_);
  };
  Lua::LuaPlacements::AttachMenu("main.menu.file.workspace", workspace_menu_,
                                 ctx);
  Lua::LuaPlacements::AttachMenu("main.menu.advanced", advance_menu_, ctx);
  Lua::LuaPlacements::AttachMenu("main.menu.help", help_menu_, ctx);
  Lua::LuaPlacements::AttachMenu("main.menu.import_key", import_key_menu_, ctx);
  Lua::LuaPlacements::AttachMenu("main.menu.operations", crypt_menu_, ctx);
}

void MainWindow::create_tool_bars() {
  file_tool_bar_ = addToolBar(tr("File"));
  file_tool_bar_->setObjectName("fileToolBar");
  SetupToolBar(file_tool_bar_, icon_style_, icon_size_);

  open_button_ = new QToolButton(this);
  // Named for the manual's screenshots, which point at these two.
  open_button_->setObjectName(u"openButton"_s);
  SetupMenuToolButton(open_button_, open_menu_, QIcon(":/icons/open.png"),
                      tr("Open"), tr("Open a file or directory"), icon_style_,
                      icon_size_);
  file_tool_bar_->addWidget(open_button_);

  workspace_button_ = new QToolButton(this);
  workspace_button_->setObjectName(u"workspaceButton"_s);
  SetupMenuToolButton(workspace_button_, workspace_menu_,
                      QIcon(":/icons/workspace.png"), tr("Workspace"),
                      tr("Open a new tab"), icon_style_,
                      icon_size_);
  file_tool_bar_->addWidget(workspace_button_);

  file_tool_bar_->addSeparator();
  file_tool_bar_->addAction(save_act_);

  view_menu_->addAction(file_tool_bar_->toggleViewAction());

  crypt_tool_bar_ = addToolBar(tr("Operations"));
  crypt_tool_bar_->setObjectName("cryptToolBar");
  SetupToolBar(crypt_tool_bar_, icon_style_, icon_size_);
  view_menu_->addAction(crypt_tool_bar_->toggleViewAction());

  key_tool_bar_ = addToolBar(tr("Keys"));
  key_tool_bar_->setObjectName("keyToolBar");
  SetupToolBar(key_tool_bar_, icon_style_, icon_size_);

  import_button_ = new QToolButton(this);
  // Named for the manual's screenshots, which point at it.
  import_button_->setObjectName(u"importKeyButton"_s);
  SetupMenuToolButton(import_button_, import_key_menu_,
                      QIcon(":/icons/key_import.png"), tr("Import"),
                      tr("Import a key from file, editor, or clipboard"),
                      icon_style_, icon_size_);

  // A click opens the wizard; holding the button offers the one-click
  // variant, as Encrypt offers Sym. Encrypt.
  generate_button_ = new QToolButton(this);
  generate_button_->setObjectName(u"generateKeyButton"_s);
  SetupActionFamilyToolButton(generate_button_,
                              {generate_key_pair_act_, quick_generate_key_act_},
                              1, icon_style_, icon_size_);
  key_tool_bar_->addWidget(generate_button_);
  key_tool_bar_->addWidget(import_button_);
  key_tool_bar_->addAction(open_key_management_act_);

  view_menu_->addAction(key_tool_bar_->toggleViewAction());

  edit_tool_bar_ = addToolBar(tr("Edit"));
  edit_tool_bar_->setObjectName("editToolBar");
  SetupToolBar(edit_tool_bar_, icon_style_, icon_size_);
  edit_tool_bar_->addAction(copy_act_);
  edit_tool_bar_->addAction(paste_act_);
  edit_tool_bar_->addAction(select_all_act_);
  edit_tool_bar_->hide();
  view_menu_->addAction(edit_tool_bar_->toggleViewAction());

  special_edit_tool_bar_ = addToolBar(tr("Text Tools"));
  special_edit_tool_bar_->setObjectName("specialEditToolBar");
  SetupToolBar(special_edit_tool_bar_, icon_style_, icon_size_);
  special_edit_tool_bar_->addAction(quote_act_);
  special_edit_tool_bar_->addAction(clean_double_line_breaks_act_);
  special_edit_tool_bar_->hide();
  view_menu_->addAction(special_edit_tool_bar_->toggleViewAction());
}

void MainWindow::create_status_bar() {
  status_indicator_bar_ = new StatusIndicatorBar(this);

  // Which profile this window is using, and whether this session is portable.
  // Both are fixed for the window's whole life — opening another profile opens
  // another window, and the mode is settled before the event loop starts — so
  // they are set once here. Worth the space: with two windows open on two
  // profiles, nothing else on screen says which keys are in front of you.
  const auto& profile = ProfileSession::Instance().Profile();
  const auto* packaged = dynamic_cast<const PackagedProfile*>(&profile);

  // The segment still says which keys are in front of the user where profiles
  // are not offered — it is just no longer a way in to managing them.
  const auto profiles_offered = !IsRunningInAppSandbox();

  status_indicator_bar_->SetProfile(DescribeProfileIndicator(
      profile.Kind(), CurrentProfileDisplayName(), profile.Root(),
      packaged != nullptr ? packaged->PackagePath() : QString(),
      profiles_offered,
      // Straight from the storage driver. Opening a package tries for somewhere
      // this machine does not leave it readable and quietly settles for less
      // when there is nowhere, so which of those happened is the user's to
      // know rather than something to keep from them.
      ProfileSession::Instance().Accessor().Label(),
      ProfileSession::Instance().Accessor().IsAreaResident(
          ProfileArea::kSecure)));

  // The mirrored property, not IsPortableBuild(): a --profile session on a
  // portable build is not a portable session.
  status_indicator_bar_->SetDeployment(DescribeDeploymentIndicator(
      qApp->property("GFPortableMode").toBool(),
      GlobalSettingStation::GetInstance().IsSelfContainedProfile()));

  // Left unconnected rather than connected to nothing: open_profile_act_ is
  // null where profiles are not offered.
  if (profiles_offered) {
    connect(status_indicator_bar_, &StatusIndicatorBar::SignalProfileClicked,
            this, [this]() { open_profile_act_->trigger(); });
  }

  // Both readings are spelled out in full on the About dialog's Status tab,
  // which is where a click on either one lands.
  const auto open_status_tab = [this]() {
    // The tab is found by matching its text, so the lookup has to happen in
    // AboutDialog's own translation context.
    auto* dialog = new AboutDialog(AboutDialog::tr("Status"), this);
    dialog->show();
    dialog->raise();
    dialog->activateWindow();
  };
  connect(status_indicator_bar_, &StatusIndicatorBar::SignalEngineClicked, this,
          open_status_tab);
  connect(status_indicator_bar_, &StatusIndicatorBar::SignalDeploymentClicked,
          this, open_status_tab);

  statusBar()->addPermanentWidget(status_indicator_bar_);

  // What a module's menu entry badges (an update waiting, say), where it is
  // seen without opening the menu. The anchors attached in create_menus().
  Lua::LuaPlacements::AttachAttention(
      {"main.menu.help", "main.menu.advanced", "main.menu.operations",
       "main.menu.import_key", "main.menu.file.workspace"},
      status_indicator_bar_,
      [this]() { return Lua::LuaPlacements::EditorContext(edit_); });

  statusBar()->showMessage(tr("Ready"), 2000);
}

void MainWindow::create_dock_windows() {
  key_list_dock_ = new QDockWidget(tr("Key ToolBox"), this);
  key_list_dock_->setObjectName(u"keyListDock"_s);
  key_list_dock_->setAllowedAreas(Qt::LeftDockWidgetArea |
                                  Qt::RightDockWidgetArea);
  // Wider default so the vertical category tab column leaves the key table
  // usable.
  key_list_dock_->setMinimumWidth(320);
  key_list_dock_->setMaximumWidth(QWIDGETSIZE_MAX);

  addDockWidget(Qt::RightDockWidgetArea, key_list_dock_);

  // The dock is width-constrained, so use the compact colour rail for the
  // category strip (the Key Management window keeps the full text list).
  m_key_list_->SetCategoryRailCompact(true);

  // The dock is an operation panel (check a key or two, then run a PGP op), so
  // default to a compact, identity-focused column set and persist the choice
  // independently of the Key Management window. The optional columns (Key ID,
  // Trust, ...) remain available through the Columns chooser.
  m_key_list_->SetPersistenceScope(
      "toolbox", GpgKeyTableColumn::kTYPE | GpgKeyTableColumn::kNAME |
                     GpgKeyTableColumn::kEMAIL_ADDRESS |
                     GpgKeyTableColumn::kUSAGE);

  // What each built-in tab holds is the shell's rule, which Key Management
  // and the phone's key list share.
  using C = BuiltinKeyCategory;
  const auto builtin = [](C category) {
    return [category](const GpgAbstractKey* key) {
      return MatchesBuiltinKeyCategory(category, key);
    };
  };

  m_key_list_->AddListGroupTab(tr("Default"), BuiltinKeyCategoryId(C::kDefault),
                               GpgKeyTableDisplayMode::kPUBLIC_KEY |
                                   GpgKeyTableDisplayMode::kPRIVATE_KEY,
                               builtin(C::kDefault));

  m_key_list_->AddListGroupTab(
      tr("Key Group"), BuiltinKeyCategoryId(C::kKeyGroup),
      GpgKeyTableDisplayMode::kPUBLIC_KEY,
      [](const GpgAbstractKey* key) -> bool {
        // The working set's groups: a disabled one is left out, as the
        // Default tab leaves out a disabled key.
        return MatchesBuiltinKeyCategory(C::kKeyGroup, key) &&
               MatchesBuiltinKeyCategory(C::kDefault, key);
      });

  m_key_list_->AddListGroupTab(
      tr("Only Public Key"), BuiltinKeyCategoryId(C::kOnlyPublicKey),
      GpgKeyTableDisplayMode::kPUBLIC_KEY, builtin(C::kOnlyPublicKey));

  m_key_list_->AddListGroupTab(
      tr("Has Private Key"), BuiltinKeyCategoryId(C::kHasPrivateKey),
      GpgKeyTableDisplayMode::kPRIVATE_KEY, builtin(C::kHasPrivateKey));

  // Per-window order for the integrated (built-in) tabs; custom categories use
  // a separate, shared order (see KeyList).
  m_key_list_->SetTabOrderSettingsKey(SettingItems::kToolboxTabOrder.key);

  // The dock's checked keys are the everyday working set (the recipients of the
  // next operation), so this is the one key list that may carry them across
  // restarts; the user setting decides whether it actually does.
  m_key_list_->SetRememberCheckedKeys(true);

  // Recipient privacy: the user may restrict the dock to one checked key so a
  // previous recipient never rides along on the next message.
  m_key_list_->SetSingleCheckAllowed(true);

  m_key_list_->RebuildCategoryTabs();

  m_key_list_->setMinimumWidth(320);
  m_key_list_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
  m_key_list_->SlotRefresh();

  key_list_dock_->setWidget(m_key_list_);
  view_menu_->addAction(key_list_dock_->toggleViewAction());

  info_board_dock_ = new QDockWidget(tr("Status Panel"), this);
  info_board_dock_->setObjectName(u"infoBoardDock"_s);
  info_board_dock_->setAllowedAreas(Qt::BottomDockWidgetArea);
  info_board_dock_->setMinimumHeight(120);
  info_board_dock_->setMaximumHeight(QWIDGETSIZE_MAX);

  addDockWidget(Qt::BottomDockWidgetArea, info_board_dock_);
  info_board_dock_->setWidget(info_board_);
  // A closed panel comes back for a new result only; everything else about
  // its visibility is the user's, through its close button and the View menu.
  RevealOnNewResult(info_board_, info_board_dock_);
  // Expanded / Collapsed is a presentation of a visible panel, never a
  // stand-in for hiding it.
  status_dock_presenter_ = new StatusDockPresenter(
      this, info_board_dock_, info_board_, u"status_dock_state"_s);
  info_board_->AddBarAction(status_dock_presenter_->ToggleAction());

  if (info_board_dock_->widget() != nullptr &&
      info_board_dock_->widget()->layout() != nullptr) {
    info_board_dock_->widget()->layout()->setContentsMargins(0, 0, 0, 0);
  }

  view_menu_->addAction(info_board_dock_->toggleViewAction());

  connect(m_key_list_, &KeyList::SignalKeyChecked, this,
          [=]() { slot_update_operations_menu_by_checked_keys(~0); });
}

void MainWindow::apply_default_layout() {
  const QRect available = AvailableGeometryOf(this);

  constexpr double kWindowScale = 0.82;
  constexpr double kTargetAspect = 1.45;
  constexpr double kKeyListRatio = 0.35;
  constexpr double kInfoBoardRatio = 0.30;

  int target_width =
      std::clamp(static_cast<int>(available.width() * kWindowScale), 900, 1360);

  int target_height =
      std::clamp(static_cast<int>(target_width / kTargetAspect), 700, 1000);

  if (target_height > static_cast<int>(available.height() * kWindowScale)) {
    target_height = std::clamp(
        static_cast<int>(available.height() * kWindowScale), 680, 960);

    target_width =
        std::clamp(static_cast<int>(target_height * kTargetAspect), 900, 1360);
  }

  resize(target_width, target_height);

  if (key_list_dock_ != nullptr) {
    const int key_min_width = available.width() < 1100 ? 260 : 300;

    const int key_max_width =
        std::clamp(static_cast<int>(target_width * 0.48), 420, 620);

    const int key_width =
        std::clamp(static_cast<int>(target_width * kKeyListRatio),
                   key_min_width, key_max_width);

    key_list_dock_->setMinimumWidth(key_min_width);
    key_list_dock_->setMaximumWidth(QWIDGETSIZE_MAX);

    resizeDocks({key_list_dock_}, {key_width}, Qt::Horizontal);
  }

  if (info_board_dock_ != nullptr) {
    const int info_min_height = available.height() < 750 ? 110 : 135;

    const int info_max_height =
        std::clamp(static_cast<int>(target_height * 0.34), 220, 340);

    const int info_height =
        std::clamp(static_cast<int>(target_height * kInfoBoardRatio),
                   info_min_height, info_max_height);

    // Through the presenter: a panel that is collapsed right now keeps its
    // bar, and gets this geometry when it is expanded.
    status_dock_presenter_->SetExpandedGeometry(info_min_height, info_height);
  }

  QRect target_rect = frameGeometry();
  target_rect.setSize(size());
  target_rect.moveCenter(available.center());
  target_rect = ClampRectToAvailableGeometry(target_rect, available);
  move(target_rect.topLeft());
}

void MainWindow::apply_tool_bar_appearance() {
  const auto tool_button_style = icon_style_;
  const auto icon_size = icon_size_;

  const QList<QToolBar*> toolbars = {
      file_tool_bar_, crypt_tool_bar_,        key_tool_bar_,
      edit_tool_bar_, special_edit_tool_bar_,
  };

  for (auto* toolbar : toolbars) {
    if (toolbar == nullptr) continue;

    toolbar->setToolButtonStyle(tool_button_style);
    toolbar->setIconSize(icon_size);
  }

  QList<QToolButton*> menu_buttons = {
      generate_button_,
      open_button_,
      workspace_button_,
      import_button_,
  };
  for (const auto& button : crypt_family_buttons_) menu_buttons.append(button);

  for (auto* button : menu_buttons) {
    if (button == nullptr) continue;

    button->setToolButtonStyle(tool_button_style);
    button->setIconSize(icon_size);
    button->updateGeometry();
    button->update();
  }

  setToolButtonStyle(tool_button_style);
  setIconSize(icon_size);

  if (crypt_tool_bar_ != nullptr) EvenToolBarButtonWidths(crypt_tool_bar_);
}

}  // namespace GpgFrontend::UI
