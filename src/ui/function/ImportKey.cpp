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

#include "ui/function/ImportKey.h"

#include <cstring>

#include "core/function/GlobalSettingStation.h"
#include "core/function/SettingCatalog.h"
#include "core/function/openpgp/KeyImportExportOperation.h"
#include "core/model/GpgImportInformation.h"
#include "core/utils/AsyncUtils.h"
#include "core/utils/IOUtils.h"
#include "shell/rules/KeyBackupRules.h"
#include "ui/UISignalStation.h"
#include "ui/dialog/AppKeyPinDialog.h"
#include "ui/dialog/import_export/KeyImportDetailDialog.h"
#include "ui/function/GpgErrorMessageBox.h"
#include "ui/function/GpgOperaHelper.h"

namespace GpgFrontend::UI {

namespace {

/// The import's report, once the key list has reloaded.
void ShowImportReport(QWidget* parent, int channel,
                      const QSharedPointer<GpgImportInformation>& info) {
  // Deferred until the database has actually reloaded, and disconnected as soon
  // as it fires so a later refresh does not open the same dialog again. The
  // signal station is the context object because it outlives every caller --
  // the import can be started from a widget that is gone by the time the
  // refresh lands.
  // The parent is held weakly for the same reason: a raw pointer here was a
  // dialog parented to a widget that might already be gone.
  //
  // Single-shot through Qt rather than a Connection the slot disconnects and
  // deletes itself: a module's import gets here off the GUI thread, and a
  // refresh finishing between connect() and the store into that Connection
  // ran the slot on the GUI thread, which deleted it before the store.
  const QPointer<QWidget> weak_parent = parent;
  QObject::connect(
      UISignalStation::GetInstance(),
      &UISignalStation::SignalKeyDatabaseRefreshDone,
      UISignalStation::GetInstance(),
      [=]() -> void {
        (new KeyImportDetailDialog(channel, info, weak_parent.data()));
      },
      Qt::SingleShotConnection);

  emit UISignalStation::GetInstance() -> SignalKeyDatabaseRefresh();
}

/// Tries at the backup code before giving up, as at a key's passphrase.
constexpr int kKeyBackupCodeTries = 3;

/// Open an encrypted key backup (OpenKeychain's "Backup key") with the code
/// the user types, and import the keys inside.
void ImportKeyBackupFrom(QWidget* parent, int channel,
                         const Shell::KeyBackup& backup,
                         const GFBuffer& in_buffer) {
  const auto prompt = Shell::KeyBackupCodePrompt(backup);
  auto texts = DefaultSecretPromptTexts(SecretPromptSubject::kKeyPackage,
                                        SecretPromptMode::kUNLOCK);
  texts.window_title = prompt.title;
  texts.subtitle = prompt.text;
  texts.current_label =
      QCoreApplication::translate("GpgFrontend::UI", "Backup code");
  texts.reveal_label =
      QCoreApplication::translate("GpgFrontend::UI", "Show code");

  for (int attempt = 0; attempt < kKeyBackupCodeTries; ++attempt) {
    AppKeyPinDialog dialog(SecretPromptMode::kUNLOCK, texts, parent);
    if (attempt > 0) {
      dialog.SetErrorText(
          Shell::DescribeKeyBackupProblem(Shell::KeyBackupProblem::kWrongCode)
              .text);
    }
    if (dialog.exec() != QDialog::Accepted) return;
    const auto code = dialog.Pin();
    dialog.Clear();
    if (code.Empty()) return;

    auto opened = std::make_shared<Shell::KeyBackupImport>();
    const QPointer<QWidget> window(parent);
    const auto err = GpgOperaHelper::RunOffGuiThread(
        parent, QCoreApplication::translate("GpgFrontend::UI", "Importing"),
        channel, [=]() -> GFError {
          *opened = Shell::ImportKeyBackup(channel, backup, in_buffer, code);
          return {};
        });
    // The window may have closed during the wait; what follows is shown
    // without it then.
    parent = window.data();
    // The import never ran (the key database went away, say): its empty
    // result read as a success.
    if (!err.Ok()) {
      RaiseFailureMessageBox(parent, err);
      return;
    }

    switch (opened->problem) {
      case Shell::KeyBackupProblem::kNone:
        ShowImportReport(parent, channel, opened->info);
        return;
      case Shell::KeyBackupProblem::kWrongCode:
        continue;
      case Shell::KeyBackupProblem::kNoKeys:
        break;
    }
    const auto words = Shell::DescribeKeyBackupProblem(opened->problem);
    QMessageBox::warning(parent, words.title, words.text);
    return;
  }

  const auto words =
      Shell::DescribeKeyBackupProblem(Shell::KeyBackupProblem::kWrongCode);
  QMessageBox::warning(parent, words.title, words.text);
}

}  // namespace

void ImportKeys(QWidget* parent, int channel, const GFBuffer& in_buffer,
                bool rev_cert) {
  const bool from_window =
      parent != nullptr && QThread::currentThread() == qApp->thread();

  // An encrypted key backup is opened with its code first. Only from a
  // window: a module's request has nobody to type the code.
  if (!rev_cert && from_window) {
    if (const auto backup = Shell::ReadKeyBackup(in_buffer)) {
      ImportKeyBackupFrom(parent, channel, *backup, in_buffer);
      return;
    }
  }

  using Info =
      decltype(KeyImportExportOperation::GetInstance(channel).ImportKey(
          in_buffer));
  auto imported = std::make_shared<Info>();
  const auto import = [=]() -> GFError {
    *imported =
        rev_cert ? KeyImportExportOperation::GetInstance(channel).ImportRevCert(
                       in_buffer)
                 : KeyImportExportOperation::GetInstance(channel).ImportKey(
                       in_buffer);
    return {};
  };
  // From a window, on the GPG runner behind a waiting dialog: a large keyring
  // froze the window while the engine parsed it. A module's request (no
  // parent, possibly off the GUI thread, under its engine lease) stays as it
  // was.
  if (from_window) {
    const QPointer<QWidget> window(parent);
    const auto err = GpgOperaHelper::RunOffGuiThread(
        parent, QCoreApplication::translate("GpgFrontend::UI", "Importing"),
        channel, import);
    // The window may have closed during the wait; the report then opens
    // without it.
    parent = window.data();
    // The import never ran: its empty result said "No keys found".
    if (!err.Ok()) {
      RaiseFailureMessageBox(parent, err);
      return;
    }
  } else {
    import();
  }
  ShowImportReport(parent, channel, *imported);
}

void ImportKeyFromFile(QWidget* parent, int channel) {
  auto file_name = QFileDialog::getOpenFileName(
      parent, QCoreApplication::translate("GpgFrontend::UI", "Open Key"),
      QString(),
      QCoreApplication::translate("GpgFrontend::UI", "Keyring files") +
          " (*.asc *.gpg *.pgp)");
  if (file_name.isEmpty()) return;

  QFileInfo file_info(file_name);

  if (!file_info.isFile() || !file_info.isReadable()) {
    QMessageBox::critical(
        parent, QCoreApplication::translate("GpgFrontend::UI", "Error"),
        QCoreApplication::translate(
            "GpgFrontend::UI",
            "Cannot open this file. Please make sure that this "
            "is a regular file and it's readable."));
    return;
  }

  if (file_info.size() > kMaxKeyFileBytes) {
    QMessageBox::critical(
        parent, QCoreApplication::translate("GpgFrontend::UI", "Error"),
        QCoreApplication::translate(
            "GpgFrontend::UI", "The target file is too large for a keyring."));
    return;
  }

  auto [succ, buffer] = ReadFileGFBuffer(file_name);
  if (!succ) {
    QMessageBox::critical(
        parent,
        QCoreApplication::translate("GpgFrontend::UI", "File Open Failed"),
        QCoreApplication::translate("GpgFrontend::UI",
                                    "Failed to open file: ") +
            file_name);
    return;
  }
  ImportKeys(parent, channel, buffer);
}

void ImportKeyFromClipboard(QWidget* parent, int channel) {
  QClipboard* cb = QApplication::clipboard();
  ImportKeys(parent, channel,
             GFBuffer{cb->text(QClipboard::Clipboard).toUtf8()});
}

namespace {

/// Ask before importing what was dropped, when the user wants to be asked.
auto ConfirmDroppedKeyImport(QWidget* parent) -> bool {
  if (!SettingItems::kConfirmImportKeys.Read(GetSettings())) return true;

  QDialog dialog(parent);
  dialog.setWindowTitle(
      QCoreApplication::translate("GpgFrontend::UI", "Import Keys"));
  auto* label = new QLabel(
      QCoreApplication::translate("GpgFrontend::UI",
                                  "You've dropped something on the key list.\n"
                                  "GpgFrontend will now try to import key(s)."),
      &dialog);
  auto* check_box = new QCheckBox(
      QCoreApplication::translate("GpgFrontend::UI",
                                  "Ask before importing keys next time."),
      &dialog);
  check_box->setChecked(true);
  auto* button_box = new QDialogButtonBox(
      QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
  QObject::connect(button_box, &QDialogButtonBox::accepted, &dialog,
                   &QDialog::accept);
  QObject::connect(button_box, &QDialogButtonBox::rejected, &dialog,
                   &QDialog::reject);
  auto* vbox = new QVBoxLayout(&dialog);
  vbox->addWidget(label);
  vbox->addWidget(check_box);
  vbox->addWidget(button_box);

  if (dialog.exec() != QDialog::Accepted) return false;
  auto settings = GetSettings();
  SettingItems::kConfirmImportKeys.Write(settings, check_box->isChecked());
  return true;
}

}  // namespace

auto ImportDroppedKeys(QWidget* parent, int channel, const QMimeData* mime)
    -> bool {
  if (mime == nullptr || (!mime->hasUrls() && !mime->hasText())) return false;
  if (!ConfirmDroppedKeyImport(parent)) return false;

  if (!mime->hasUrls()) {
    ImportKeys(parent, channel, GFBuffer(mime->text().toUtf8()));
    return true;
  }

  QStringList paths;
  for (const auto& url : mime->urls()) {
    if (url.isLocalFile()) paths.append(url.toLocalFile());
  }

  // Read off the GUI thread, each file under the keyring size cap that
  // picking a file already had; dropped files used to be read whole, however
  // large, with the window frozen meanwhile.
  // Each file straight into secure memory, as Import from File reads one:
  // a dropped secret key export is wiped with the buffers, not left behind
  // in the ones a growing byte array let go of.
  struct Read {
    QList<GFBuffer> files;
    QStringList skipped;
  };
  auto read = std::make_shared<Read>();
  GpgOperaHelper::WaitForOpera(
      parent, QCoreApplication::translate("GpgFrontend::UI", "Reading Keys"),
      [read, paths](const OperaWaitingHd& hd) {
        RunOperaAsync(
            [read, paths](const DataObjectPtr&) -> GFOperaStatus {
              for (const auto& path : paths) {
                const QFileInfo info(path);
                if (!info.isFile() || info.size() > kMaxKeyFileBytes) {
                  read->skipped.append(info.fileName());
                  continue;
                }
                auto [ok, bytes] = ReadFileGFBuffer(path);
                if (!ok) {
                  read->skipped.append(info.fileName());
                  continue;
                }
                read->files.append(std::move(bytes));
              }
              return 0;
            },
            [hd](GFOperaStatus, const DataObjectPtr&) { hd(); },
            "read_dropped_keys");
      });

  if (!read->skipped.isEmpty()) {
    QMessageBox::warning(
        parent, QCoreApplication::translate("GpgFrontend::UI", "Import Keys"),
        QCoreApplication::translate(
            "GpgFrontend::UI",
            "These files were not imported: they are not readable files, or "
            "too large for a keyring.\n\n%1")
            .arg(read->skipped.join(QChar::LineFeed)));
  }
  // One import for everything dropped: one refresh and one report, not one
  // per file.
  size_t total = 0;
  for (const auto& file : read->files) total += file.Size() + 1;
  if (total > static_cast<size_t>(read->files.size())) {
    // Each file on a line of its own, as they were joined before.
    GFBuffer joined(total);
    size_t at = 0;
    for (const auto& file : read->files) {
      if (file.Size() > 0) {
        std::memcpy(joined.Data() + at, file.Data(), file.Size());
      }
      at += file.Size();
      joined.Data()[at++] = '\n';
    }
    read->files.clear();
    ImportKeys(parent, channel, joined);
  }
  return true;
}

}  // namespace GpgFrontend::UI
