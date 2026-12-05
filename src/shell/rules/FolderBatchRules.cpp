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

#include "FolderBatchRules.h"

#include <array>
#include <optional>

#include "shell/rules/FileNameRules.h"
#include "shell/rules/FileOperationRules.h"

namespace GpgFrontend::Shell {

namespace {

// Not translated: a "(signatures)" folder is found again by its name, in
// whatever language it was made.
constexpr auto kEncrypted = QStringView(u"encrypted");
constexpr auto kDecrypted = QStringView(u"decrypted");
constexpr auto kSignatures = QStringView(u"signatures");

auto MirrorKind(GpgOperation op) -> QStringView {
  switch (op) {
    case kENCRYPT:
    case kENCRYPT_SIGN:
    case kSYMMETRIC_ENCRYPT:
      return kEncrypted;
    case kDECRYPT:
    case kDECRYPT_VERIFY:
      return kDecrypted;
    case kSIGN:
      return kSignatures;
    default:
      return {};
  }
}

auto MirrorSuffix(QStringView kind) -> QString {
  return u" ("_s + kind.toString() + u")"_s;
}

/// @p name without a mirror suffix it ends in.
auto WithoutMirrorSuffix(const QString& name) -> QString {
  for (const auto kind : std::array{kEncrypted, kDecrypted, kSignatures}) {
    const auto suffix = MirrorSuffix(kind);
    if (name.size() > suffix.size() && name.endsWith(suffix)) {
      return name.chopped(suffix.size());
    }
  }
  return name;
}

auto Clean(const QString& path) -> QString {
  return QDir::cleanPath(QFileInfo(path).absoluteFilePath());
}

/// The output's file name for @p info, as the same operation on it alone
/// names it.
auto OutputName(const QFileInfo& info, GpgOperation op, bool ascii) -> QString {
  const bool archive =
      (op == kDECRYPT || op == kDECRYPT_VERIFY) && IsOpenPGPArchiveFile(info);
  const auto path =
      archive ? SetExtensionOfOutputFileForArchive(info.filePath(), op, ascii)
              : SetExtensionOfOutputFile(info.filePath(), op, ascii);
  return QFileInfo(path).fileName();
}

/// Whether @p op takes the file @p info.
auto Takes(GpgOperation op, const QFileInfo& info) -> bool {
  switch (op) {
    case kENCRYPT:
    case kENCRYPT_SIGN:
    case kSYMMETRIC_ENCRYPT:
    case kSIGN:
      return !IsOpenPGPRelatedFile(info);
    case kDECRYPT:
    case kDECRYPT_VERIFY:
      // An .asc beside its data file is that file's signature.
      return IsOpenPGPMessageFile(info) &&
             MatchVerifyFileAt(info).role != VerifyFileRole::kSignature;
    default:
      return false;
  }
}

}  // namespace

auto FolderBatchOutputRoot(const QString& folder, GpgOperation op) -> QString {
  const auto kind = MirrorKind(op);
  if (kind.isEmpty()) return {};

  const QFileInfo info(Clean(folder));
  if (info.isRoot() || info.fileName().isEmpty()) return {};

  const auto parent = info.absoluteDir();
  auto root = Clean(parent.absoluteFilePath(
      WithoutMirrorSuffix(info.fileName()) + MirrorSuffix(kind)));
  // Encrypting "Photos (encrypted)" again must not write into itself.
  if (root == info.absoluteFilePath()) {
    root = Clean(parent.absoluteFilePath(info.fileName() + MirrorSuffix(kind)));
  }
  return root;
}

auto FolderBatchSignedFolderOf(const QString& folder) -> QString {
  const QFileInfo info(Clean(folder));
  const auto suffix = MirrorSuffix(kSignatures);
  const auto name = info.fileName();
  if (name.size() <= suffix.size() || !name.endsWith(suffix)) return {};

  const auto signed_folder =
      Clean(info.absoluteDir().absoluteFilePath(name.chopped(suffix.size())));
  return QFileInfo(signed_folder).isDir() ? signed_folder : QString();
}

auto FolderBatchOperationAllowed(FileOperation op,
                                 const QList<FileOperand>& operands) -> bool {
  if (operands.isEmpty()) return false;

  QList<FileOperand> others;
  for (const auto& operand : operands) {
    if (!operand.is_dir) others.append(operand);
  }
  return others.isEmpty() || FileOperationAllowed(op, others);
}

namespace {

/// One selection's scan in progress: what it looks for and what it found so
/// far.
class SelectionScanner {
 public:
  SelectionScanner(GpgOperation op, bool ascii, FolderBatchOutput where,
                   qsizetype limit, const std::function<bool()>& cancelled)
      : op_(op),
        ascii_(ascii),
        where_(where),
        limit_(limit),
        cancelled_(cancelled) {}

  auto Run(const QStringList& paths) -> FolderBatchScan {
    for (const auto& path : paths) {
      const QFileInfo info(Clean(path));
      if (!(info.isDir() ? scan_folder(info.absoluteFilePath())
                         : add_chosen_file(info))) {
        break;
      }
    }
    return scan_;
  }

 private:
  /// The folder chosen that a file found inside it belongs to.
  struct Root {
    QDir dir;
    QString output_root;    ///< in kMirror; empty for results beside
    QString signed_folder;  ///< for verifying in a "(signatures)" folder
  };

  GpgOperation op_;
  bool ascii_;
  FolderBatchOutput where_;
  qsizetype limit_;
  const std::function<bool()>& cancelled_;
  FolderBatchScan scan_;
  QSet<QString> inputs_;
  qsizetype seen_ = 0;

