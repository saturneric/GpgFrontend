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

#include "ui/function/FileSystemItemRules.h"

#include <QCborArray>
#include <QCborMap>
#include <QCborValue>
#include <QDir>
#include <QFile>
#include <QFileInfo>

#include "core/utils/FilesystemUtils.h"
#include "plat/common/PlatformFs.h"
#include "shell/rules/FileNameRules.h"

namespace GpgFrontend::UI {

namespace {

auto HasPathSeparator(const QString& text) -> bool {
  return text.contains("/") || text.contains("\\");
}

/**
 * @brief A path made absolute and cleaned, which brings its separators to "/".
 *
 * The comparisons below are plain string comparisons, so the two sides have to
 * agree on how a path is spelled before they meet.
 */
auto NormalizedAbsolutePath(const QString& path) -> QString {
  auto normalized = QDir::cleanPath(QFileInfo(path).absoluteFilePath());

  return normalized;
}

/// Whether @p target is @p source, or under it when @p source_is_dir.
auto IsSameOrUnder(const QString& source, const QString& target,
                   bool source_is_dir) -> bool {
  if (source == target) return true;
  return source_is_dir && IsPathUnderDirectory(target, source);
}

}  // namespace

auto IsOSReservedName(const QString& name) -> bool {
  // The core's rule, which the key database names follow too: "NUL.tar.gz"
  // and "Con " are devices on Windows just as much as "NUL" is.
  return IsOSReservedFileName(name);
}

auto ValidateFileSystemItemName(const QString& name,
                                const QString& original_name,
                                bool target_exists,
                                bool enforce_os_reserved_names)
    -> FileSystemItemNameStatus {
  if (name.trimmed().isEmpty()) return FileSystemItemNameStatus::kEMPTY;

  if (name == "." || name == "..") return FileSystemItemNameStatus::kDOT_NAME;

  if (HasPathSeparator(name)) {
    return FileSystemItemNameStatus::kPATH_SEPARATOR;
  }

  if (enforce_os_reserved_names && IsOSReservedName(name)) {
    return FileSystemItemNameStatus::kOS_RESERVED;
  }

  if (enforce_os_reserved_names && HasWindowsForbiddenFileNameCharacter(name)) {
    return FileSystemItemNameStatus::kOS_FORBIDDEN;
  }

  // before the existence check, deliberately: in a rename the original name is
  // taken by the very item being renamed.
  if (!original_name.isEmpty() && name == original_name) {
    return FileSystemItemNameStatus::kUNCHANGED;
  }

  if (target_exists) return FileSystemItemNameStatus::kALREADY_EXISTS;

  return FileSystemItemNameStatus::kOK;
}

auto IsMoveIntoItselfOrChild(const QString& source_path,
                             const QString& target_dir, bool source_is_dir)
    -> bool {
  // "Docs" and "docs/old" are one folder where the volume ignores case. A
  // case-sensitive volume on such a system only refuses a rare move that
  // would have been safe, which beats copying a folder into itself.
  return IsMoveIntoItselfOrChild(source_path, target_dir, source_is_dir,
                                 Platform::FileNameCaseSensitivity());
}

auto IsMoveIntoItselfOrChild(const QString& source_path,
                             const QString& target_dir, bool source_is_dir,
                             Qt::CaseSensitivity cs) -> bool {
  // Folded to one case first where the volume does not tell case apart; the
  // paths are only compared, never opened.
  const auto fold = [cs](const QString& path) {
    return cs == Qt::CaseInsensitive ? path.toCaseFolded() : path;
  };

  if (IsSameOrUnder(fold(NormalizedAbsolutePath(source_path)),
                    fold(NormalizedAbsolutePath(target_dir)), source_is_dir)) {
    return true;
  }

  // Through links as well: a folder dropped on a link that points inside it
  // was copied into itself again and again.
  const auto source = QFileInfo(source_path).canonicalFilePath();
  const auto target = QFileInfo(target_dir).canonicalFilePath();
  if (source.isEmpty() || target.isEmpty()) return false;
  return IsSameOrUnder(fold(source), fold(target), source_is_dir);
}

auto IsSameDirectoryOperation(const QStringList& source_paths,
                              const QString& target_dir) -> bool {
  const auto clean_target_dir = NormalizedAbsolutePath(target_dir);

  for (const auto& source_path : source_paths) {
    auto source_dir =
        QDir::cleanPath(QFileInfo(source_path).absoluteDir().absolutePath());

    if (source_dir != clean_target_dir) return false;
  }

  return true;
}

namespace {
/// How deep a copied folder may nest. Far beyond any real tree; what it stops
/// is a folder that contains itself through some path not seen here.
constexpr int kMaxCopyDepth = 128;

}  // namespace

auto CopyIntoDirectory(const QString& source, const QString& target_dir,
                       QStringList& errors, int depth,
                       const std::atomic_bool* stop) -> bool {
  // Stopped by the person: what is left is not copied, and that is not an
  // error of each item.
  if (stop != nullptr && stop->load()) return false;

  const QFileInfo info(source);
  const auto name = info.fileName();
  const auto target = QDir(target_dir).absoluteFilePath(name);

  if (info.isSymLink()) {
    errors.append(
        QCoreApplication::translate("GpgFrontend::UI::FileTreeView",
                                    "\"%1\" is a link and was not copied.")
            .arg(name));
    return false;
  }
  if (depth > kMaxCopyDepth) {
    errors.append(QCoreApplication::translate("GpgFrontend::UI::FileTreeView",
                                              "\"%1\" is nested too deeply.")
                      .arg(name));
    return false;
  }
  if (QFileInfo::exists(target) || QFileInfo(target).isSymLink()) {
    errors.append(QCoreApplication::translate(
                      "GpgFrontend::UI::FileTreeView",
                      "\"%1\" already exists in the target folder.")
                      .arg(name));
    return false;
  }

  if (info.isFile()) {
    if (QFile::copy(info.absoluteFilePath(), target)) return true;
    errors.append(QCoreApplication::translate("GpgFrontend::UI::FileTreeView",
                                              "Unable to copy \"%1\".")
                      .arg(name));
    return false;
  }

  if (!info.isDir()) {
    errors.append(
        QCoreApplication::translate("GpgFrontend::UI::FileTreeView",
                                    "\"%1\" is not a regular file or folder.")
            .arg(name));
    return false;
  }

  if (!QDir(target_dir).mkdir(name)) {
    errors.append(
        QCoreApplication::translate("GpgFrontend::UI::FileTreeView",
                                    "Unable to create the folder \"%1\".")
            .arg(name));
    return false;
  }

  bool all_ok = true;
  const auto entries =
      QDir(info.absoluteFilePath())
          .entryInfoList(QDir::NoDotAndDotDot | QDir::AllEntries |
                             QDir::Hidden | QDir::System,
                         QDir::DirsFirst | QDir::Name);
  for (const auto& entry : entries) {
    all_ok &= CopyIntoDirectory(entry.absoluteFilePath(), target, errors,
                                depth + 1, stop);
  }
  return all_ok;
}

auto DecodeNamedFiles(const QByteArray& payload) -> QList<NamedFile> {
  QList<NamedFile> files;
  const auto value = QCborValue::fromCbor(payload);
  if (!value.isArray()) return files;
  for (const auto& entry : value.toArray()) {
    if (!entry.isMap()) continue;
    const auto map = entry.toMap();
    const auto name = map.value(QStringLiteral("name"));
    const auto data = map.value(QStringLiteral("data"));
    if (!name.isString() || !data.isByteArray()) continue;
    files.append({name.toString(), data.toByteArray()});
  }
  return files;
}

auto SanitizedFileName(const QString& name) -> QString {
  static const QString kForbidden = QStringLiteral("/\\:*?\"<>|");
  QString out;
  out.reserve(name.size());
  for (const auto c : name) {
    out.append(c.unicode() < 0x20 || c.unicode() == 0x7f ||
                       kForbidden.contains(c)
                   ? QChar(u'_')
                   : c);
  }
  out = out.trimmed();
  while (out.endsWith(u'.') || out.endsWith(u' ')) out.chop(1);
  if (out.isEmpty() || out == QStringLiteral(".") ||
      out == QStringLiteral("..")) {
    return QStringLiteral("untitled");
  }
  if (IsOSReservedName(out)) out.prepend(u'_');
  return out;
}

auto FreeFileName(const QString& dir, const QString& name) -> QString {
  const QDir target(dir);
  if (!QFileInfo::exists(target.filePath(name))) return name;
  for (int n = 2; n < 10000; ++n) {
    const auto candidate = NumberedFileName(name, n);
    if (!QFileInfo::exists(target.filePath(candidate))) return candidate;
  }
  return {};
}

auto WriteNamedFile(const NamedFile& file, const QString& target_dir,
                    QStringList& errors) -> QString {
  const auto wanted = SanitizedFileName(file.name);
  const auto unable = [&errors](const QString& name) {
    errors.append(QCoreApplication::translate("GpgFrontend::UI::FileTreeView",
                                              "Unable to write \"%1\".")
                      .arg(name));
  };
  // Created only where nothing is: a file that appears between looking for
  // a free name and writing is never replaced; the next free name is taken.
  for (int attempt = 0; attempt < 8; ++attempt) {
    const auto name = FreeFileName(target_dir, wanted);
    if (name.isEmpty()) break;
    const auto path = QDir(target_dir).absoluteFilePath(name);
    QFile out(path);
    if (!out.open(QIODevice::WriteOnly | QIODevice::NewOnly)) {
      if (QFileInfo::exists(path)) continue;
      unable(name);
      return {};
    }
    if (out.write(file.data) != file.data.size() || !out.flush()) {
      out.remove();
      unable(name);
      return {};
    }
    out.close();
    return path;
  }
  errors.append(
      QCoreApplication::translate("GpgFrontend::UI::FileTreeView",
                                  "\"%1\" already exists in the target folder.")
          .arg(wanted));
  return {};
}

}  // namespace GpgFrontend::UI
