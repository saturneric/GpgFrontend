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
#include "core/utils/AsyncUtils.h"
#include "core/utils/MemoryUtils.h"
#include "ui/function/GpgOperaHelper.h"
#include "ui/widgets/FilePage.h"
#include "ui/widgets/TextEdit.h"

namespace GpgFrontend::UI {

namespace {

/// The most files one folder batch takes. Past it, the person picks a
/// smaller folder or a command line tool.
constexpr qsizetype kFolderBatchLimit = 100000;

/// Removes the folders in @p created that stayed empty, deepest first.
void RemoveEmptyCreatedFolders(QStringList created) {
  std::sort(
      created.begin(), created.end(),
      [](const QString& a, const QString& b) { return a.size() > b.size(); });
  // rmdir() removes an empty folder only.
  for (const auto& folder : created) QDir().rmdir(folder);
}

}  // namespace

void MainWindow::SlotFolderBatch(const QString& folder,
                                 unsigned int operation) {
  const auto op = static_cast<GpgOperation>(operation);
  auto* file_page = edit_->CurFilePage();
  const bool ascii =
      file_page != nullptr
          ? file_page->IsASCIIMode()
          : !SettingItems::kNonAsciiAtFileOperation.Read(GetSettings());

  // Off the GUI thread: a folder of many thousands of files takes a while
  // to list.
  auto scan = SecureCreateSharedObject<Shell::FolderBatchScan>();
  const QList<OperaWaitingCb> operas = {[=](const OperaWaitingHd& hd) {
    RunOperaAsync(
        [=](const DataObjectPtr&) -> GFOperaStatus {
          *scan =
              Shell::ScanFolderForBatch(folder, op, ascii, kFolderBatchLimit);
          return 0;
        },
        [hd](GFOperaStatus, const DataObjectPtr&) { hd(); },
        u"ScanFolderForBatch"_s);
  }};
  GpgOperaHelper::WaitForMultipleOperas(this, tr("Looking Through the Folder"),
                                        operas);
  // Another batch was running, and this one did not start.
  if (scan->folder.isEmpty()) return;

  if (scan->truncated) {
    const auto limit = QLocale().toString(kFolderBatchLimit);
    QMessageBox::critical(
        this, tr("Too Many Files"),
        tr("The folder \"%1\" holds more than %2 files. Choose a smaller "
           "folder.")
            .arg(QFileInfo(folder).fileName(), limit));
    return;
  }
  if (op != kVERIFY && scan->output_root.isEmpty()) {
    QMessageBox::critical(this, tr("Error"),
                          tr("There is no folder beside \"%1\" to put the "
                             "results in.")
                              .arg(folder));
    return;
  }
  if (scan->items.isEmpty()) {
    QMessageBox::information(
        this, tr("Nothing to Do"),
        tr("The folder \"%1\" holds no file this operation takes.")
            .arg(QFileInfo(folder).fileName()));
    return;
  }

  const auto replace = confirm_folder_batch_helper(*scan, op);
  if (!replace) return;

  QStringList inputs;
  QStringList outputs;
  for (const auto& item : scan->items) {
    if (item.output_exists && !*replace) continue;
    inputs.append(item.input);
    outputs.append(item.output);
  }
  if (inputs.isEmpty()) {
    QMessageBox::information(this, tr("Nothing to Do"),
                             tr("Every file already has its result in \"%1\".")
                                 .arg(scan->output_root));
    return;
  }

  // The output folder mirrors the tree: its folders are made first, and the
  // ones that stayed empty go again after.
  QStringList created;
  if (op != kVERIFY) {
    QSet<QString> parents;
    for (const auto& output : outputs) {
      parents.insert(QFileInfo(output).absolutePath());
    }
    for (const auto& parent : parents) {
      // Every missing folder on the way, the output root included.
      QStringList missing;
      for (QString at = parent; !QFileInfo::exists(at);
           at = QFileInfo(at).absolutePath()) {
        missing.append(at);
      }
      if (!QDir().mkpath(parent)) {
        RemoveEmptyCreatedFolders(created);
        QMessageBox::critical(
            this, tr("Error"),
            tr("Cannot create the folder \"%1\".").arg(parent));
        return;
      }
      created.append(missing);
    }
  }

  switch (op) {
    case kENCRYPT:
      SlotFileEncrypt(inputs, ascii, outputs);
      break;
    case kENCRYPT_SIGN:
      SlotFileEncryptSign(inputs, ascii, outputs);
      break;
    case kDECRYPT:
      SlotFileDecrypt(inputs, outputs);
      break;
    case kDECRYPT_VERIFY:
      SlotFileDecryptVerify(inputs, outputs);
      break;
    case kSIGN:
      SlotFileSign(inputs, ascii, outputs);
      break;
    case kVERIFY:
      SlotFileVerify(inputs, outputs);
      break;
    default:
      break;
  }

  RemoveEmptyCreatedFolders(created);
}

auto MainWindow::confirm_folder_batch_helper(const Shell::FolderBatchScan& scan,
                                             GpgOperation op)
    -> std::optional<bool> {
  QString title;
  switch (op) {
    case kENCRYPT:
      title = tr("Encrypt Each File Inside");
      break;
    case kDECRYPT:
      title = tr("Decrypt Each File Inside");
      break;
    case kSIGN:
      title = tr("Sign Each File Inside");
      break;
    case kVERIFY:
      title = tr("Verify Each File Inside");
      break;
    case kENCRYPT_SIGN:
      title = tr("Encrypt and Sign Each File Inside");
      break;
    case kDECRYPT_VERIFY:
      title = tr("Decrypt and Verify Each File Inside");
      break;
    default:
      return std::nullopt;
  }

  QDialog dialog(this);
  dialog.setWindowTitle(title);
  auto* layout = new QVBoxLayout(&dialog);

  // A plain count: a call in the place of %n hides the string from lupdate.
  const int count = static_cast<int>(scan.items.size());
  const auto size = QLocale().formattedDataSize(scan.total_bytes);
  auto* found = new QLabel(
      (op == kVERIFY ? tr("%n signature(s) with their data files, in \"%1\".",
                          nullptr, count)
                     : tr("%n file(s), %2, in \"%1\".", nullptr, count))
          .arg(QFileInfo(scan.folder).fileName(), size),
      &dialog);
  found->setWordWrap(true);
  layout->addWidget(found);

  QStringList left_out;
  if (scan.skipped_other > 0) {
    const int n = scan.skipped_other;
    left_out.append(op == kVERIFY
                        ? tr("%n without a signature or data file", nullptr, n)
                        : tr("%n this operation does not take", nullptr, n));
  }
  if (scan.skipped_hidden > 0) {
    const int n = scan.skipped_hidden;
    left_out.append(tr("%n hidden", nullptr, n));
  }
  if (scan.skipped_links > 0) {
    const int n = scan.skipped_links;
    left_out.append(tr("%n link(s)", nullptr, n));
  }
  if (scan.skipped_unreadable > 0) {
    const int n = scan.skipped_unreadable;
    left_out.append(tr("%n unreadable", nullptr, n));
  }
  if (!left_out.isEmpty()) {
    auto* skipped =
        new QLabel(tr("Left out: %1.").arg(left_out.join(u", "_s)), &dialog);
    skipped->setWordWrap(true);
    layout->addWidget(skipped);
  }

  QRadioButton* skip_existing = nullptr;
  if (op != kVERIFY) {
    auto* where = new QLabel(
        tr("The results go to \"%1\". The files in \"%2\" are not changed.")
            .arg(QDir::toNativeSeparators(scan.output_root),
                 QFileInfo(scan.folder).fileName()),
        &dialog);
    where->setWordWrap(true);
    where->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(where);

    const int existing = static_cast<int>(
        std::count_if(scan.items.cbegin(), scan.items.cend(),
                      [](const auto& item) { return item.output_exists; }));
    if (existing > 0) {
      auto* box = new QGroupBox(
          tr("%n file(s) already have a result there.", nullptr, existing),
          &dialog);
      auto* box_layout = new QVBoxLayout(box);
      skip_existing = new QRadioButton(tr("Skip them"), box);
      auto* replace_existing =
          new QRadioButton(tr("Replace their results"), box);
      skip_existing->setChecked(true);
      box_layout->addWidget(skip_existing);
      box_layout->addWidget(replace_existing);
      layout->addWidget(box);
    }
  }

  auto* buttons = new QDialogButtonBox(&dialog);
  buttons->addButton(tr("Start"), QDialogButtonBox::AcceptRole);
  buttons->addButton(QDialogButtonBox::Cancel);
  connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
  connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
  layout->addWidget(buttons);

  dialog.resize(std::max(dialog.sizeHint().width(), 480),
                dialog.sizeHint().height());
  if (dialog.exec() != QDialog::Accepted) return std::nullopt;
  return skip_existing == nullptr || !skip_existing->isChecked();
}

}  // namespace GpgFrontend::UI