  /// Lists a chosen folder and its subfolders; false once the scan is to
  /// stop.
  auto scan_folder(const QString& folder) -> bool {
    Root root;
    root.dir = QDir(folder);
    if (where_ == FolderBatchOutput::kMirror && op_ != kVERIFY) {
      root.output_root = FolderBatchOutputRoot(folder, op_);
      if (root.output_root.isEmpty()) {
        scan_.no_output_root = folder;
        return false;
      }
      scan_.output_roots.append(root.output_root);
    }
    if (op_ == kVERIFY) root.signed_folder = FolderBatchSignedFolderOf(folder);
    scan_.folders.append(folder);

    // Folder by folder, each in name order, its subfolders after its files:
    // the same folder lists the same.
    QStringList folders{folder};
    while (!folders.isEmpty()) {
      QStringList subfolders;
      if (!list_folder(root, QDir(folders.takeFirst()), &subfolders)) {
        return false;
      }
      folders = subfolders + folders;
    }
    return true;
  }

  /// Lists one folder's files; false once the scan is to stop.
  auto list_folder(const Root& root, const QDir& dir, QStringList* subfolders)
      -> bool {
    const auto relative = root.dir.relativeFilePath(dir.absolutePath());
    const auto entries = dir.entryInfoList(
        QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot,
        QDir::Name | QDir::DirsLast);

    for (const auto& info : entries) {
      if (cancelled_ && (++seen_ % 256) == 0 && cancelled_()) {
        scan_.cancelled = true;
        return false;
      }
      if (skipped(info)) continue;
      if (info.isDir()) {
        subfolders->append(info.absoluteFilePath());
        continue;
      }
      if (!add(item_for(info, dir, relative, root))) return false;
    }
    return true;
  }

  /// A file chosen itself: taken as it is, its result beside it.
  auto add_chosen_file(const QFileInfo& info) -> bool {
    if (!info.isFile()) {
      scan_.skipped_other++;
      return true;
    }
    if (!info.isReadable()) {
      scan_.skipped_unreadable++;
      return true;
    }
    Root beside;
    beside.dir = info.absoluteDir();
    if (op_ == kVERIFY) {
      beside.signed_folder = FolderBatchSignedFolderOf(info.absolutePath());
    }
    return add(item_for(info, info.absoluteDir(), u"."_s, beside));
  }

  /// Lists @p item unless it is none or listed already; false at the limit.
  auto add(const std::optional<FolderBatchItem>& item) -> bool {
    if (!item) {
      scan_.skipped_other++;
      return true;
    }
    if (inputs_.contains(item->input)) return true;
    if (scan_.items.size() >= limit_) {
      scan_.truncated = true;
      return false;
    }
    inputs_.insert(item->input);
    scan_.total_bytes += item->size;
    scan_.items.append(*item);
    return true;
  }

  /// Counts and passes over what is never listed nor entered.
  auto skipped(const QFileInfo& info) -> bool {
    if (info.isSymLink()) {
      scan_.skipped_links++;
      return true;
    }
    if (info.isHidden() || info.fileName().startsWith(u'.')) {
      scan_.skipped_hidden++;
      return true;
    }
    if (info.isDir()) return false;
    if (!info.isFile()) {
      scan_.skipped_other++;
      return true;
    }
    if (!info.isReadable()) {
      scan_.skipped_unreadable++;
      return true;
    }
    return false;
  }

  /// The item for a readable file in @p dir, at @p relative under @p root,
  /// if the operation takes it.
  auto item_for(const QFileInfo& info, const QDir& dir, const QString& relative,
                const Root& root) const -> std::optional<FolderBatchItem> {
    FolderBatchItem item;
    item.input = Clean(info.absoluteFilePath());
    item.size = info.size();

    if (op_ == kVERIFY) {
      item.output = data_of(info, dir, relative, root);
      if (item.output.isEmpty()) return std::nullopt;
      return item;
    }

    if (!Takes(op_, info)) return std::nullopt;
    const auto name = OutputName(info, op_, ascii_);
    item.output =
        root.output_root.isEmpty()
            ? Clean(dir.absoluteFilePath(name))
            : Clean(QDir(QDir(root.output_root).absoluteFilePath(relative))
                        .absoluteFilePath(name));
    item.output_exists = QFileInfo::exists(item.output);
    return item;
  }

  /// The data file the signature @p info is of: beside it, or at the same
  /// place in the folder a "(signatures)" folder is of. Empty for none.
  [[nodiscard]] static auto data_of(const QFileInfo& info, const QDir& dir,
                                    const QString& relative, const Root& root)
      -> QString {
    const auto match = MatchVerifyFile(info.fileName());
    if (match.role != VerifyFileRole::kSignature) return {};

    for (const auto& name : match.partner_names) {
      const auto beside = dir.absoluteFilePath(name);
      if (QFileInfo(beside).isFile()) return Clean(beside);
      if (root.signed_folder.isEmpty()) continue;
      const auto there =
          Clean(QDir(QDir(root.signed_folder).absoluteFilePath(relative))
                    .absoluteFilePath(name));
      if (QFileInfo(there).isFile()) return there;
    }
    return {};
  }
};

}  // namespace

auto ScanSelectionForBatch(const QStringList& paths, GpgOperation op,
                           bool ascii, FolderBatchOutput where, qsizetype limit,
                           const std::function<bool()>& cancelled)
    -> FolderBatchScan {
  return SelectionScanner(op, ascii, where, limit, cancelled).Run(paths);
}

}  // namespace GpgFrontend::Shell
