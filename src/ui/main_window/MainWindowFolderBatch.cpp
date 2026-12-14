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
#include "core/utils/FilesystemUtils.h"
#include "core/utils/MemoryUtils.h"
#include "ui/function/GpgOperaHelper.h"
#include "ui/widgets/FilePage.h"

namespace GpgFrontend::UI {

namespace {

/// The most files one folder batch takes. Past it, the person picks fewer
/// files or a command line tool.
constexpr qsizetype kFolderBatchLimit = 100000;

/// Removes the folders in @p created that stayed empty, deepest first.
void RemoveEmptyCreatedFolders(QStringList created) {
  std::sort(
      created.begin(), created.end(),
      [](const QString& a, const QString& b) { return a.size() > b.size(); });
  // rmdir() removes an empty folder only.
  for (const auto& folder : created) QDir().rmdir(folder);
}

/// How many items of @p scan were chosen themselves, not found in a folder.
auto ChosenFileCount(const Shell::FolderBatchScan& scan) -> int {
  return static_cast<int>(std::count_if(
      scan.items.cbegin(), scan.items.cend(), [&scan](const auto& item) {
        return std::none_of(scan.folders.cbegin(), scan.folders.cend(),
                            [&item](const QString& folder) {
                              return IsPathUnderDirectory(item.input, folder);
                            });
      }));
}

/// What @p scan passed over, one part per kind, for the confirmation.
auto LeftOutParts(const Shell::FolderBatchScan& scan, GpgOperation op)
    -> QStringList {
  QStringList left_out;
  if (scan.skipped_other > 0) {
    const int n = scan.skipped_other;
    left_out.append(
        op == kVERIFY
            ? MainWindow::tr("%n without a signature or data file", nullptr, n)
            : MainWindow::tr("%n this operation does not take", nullptr, n));
  }
  if (scan.skipped_hidden > 0) {
    const int n = scan.skipped_hidden;
    left_out.append(MainWindow::tr("%n hidden", nullptr, n));
  }
  if (scan.skipped_links > 0) {
    const int n = scan.skipped_links;
    left_out.append(MainWindow::tr("%n link(s)", nullptr, n));
  }
  if (scan.skipped_unreadable > 0) {
    const int n = scan.skipped_unreadable;
    left_out.append(MainWindow::tr("%n unreadable", nullptr, n));
  }
  return left_out;
}

}  // namespace

void MainWindow::run_file_selection(FilePage* page, GpgOperation op) {
  const auto paths = page->GetSelected();
  const bool ascii = page->IsASCIIMode();

  // Encrypting a folder packs it into one archive unless the page says
  // otherwise; the other operations have nothing else to do with a folder.
  const bool encrypts = op == kENCRYPT || op == kENCRYPT_SIGN;
  const bool has_folder =
      std::any_of(paths.cbegin(), paths.cend(),
                  [](const QString& path) { return QFileInfo(path).isDir(); });
  if (has_folder && (!encrypts || page->IsEachFileInside())) {
    exec_selection_batch_helper(paths, op, ascii);
    return;
  }

  switch (op) {
    case kENCRYPT:
      SlotFileEncrypt(paths, ascii);
      break;
    case kENCRYPT_SIGN:
      SlotFileEncryptSign(paths, ascii);
      break;
    case kDECRYPT:
      SlotFileDecrypt(paths);
      break;
    case kDECRYPT_VERIFY:
      SlotFileDecryptVerify(paths);
      break;
    case kSIGN:
      SlotFileSign(paths, ascii);
      break;
    case kVERIFY:
      SlotFileVerify(paths);
      break;
    default:
      break;
  }
}

void MainWindow::exec_selection_batch_helper(const QStringList& paths,
                                             GpgOperation op, bool ascii) {
  const auto where = SettingItems::kFolderBatchResults.Read(GetSettings()) == 1
                         ? Shell::FolderBatchOutput::kMirror
                         : Shell::FolderBatchOutput::kBeside;

  // Off the GUI thread: a folder of many thousands of files takes a while
  // to list.
  auto scan = SecureCreateSharedObject<Shell::FolderBatchScan>();
  auto listed = SecureCreateSharedObject<bool>(false);
  const QList<OperaWaitingCb> operas = {[=](const OperaWaitingHd& hd) {
    RunOperaAsync(
        [=](const DataObjectPtr&) -> GFOperaStatus {
          *scan = Shell::ScanSelectionForBatch(paths, op, ascii, where,
                                               kFolderBatchLimit);
          *listed = true;
          return 0;
        },
        [hd](GFOperaStatus, const DataObjectPtr&) { hd(); },
        u"ScanSelectionForBatch"_s);
  }};
  GpgOperaHelper::WaitForMultipleOperas(this, tr("Looking Through the Folders"),
                                        operas);
  // Another batch was running, and this one did not start.
  if (!*listed) return;

  if (scan->truncated) {
    const auto limit = QLocale().toString(kFolderBatchLimit);
    QMessageBox::critical(this, tr("Too Many Files"),
                          tr("The selection holds more than %1 files. Choose "
                             "fewer files or folders.")
                              .arg(limit));
    return;
  }
  if (!scan->no_output_root.isEmpty()) {
    QMessageBox::critical(this, tr("Error"),
                          tr("There is no folder beside \"%1\" to put the "
                             "results in.")
                              .arg(scan->no_output_root));
    return;
  }
  if (scan->items.isEmpty()) {
    QMessageBox::information(
        this, tr("Nothing to Do"),
        tr("The selection holds no file this operation takes."));
    return;
  }

  const auto replace = confirm_folder_batch_helper(*scan, op, where);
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
                             tr("Every file already has its result."));
    return;
  }

  // A mirrored output folder has its folders made first, and the ones that
  // stayed empty go again after. Results beside their files need none.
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
                                             GpgOperation op,
                                             Shell::FolderBatchOutput where)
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
      op == kVERIFY
          ? tr("%n signature(s) with their data files.", nullptr, count)
          : tr("%n file(s), %1.", nullptr, count).arg(size),
      &dialog);
  found->setWordWrap(true);
  layout->addWidget(found);

  const auto left_out = LeftOutParts(scan, op);
  if (!left_out.isEmpty()) {
    auto* skipped =
        new QLabel(tr("Left out: %1.").arg(left_out.join(u", "_s)), &dialog);
    skipped->setWordWrap(true);
    layout->addWidget(skipped);
  }

  QRadioButton* skip_existing = nullptr;
  if (op != kVERIFY) {
    QString text;
    if (where == Shell::FolderBatchOutput::kBeside ||
        scan.output_roots.isEmpty()) {
      text = tr("Each result is saved beside its original.");
    } else if (scan.output_roots.size() == 1) {
      text = tr("The results go to \"%1\".")
                 .arg(QDir::toNativeSeparators(scan.output_roots.front()));
    } else {
      constexpr qsizetype kShown = 5;
      QStringList names;
      for (const auto& root : scan.output_roots.mid(0, kShown)) {
        names.append(u"\"%1\""_s.arg(QDir::toNativeSeparators(root)));
      }
      const int more = static_cast<int>(scan.output_roots.size() - kShown);
      if (more > 0) names.append(tr("and %n more", nullptr, more));
      text = tr("The results go to a new folder beside each folder: %1.")
                 .arg(names.join(u", "_s));
    }
    if (where == Shell::FolderBatchOutput::kMirror &&
        ChosenFileCount(scan) > 0) {
      text +=
          u' ' + tr("Files chosen on their own get their results beside them.");
    }
    auto* where_label = new QLabel(
        text + u' ' + tr("The original files are not changed."), &dialog);
    where_label->setWordWrap(true);
    where_label->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(where_label);

    const int existing = static_cast<int>(
        std::count_if(scan.items.cbegin(), scan.items.cend(),
                      [](const auto& item) { return item.output_exists; }));
    if (existing > 0) {
      auto* box = new QGroupBox(
          tr("%n file(s) already have a result.", nullptr, existing), &dialog);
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
