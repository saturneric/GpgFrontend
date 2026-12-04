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

namespace {

/// One scan in progress: what it looks for and what it found so far.
class FolderScanner {
 public:
  FolderScanner(const QString& folder, GpgOperation op, bool ascii,
                qsizetype limit, const std::function<bool()>& cancelled)
      : op_(op), ascii_(ascii), limit_(limit), cancelled_(cancelled) {
    scan_.folder = Clean(folder);
    scan_.output_root = FolderBatchOutputRoot(scan_.folder, op);
    root_ = QDir(scan_.folder);
    output_root_ = QDir(scan_.output_root);
    if (op == kVERIFY) signed_folder_ = FolderBatchSignedFolderOf(scan_.folder);
  }

  auto Run() -> FolderBatchScan {
    if (op_ != kVERIFY && scan_.output_root.isEmpty()) return scan_;

    // Folder by folder, each in name order, its subfolders after its files:
    // the same folder lists the same.
    QStringList folders{scan_.folder};
    while (!folders.isEmpty()) {
      QStringList subfolders;
      if (!list_folder(QDir(folders.takeFirst()), &subfolders)) break;
      folders = subfolders + folders;
    }
    return scan_;
  }

 private:
  GpgOperation op_;
  bool ascii_;
  qsizetype limit_;
  const std::function<bool()>& cancelled_;
  FolderBatchScan scan_;
  QDir root_;
  QDir output_root_;
  QString signed_folder_;
  qsizetype seen_ = 0;

  /// Lists one folder's files; false once the scan is to stop.
  auto list_folder(const QDir& dir, QStringList* subfolders) -> bool {
    const auto relative = root_.relativeFilePath(dir.absolutePath());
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
        // An output folder inside what is worked on is never read back.
        if (scan_.output_root.isEmpty() ||
            Clean(info.absoluteFilePath()) != scan_.output_root) {
          subfolders->append(info.absoluteFilePath());
        }
        continue;
      }

      auto item = item_for(info, dir, relative);
      if (!item) {
        scan_.skipped_other++;
        continue;
      }
      if (scan_.items.size() >= limit_) {
        scan_.truncated = true;
        return false;
      }
      scan_.total_bytes += item->size;
      scan_.items.append(*item);
    }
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

  /// The item for a readable file, if the operation takes it.
  auto item_for(const QFileInfo& info, const QDir& dir,
                const QString& relative) const
      -> std::optional<FolderBatchItem> {
    FolderBatchItem item;
    item.input = info.absoluteFilePath();
    item.size = info.size();

    if (op_ == kVERIFY) {
      item.output = data_of(info, dir, relative);
      if (item.output.isEmpty()) return std::nullopt;
      return item;
    }

    if (!Takes(op_, info)) return std::nullopt;
    item.output = Clean(QDir(output_root_.absoluteFilePath(relative))
                            .absoluteFilePath(OutputName(info, op_, ascii_)));
    item.output_exists = QFileInfo::exists(item.output);
    return item;
  }

  /// The data file the signature @p info is of: beside it, or at the same
  /// place in the folder a "(signatures)" folder is of. Empty for none.
  [[nodiscard]] auto data_of(const QFileInfo& info, const QDir& dir,
                             const QString& relative) const -> QString {
    const auto match = MatchVerifyFile(info.fileName());
    if (match.role != VerifyFileRole::kSignature) return {};

    for (const auto& name : match.partner_names) {
      const auto beside = dir.absoluteFilePath(name);
      if (QFileInfo(beside).isFile()) return beside;
      if (signed_folder_.isEmpty()) continue;
      const auto there =
          Clean(QDir(QDir(signed_folder_).absoluteFilePath(relative))
                    .absoluteFilePath(name));
      if (QFileInfo(there).isFile()) return there;
    }
    return {};
  }
};

}  // namespace

auto ScanFolderForBatch(const QString& folder, GpgOperation op, bool ascii,
                        qsizetype limit, const std::function<bool()>& cancelled)
    -> FolderBatchScan {
  return FolderScanner(folder, op, ascii, limit, cancelled).Run();
}

}  // namespace GpgFrontend::Shell
