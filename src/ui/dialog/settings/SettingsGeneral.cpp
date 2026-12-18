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

#include "SettingsGeneral.h"

#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>

#include "SettingsDialog.h"
#include "core/function/GlobalSettingStation.h"
#include "core/function/SettingCatalog.h"
#include "core/module/ModuleInit.h"
#include "core/profile/ProfileSession.h"
#include "core/utils/CommonUtils.h"
#include "core/utils/GpgUtils.h"
#include "shell/present/KeyStatus.h"
#include "ui/function/FilePanelPath.h"
#include "ui/function/LanguageOptions.h"
#include "ui/lua/LuaPlacements.h"
#include "ui_GeneralSettings.h"

namespace GpgFrontend::UI {

GeneralTab::GeneralTab(QWidget* parent)
    : QWidget(parent),
      ui_(GpgFrontend::SecureCreateSharedObject<Ui_GeneralSettings>()) {
  ui_->setupUi(this);

  ui_->baseBox->setTitle(tr("Base"));

  ui_->modulePolicyLabel->setText(tr("Module Discovery:"));
  ui_->modulePolicyComboBox->addItem(tr("Only Integrated Modules"),
                                     "only_integrated");
  ui_->modulePolicyComboBox->addItem(tr("Also Look For Modules I've Added"),
                                     "all");
  ui_->modulePolicyComboBox->addItem(tr("Disable"), "disable");
  // Worded as discovery, because that is all it decides. Finding a module the
  // user added does not run it: its publisher key has to be trusted and the
  // module enabled, one at a time, in the module controller. A label reading
  // "All Modules" promised something the approval gate then quietly refused.
  //
  // No "Signed Packages Only": every policy is that now, because a native is
  // named by a verified descriptor rather than found on disk. A profile that
  // still stores the old key is read as the same value (see ModuleInit.h) and
  // rewritten the next time this dialog saves.

  ui_->importConfirmationBox->setTitle(tr("Operation"));

  ui_->defaultWorkspaceAsLabel->setText(tr("Default Workspace As:"));
  // The Host's two, then what modules offer on File > Workspace, such as
  // the Mailbox. The file panel is not offered where the sandbox keeps it
  // from working.
  if (!IsRunningInSandBox()) {
    ui_->defaultWorkspaceComboBox->addItem(QIcon(":/icons/file-operator.png"),
                                           tr("File Panel"), "file_panel");
  }
  ui_->defaultWorkspaceComboBox->addItem(QIcon(":/icons/misc_doc.png"),
                                         tr("Text Editor"), "text_editor");
  for (const auto& workspace : Lua::LuaPlacements::Workspaces()) {
    ui_->defaultWorkspaceComboBox->addItem(
        workspace.icon.isEmpty() ? QIcon() : QIcon(workspace.icon),
        workspace.title, workspace.id);
  }

  ui_->filePanelDefaultPathLabel->setText(tr("File Panel Opens At:"));

  ui_->restoreTextEditorPageCheckBox->setText(
      tr("Cache text editor contents."));

  ui_->importConfirmationCheckBox->setText(
      tr("Import files dropped on the Key List without confirmation."));

  ui_->rememberCheckedKeysCheckBox->setText(
      tr("Remember which keys are checked in the key list between restarts."));
  ui_->singleRecipientModeCheckBox->setText(
      tr("Allow only one checked key in the key list."));
  ui_->singleRecipientModeCheckBox->setToolTip(
      tr("Checking a key unchecks the others, so a recipient from an earlier "
         "message is not added to the next one by mistake."));
  ui_->confirmMultipleRecipientsCheckBox->setText(
      tr("Ask before encrypting to more than one recipient."));
  ui_->undoableOperationsCheckBox->setText(
      tr("Allow undoing encrypt, decrypt and other operations in the text "
         "editor."));
  ui_->undoableOperationsCheckBox->setToolTip(
      tr("Undo keeps the previous text in memory. After encrypting, that is "
         "the plaintext."));

  ui_->asciiModeCheckBox->setText(tr("Use Binary Mode for File Operations"));

  ui_->parallelFilesLabel->setText(tr("Files processed at the same time:"));
  ui_->parallelFilesSpinBox->setSpecialValueText(tr("Auto"));
  // Laid out for its numbers before "Auto" (longer in most languages) is set,
  // the box keeps that width, and even "Auto" fills it to the last pixel in
  // some styles: room for the text and a character to spare either side.
  ui_->parallelFilesSpinBox->setMinimumWidth(
      ui_->parallelFilesSpinBox->sizeHint().width() +
      (2 * ui_->parallelFilesSpinBox->fontMetrics().averageCharWidth()));
  ui_->parallelFilesSpinBox->setToolTip(
      tr("How many files of a batch are worked on at once. Auto uses about "
         "half of this computer's processor cores; 1 works on one file at a "
         "time. GnuPG decrypts and signs one file at a time."));

  ui_->folderResultsLabel->setText(tr("Results of a folder's files:"));
  ui_->folderResultsComboBox->addItem(tr("Beside Each File"), 0);
  ui_->folderResultsComboBox->addItem(tr("In a New Folder Beside the Folder"),
                                      1);
  ui_->folderResultsComboBox->setToolTip(
      tr("Where the results go when you decrypt, sign or verify a folder, or "
         "encrypt it file by file. A new folder beside it is named after what "
         "was done, such as \"Photos (encrypted)\". A file you chose itself "
         "always gets its result beside it."));

  ui_->folderArchiveLabel->setText(tr("Archive for encrypted folders:"));
  ui_->folderArchiveComboBox->addItem(QStringLiteral("TAR"),
                                      QStringLiteral("tar"));
  ui_->folderArchiveComboBox->addItem(QStringLiteral("ZIP"),
                                      QStringLiteral("zip"));
  ui_->folderArchiveComboBox->setToolTip(
      tr("What a folder is packed into before it is encrypted. Both open here "
         "and on the phone; older versions open TAR only."));

  ui_->expiringSoonLabel->setText(tr("Warn about keys expiring within:"));
  ui_->expiringSoonDaysSpinBox->setSuffix(tr(" days"));

  ui_->langBox->setTitle(tr("Language"));

  // Without wrapping, this note is laid out on a single line and drags the
  // whole settings page wider than the dialog, which stretches every control
  // on it -- the language box above most of all.
  ui_->langNoteLabel->setWordWrap(true);
  ui_->langNoteLabel->setText(
      "<b>" + tr("NOTE") + tr(": ") + "</b>" +
      tr("System Default follows your operating system. Choose a language "
         "here to override it. GpgFrontend restarts automatically when you "
         "change it."));

  ui_->dataBox->setTitle(tr("Data"));
  ui_->clearAllDataObjectsButton->setText(
      tr("Clear All Data Objects (Total Size: %1)")
          .arg(GlobalSettingStation::GetInstance().GetDataObjectsFilesSize()));

  // Hide some options in a sandbox, since they are not useful there and may
  // confuse users.
  if (IsRunningInSandBox()) {
    ui_->dataBox->setHidden(true);
    // Module discovery is all the Base box holds.
    ui_->baseBox->setHidden(true);
    // With the file panel gone, a choice only when a module offers one.
    const bool choice = ui_->defaultWorkspaceComboBox->count() > 1;
    ui_->defaultWorkspaceAsLabel->setVisible(choice);
    ui_->defaultWorkspaceComboBox->setVisible(choice);
    ui_->filePanelDefaultPathLabel->setHidden(true);
    ui_->filePanelDefaultPathComboBox->setHidden(true);
  }

  ui_->revealInFileExplorerButton->setText(tr("Reveal in File Explorer"));

  connect(ui_->langSelectBox, &QComboBox::currentIndexChanged, this,
          &GeneralTab::SignalRestartNeeded);
  // Modules are discovered while the core starts, so a new policy only takes
  // effect after a full restart.
  connect(ui_->modulePolicyComboBox, &QComboBox::currentIndexChanged, this,
          &GeneralTab::SignalDeepRestartNeeded);

  connect(ui_->clearAllDataObjectsButton, &QPushButton::clicked, this, [=]() {
    QMessageBox::StandardButton reply;
    reply = QMessageBox::question(
        this, tr("Confirm"),
        tr("Are you sure you want to clear all data objects?\nThis will result "
           "in the loss of all cached form positions, statuses, key servers, "
           "etc."),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (reply == QMessageBox::Yes) {
      GlobalSettingStation::GetInstance().ClearAllDataObjects();
      ui_->clearAllDataObjectsButton->setText(
          tr("Clear All Data Objects (Total Size: %1)")
              .arg(GlobalSettingStation::GetInstance()
                       .GetDataObjectsFilesSize()));
    }
  });

  connect(ui_->revealInFileExplorerButton, &QPushButton::clicked, this, [=]() {
    QDesktopServices::openUrl(QUrl::fromLocalFile(
        GlobalSettingStation::GetInstance().GetAppDataPath()));
  });

  SetSettings();
}

void GeneralTab::SetSettings() {
  auto settings = GetSettings();

  auto default_workspace_as = SettingItems::kDefaultWorkspaceAs.Read(settings);
  // What the editor opens in its place in a sandbox.
  if (default_workspace_as == "file_panel" && IsRunningInSandBox()) {
    default_workspace_as = "text_editor";
  }
  auto workspace_index =
      ui_->defaultWorkspaceComboBox->findData(default_workspace_as);
  if (workspace_index < 0 && !default_workspace_as.isEmpty()) {
    // A module's entry whose module is not loaded now: kept, so saving
    // other settings does not quietly change it.
    ui_->defaultWorkspaceComboBox->addItem(
        tr("%1 (not loaded)").arg(default_workspace_as), default_workspace_as);
    workspace_index = ui_->defaultWorkspaceComboBox->count() - 1;
  }
  ui_->defaultWorkspaceComboBox->setCurrentIndex(
      workspace_index >= 0
          ? workspace_index
          : ui_->defaultWorkspaceComboBox->findData("text_editor"));
  // Populated here rather than in the .ui so the workspace entry can carry the
  // profile's actual folder in its tooltip, and so it can be hidden for a
  // classic profile, which has no workspace of its own.
  ui_->filePanelDefaultPathComboBox->clear();
  if (const auto workspace = ProfileSession::Instance().WorkspacePath();
      !workspace.isEmpty()) {
    ui_->filePanelDefaultPathComboBox->addItem(
        tr("Profile Workspace"),
        FilePanelDefaultPathModeToString(FilePanelDefaultPathMode::kWORKSPACE));
    ui_->filePanelDefaultPathComboBox->setItemData(0, workspace,
                                                   Qt::ToolTipRole);
  }
  ui_->filePanelDefaultPathComboBox->addItem(
      tr("Home Folder"),
      FilePanelDefaultPathModeToString(FilePanelDefaultPathMode::kHOME));
  ui_->filePanelDefaultPathComboBox->addItem(
      tr("Working Directory"),
      FilePanelDefaultPathModeToString(FilePanelDefaultPathMode::kCWD));

  const auto stored_mode =
      SettingItems::kFilePanelDefaultPathMode.Read(settings);
  const auto mode = FilePanelDefaultPathModeToString(
      FilePanelDefaultPathModeFromString(stored_mode));
  const auto index = ui_->filePanelDefaultPathComboBox->findData(mode);
  ui_->filePanelDefaultPathComboBox->setCurrentIndex(index < 0 ? 0 : index);

  auto restore_text_editor_page =
      SettingItems::kRestoreTextEditorPage.Read(settings);
  ui_->restoreTextEditorPageCheckBox->setCheckState(
      restore_text_editor_page ? Qt::Checked : Qt::Unchecked);

  // The box says "without confirmation": ticked is the setting turned off.
  auto confirm_import_keys = SettingItems::kConfirmImportKeys.Read(settings);
  ui_->importConfirmationCheckBox->setCheckState(
      confirm_import_keys ? Qt::Unchecked : Qt::Checked);

  auto remember_checked_keys =
      SettingItems::kRememberCheckedKeys.Read(settings);
  ui_->rememberCheckedKeysCheckBox->setCheckState(
      remember_checked_keys ? Qt::Checked : Qt::Unchecked);

  auto single_recipient_mode =
      SettingItems::kSingleRecipientMode.Read(settings);
  ui_->singleRecipientModeCheckBox->setCheckState(
      single_recipient_mode ? Qt::Checked : Qt::Unchecked);

  auto confirm_multiple_recipients =
      SettingItems::kConfirmMultipleRecipients.Read(settings);
  ui_->confirmMultipleRecipientsCheckBox->setCheckState(
      confirm_multiple_recipients ? Qt::Checked : Qt::Unchecked);

  auto undoable_operations = SettingItems::kUndoableOperations.Read(settings);
  ui_->undoableOperationsCheckBox->setCheckState(
      undoable_operations ? Qt::Checked : Qt::Unchecked);

  ui_->expiringSoonDaysSpinBox->setValue(GetKeyExpiringSoonDays());

  // One parse, shared with the loader. The five-branch chain this replaces
  // ended in an else that called findData() and threw the answer away, so an
  // unrecognised stored value left the box showing whichever policy happened
  // to be selected -- the one case where showing the truth matters most.
  const auto policy = Module::ParseModuleLoadingPolicy(
                          SettingItems::kModuleLoadingPolicy.Read(settings))
                          .policy;
  ui_->modulePolicyComboBox->setCurrentIndex(
      ui_->modulePolicyComboBox->findData(
          Module::ModuleLoadingPolicyKey(policy)));

  auto non_ascii_at_file_operation =
      SettingItems::kNonAsciiAtFileOperation.Read(settings);
  // Set both ways: a revert must be able to untick it again.
  ui_->asciiModeCheckBox->setChecked(non_ascii_at_file_operation);

  ui_->parallelFilesSpinBox->setValue(
      SettingItems::kParallelFileOperations.Read(settings));
  ui_->folderResultsComboBox->setCurrentIndex(
      std::max(0, ui_->folderResultsComboBox->findData(
                      SettingItems::kFolderBatchResults.Read(settings))));
  ui_->folderArchiveComboBox->setCurrentIndex(std::max(
      0, ui_->folderArchiveComboBox->findData(
             SettingItems::kDesktopFolderArchiveFormat.Read(settings))));

  // Refilled rather than only reselected, so a revert cannot leave the box on a
  // language the settings no longer hold. Safe on both paths: the first call
  // comes from this tab's own constructor, before SettingsDialog connects
  // SignalRestartNeeded, and a revert runs with restart declarations
  // suppressed.
  PopulateLanguageComboBox(ui_->langSelectBox,
                           SettingItems::kLanguage.Read(settings));
}

void GeneralTab::ApplySettings() {
  auto settings = GpgFrontend::GetSettings();

  SettingItems::kDefaultWorkspaceAs.Write(
      settings, ui_->defaultWorkspaceComboBox->currentData().toString());

  SettingItems::kFilePanelDefaultPathMode.Write(
      settings, ui_->filePanelDefaultPathComboBox->currentData().toString());
  SettingItems::kRestoreTextEditorPage.Write(
      settings, ui_->restoreTextEditorPageCheckBox->isChecked());
  SettingItems::kConfirmImportKeys.Write(
      settings, !ui_->importConfirmationCheckBox->isChecked());
  SettingItems::kRememberCheckedKeys.Write(
      settings, ui_->rememberCheckedKeysCheckBox->isChecked());
  SettingItems::kSingleRecipientMode.Write(
      settings, ui_->singleRecipientModeCheckBox->isChecked());
  SettingItems::kConfirmMultipleRecipients.Write(
      settings, ui_->confirmMultipleRecipientsCheckBox->isChecked());
  SettingItems::kUndoableOperations.Write(
      settings, ui_->undoableOperationsCheckBox->isChecked());
  SettingItems::kExpiringSoonDays.Write(settings,
                                        ui_->expiringSoonDaysSpinBox->value());
  SettingItems::kLanguage.Write(settings,
                                ui_->langSelectBox->currentData().toString());
  SettingItems::kModuleLoadingPolicy.Write(
      settings, ui_->modulePolicyComboBox->currentData().toString());
  SettingItems::kNonAsciiAtFileOperation.Write(
      settings, ui_->asciiModeCheckBox->isChecked());
  SettingItems::kParallelFileOperations.Write(
      settings, ui_->parallelFilesSpinBox->value());
  SettingItems::kFolderBatchResults.Write(
      settings, ui_->folderResultsComboBox->currentData().toInt());
  SettingItems::kDesktopFolderArchiveFormat.Write(
      settings, ui_->folderArchiveComboBox->currentData().toString());
}

}  // namespace GpgFrontend::UI
