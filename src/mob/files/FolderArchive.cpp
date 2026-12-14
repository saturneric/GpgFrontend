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

#include "files/FolderArchive.h"

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QSet>

#include "core/function/ArchiveFileOperator.h"
#include "files/FileOperations.h"
#include "files/StagingArea.h"
#include "shell/rules/FileNameRules.h"

namespace GpgFrontend::Mobile {

namespace {

/// @p name as one archive path component.
auto SafeComponent(const QString& name) -> QString {
  QString safe;
  safe.reserve(name.size());
  for (const auto c : name) {
    if (IsHiddenNameCharacter(c)) continue;
    // A backslash is a separator to the extractor, as on Windows.
    safe.append(
        c == QLatin1Char('/') || c == QLatin1Char('\\') ? QLatin1Char('_') : c);
  }
  if (safe.isEmpty() || safe == QStringLiteral(".") ||
      safe == QStringLiteral("..")) {
    return QStringLiteral("_");
  }
  return safe;
}

auto Join(const QString& parent, const QString& name) -> QString {
  return parent.isEmpty() ? name : parent + QLatin1Char('/') + name;
}

/// How much of a file is copied at a time, and reported.
constexpr qint64 kChunk = 1024 * 1024;

/// Every entry an extracted archive may have, at most.
constexpr int kMaxExtractedEntries = 100000;

}  // namespace

auto ArchivePaths(const QList<FolderNode>& nodes)
    -> std::optional<QStringList> {
  QStringList paths;
  paths.reserve(nodes.size());
  QHash<QString, QString> folders;  // a folder's path -> its archive path
  QSet<QString> taken;              // archive paths, lower-cased
  auto policy = ArchiveExtractPolicy::Permissive();
  policy.max_depth = kMaxFolderTreeDepth + 1;
  for (const auto& node : nodes) {
    const auto cut = node.path.lastIndexOf(QLatin1Char('/'));
    const auto parent = cut < 0 ? QString() : node.path.left(cut);
    QString under;
    if (!parent.isEmpty()) {
      const auto found = folders.constFind(parent);
      // A folder always comes before what is in it.
      if (found == folders.constEnd()) return std::nullopt;
      under = *found;
    }
    const auto safe =
        SafeComponent(cut < 0 ? node.path : node.path.mid(cut + 1));
    auto path = Join(under, safe);
    for (int n = 2; taken.contains(path.toLower()); ++n) {
      path = Join(under, NumberedFileName(safe, n, node.folder));
    }
    QString normalised;
    if (ValidateArchiveEntryPath(path, policy, normalised) !=
            ArchiveEntryVerdict::kACCEPT ||
        normalised != path) {
      return std::nullopt;
    }
    taken.insert(path.toLower());
    if (node.folder) folders.insert(node.path, path);
    paths << path;
  }
  return paths;
}

auto FolderArchiveSuffix(FolderArchiveFormat format) -> QString {
  return format == FolderArchiveFormat::kTar ? QStringLiteral("tar")
                                             : QStringLiteral("zip");
}

auto FolderArchiveFormatNamed(const QString& name) -> FolderArchiveFormat {
  return name.compare(QLatin1String("tar"), Qt::CaseInsensitive) == 0
             ? FolderArchiveFormat::kTar
             : FolderArchiveFormat::kZip;
}

auto PackFolderTree(const FolderTree& tree, const QString& to,
                    FolderArchiveFormat format, qint64 limit,
                    const std::atomic_bool& stop,
                    const ArchiveProgress& progress) -> FolderPackResult {
  FolderPackResult result;
  const auto paths = ArchivePaths(tree.nodes);
  QFile out(to);
  if (!paths || tree.truncated ||
      !out.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
    result.too_large = tree.truncated;
    return result;
  }

  // Roughly what it comes to: the data, and a header block for each entry.
  qint64 total = 0;
  for (const auto& node : tree.nodes) total += node.size + 512;

  qsizetype next = 0;
  QString unreadable;
  const auto provide = [&](ArchiveMemberEntry& member) -> bool {
    if (stop.load() || next >= tree.nodes.size()) return false;
    const auto& node = tree.nodes.at(next);
    member.relative_path = paths->at(next);
    ++next;
    if (node.folder) {
      member.directory = true;
      return true;
    }
    // One that cannot be read fails the archive: left out, the archive
    // would hold less than the folder and say nothing of it.
    const auto source = LocalOrContent(node.url);
    if (QFile probe(source); !probe.open(QIODevice::ReadOnly)) {
      unreadable = node.path;
      return false;
    }
    member.source_file = source;
    return true;
  };

  qint64 written = 0;
  qint64 reported = 0;
  bool kept = true;
  const auto keep = [&](const char* data, qint64 size) -> bool {
    if (stop.load()) return false;
    written += size;
    if (written > limit) {
      result.too_large = true;
      return false;
    }
    if (out.write(data, size) != size) {
      kept = false;
      return false;
    }
    if (progress && written - reported >= kChunk) {
      reported = written;
      progress(written, std::max(total, written));
    }
    return true;
  };

  const auto zip = format == FolderArchiveFormat::kZip;
  const auto status = ArchiveFileOperator::NewArchiveFromMembersToSink(
      provide, keep,
      zip ? ArchiveCompression::kDEFLATE : ArchiveCompression::kNONE,
      zip ? ArchiveFormat::kZIP : ArchiveFormat::kPAX_RESTRICTED);
  result.cancelled = stop.load();
  result.unreadable = unreadable;
  result.ok = status == 0 && kept && !result.cancelled &&
              unreadable.isEmpty() && !result.too_large &&
              next == tree.nodes.size() && out.flush();
  out.close();
  if (!result.ok) QFile::remove(to);
  return result;
}

auto LooksLikeTarArchive(const QString& path) -> bool {
  QFile file(path);
  if (!file.open(QIODevice::ReadOnly)) return false;
  const auto header = file.read(512);
  if (header.size() < 512) return false;
  // A block of zeros ends an archive: one that starts with it holds nothing.
  if (header.count('\0') == header.size()) return false;
  // The checksum: every byte of the header, its own field read as spaces.
  const auto field = header.mid(148, 8);
  bool parsed = false;
  const auto stored = QString::fromLatin1(field)
                          .remove(QLatin1Char('\0'))
                          .trimmed()
                          .toLongLong(&parsed, 8);
  if (!parsed) return false;
  qint64 sum_unsigned = 0;
  qint64 sum_signed = 0;
  for (int i = 0; i < 512; ++i) {
    const auto byte = (i >= 148 && i < 156) ? ' ' : header.at(i);
    sum_unsigned += static_cast<unsigned char>(byte);
    sum_signed += static_cast<signed char>(byte);
  }
  return stored == sum_unsigned || stored == sum_signed;
}

auto LooksLikeZipArchive(const QString& path) -> bool {
  QFile file(path);
  if (!file.open(QIODevice::ReadOnly)) return false;
  const auto head = file.read(4);
  // A local file header starts every zip with an entry; an empty one is its
  // end of central directory record alone.
  return head == QByteArrayLiteral("PK\x03\x04") ||
         head == QByteArrayLiteral("PK\x05\x06");
}

auto LooksLikeFolderArchive(const QString& path) -> bool {
  return LooksLikeZipArchive(path) || LooksLikeTarArchive(path);
}

auto DescribeArchiveRefusal(ArchiveRefusal refusal) -> QString {
  switch (refusal) {
    case ArchiveRefusal::kTOO_LARGE:
      return QCoreApplication::translate(
          "FolderArchive", "It unpacks to more than the app can take at once.");
    case ArchiveRefusal::kTOO_MANY:
      return QCoreApplication::translate(
          "FolderArchive",
          "It holds more files than the app can take at once.");
    case ArchiveRefusal::kBAD_NAME:
      return QCoreApplication::translate(
          "FolderArchive", "A name in it cannot be used for a file here.");
    case ArchiveRefusal::kNAME_TWICE:
      return QCoreApplication::translate(
          "FolderArchive", "It holds two files of the same name.");
    case ArchiveRefusal::kLINK:
      return QCoreApplication::translate(
          "FolderArchive", "The archive holds a link, which is not extracted.");
    case ArchiveRefusal::kUNSUPPORTED:
      return QCoreApplication::translate(
          "FolderArchive", "It holds something other than files and folders.");
    case ArchiveRefusal::kNOT_WRITTEN:
      return QCoreApplication::translate(
          "FolderArchive",
          "It could not be unpacked here. There may not be enough room.");
    default:
      return QCoreApplication::translate(
          "FolderArchive", "It is not an archive that can be read.");
  }
}

auto ExtractArchiveToFolder(const QString& archive, const QUrl& destination,
                            const QString& name, const QString& staging_dir,
                            qint64 limit, const std::atomic_bool& stop,
                            const ArchiveProgress& progress)
    -> FolderExtractResult {
  FolderExtractResult result;
  const auto clean = [&staging_dir]() {
    QDir(staging_dir).removeRecursively();
  };

  // First into a directory of our own, every entry checked: nothing that
  // leaves it, no links or devices, no name twice.
  auto policy = ArchiveExtractPolicy::Strict(limit, kMaxExtractedEntries);
  policy.allow_symlinks = false;
  policy.allow_hardlinks = false;
  policy.reject_duplicate_paths = true;
  policy.reject_case_colliding_paths = true;
  policy.max_depth = kMaxFolderTreeDepth + 1;
  policy.max_path_length = 4096;
  // Unpacked, then copied over: each pass moves the archive's bytes once, so
  // each is half of the way. What the unpacking comes to is known only once
  // it is out: the archive's own size stands in (a ZIP's is less, and its
  // half is full before it is done).
  const auto estimate = std::max<qint64>(QFileInfo(archive).size(), 1);
  // Stopped while it is unpacked, not only once it is out: up to the limit,
  // which takes a while.
  policy.keep_going = [&stop, &progress, estimate,
                       reported = qint64{0}](qint64 written) mutable {
    if (progress && written - reported >= kChunk) {
      reported = written;
      progress(std::min(written, estimate), 2 * estimate);
    }
    return !stop.load();
  };
  QString refused;
  auto refusal = ArchiveRefusal::kNONE;
  if (ArchiveFileOperator::ExtractArchiveFromFileSync(
          archive, staging_dir, policy, {}, {}, &refused, &refusal) != 0) {
    clean();
    if (stop.load()) {
      result.cancelled = true;
      return result;
    }
    // The core's words are for the log: written in English for diagnosis,
    // about packages. Said here in the app's own.
    if (!refused.isEmpty()) {
      qWarning() << "the archive was refused:" << refused;
    }
    result.reason = DescribeArchiveRefusal(refusal);
    return result;
  }
  if (stop.load()) {
    clean();
    result.cancelled = true;
    return result;
  }
  if (progress) progress(1, 2);

  // What it holds, a folder before what is in it.
  struct Item {
    QString path;
    bool folder;
    qint64 size;
  };
  QList<Item> items;
  qint64 total = 0;
  const QDir root(staging_dir);
  QDirIterator walk(
      staging_dir,
      QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System,
      QDirIterator::Subdirectories);
  while (walk.hasNext()) {
    const auto info = walk.nextFileInfo();
    if (info.isSymLink()) {
      clean();
      result.reason = QCoreApplication::translate(
          "FolderArchive", "The archive holds a link, which is not extracted.");
      return result;
    }
    items.append({root.relativeFilePath(info.absoluteFilePath()), info.isDir(),
                  info.isDir() ? 0 : info.size()});
    total += items.last().size;
  }
  std::sort(items.begin(), items.end(),
            [](const Item& a, const Item& b) { return a.path < b.path; });

  const auto made = CreateFolderChild(destination, name);
  if (made.isEmpty()) {
    clean();
    result.reason = QCoreApplication::translate(
        "FolderArchive", "No folder could be made there.");
    return result;
  }
  const auto undo = [&](const QString& reason) {
    DeleteFolderDocument(made);
    clean();
    result.reason = reason;
    return result;
  };

  QHash<QString, QUrl> folders;
  qint64 copied = 0;
  qint64 reported = 0;
  QByteArray chunk;
  for (const auto& item : items) {
    if (stop.load()) {
      result.cancelled = true;
      return undo({});
    }
    const auto cut = item.path.lastIndexOf(QLatin1Char('/'));
    const auto parent =
        cut < 0 ? made : folders.value(item.path.left(cut), QUrl());
    const auto leaf = cut < 0 ? item.path : item.path.mid(cut + 1);
    if (parent.isEmpty()) {
      return undo(QCoreApplication::translate(
          "FolderArchive", "A folder could not be made there."));
    }
    if (item.folder) {
      const auto folder = CreateFolderChild(parent, leaf);
      if (folder.isEmpty()) {
        return undo(QCoreApplication::translate(
            "FolderArchive", "A folder could not be made there."));
      }
      folders.insert(item.path, folder);
      continue;
    }
    const auto document = CreateFolderDocument(
        parent, leaf, QStringLiteral("application/octet-stream"));
    QFile in(root.filePath(item.path));
    QFile out(LocalOrContent(document));
    if (document.isEmpty() || !in.open(QIODevice::ReadOnly) ||
        !out.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
      return undo(QCoreApplication::translate(
          "FolderArchive", "A file could not be written there."));
    }
    while (!in.atEnd()) {
      if (stop.load()) {
        result.cancelled = true;
        out.close();
        return undo({});
      }
      chunk = in.read(kChunk);
      if (chunk.isEmpty() && in.error() != QFileDevice::NoError) {
        return undo(QCoreApplication::translate(
            "FolderArchive", "A file could not be written there."));
      }
      if (out.write(chunk) != chunk.size()) {
        return undo(QCoreApplication::translate(
            "FolderArchive", "A file could not be written there."));
      }
      copied += chunk.size();
      if (progress && copied - reported >= kChunk) {
        reported = copied;
        progress(total + copied, 2 * total);
      }
    }
    // A document provider may tell of a failed write only as it closes: a
    // file cut short is not counted as extracted.
    out.close();
    if (out.error() != QFileDevice::NoError) {
      return undo(QCoreApplication::translate(
          "FolderArchive", "A file could not be written there."));
    }
    ++result.files;
  }

  clean();
  result.ok = true;
  result.folder_name = DisplayName(made);
  return result;
}

}  // namespace GpgFrontend::Mobile
