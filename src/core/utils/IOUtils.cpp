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

#include "IOUtils.h"

#include <atomic>

#include "core/utils/FilesystemUtils.h"
#include "plat/common/PlatformFs.h"

namespace {

struct FileDigests {
  QByteArray md5;
  QByteArray sha1;
  QByteArray sha256;
};

/// MD5, SHA-1 and SHA-256 of the file at @p file_path, read once; nullopt
/// when it cannot be opened or a read fails (a digest of what was read so
/// far would look valid and be wrong).
/// Nothing when the file cannot be read whole, or when @p stop was set before
/// it was.
auto GetFileDigestsQt(const QString& file_path, const std::atomic_bool* stop)
    -> std::optional<FileDigests> {
  QFile file(file_path);
  if (!file.open(QIODevice::ReadOnly)) return std::nullopt;

  QCryptographicHash md5(QCryptographicHash::Md5);
  QCryptographicHash sha1(QCryptographicHash::Sha1);
  QCryptographicHash sha256(QCryptographicHash::Sha256);

  GpgFrontend::GFBuffer buffer(GpgFrontend::kSecBufferSize);
  const auto buffer_size = static_cast<qint64>(buffer.Size());

  while (!file.atEnd()) {
    // Checked between reads: a multi-gigabyte image is a long wait.
    if (stop != nullptr && stop->load()) return std::nullopt;
    const auto n = file.read(buffer.Data(), buffer_size);
    if (n < 0) return std::nullopt;
    if (n == 0) break;

    const auto chunk = QByteArrayView(buffer.Data(), n);
    md5.addData(chunk);
    sha1.addData(chunk);
    sha256.addData(chunk);
  }
  if (file.error() != QFileDevice::NoError) return std::nullopt;

  return FileDigests{md5.result(), sha1.result(), sha256.result()};
}

// Prefix of the work directories staged outputs are written into. Each one is
// created fresh, private and with an unpredictable suffix, so two GpgFrontend
// instances never share one and nobody can create one in advance.
auto SafeOutputWorkDirPrefix() -> QString { return u".gpgfrontend.tmp."_s; }

// An unpredictable suffix for staging names that cannot live in a private
// work directory.
auto UnpredictableSuffix() -> QString {
  return QUuid::createUuid().toString(QUuid::Id128);
}

// Whether an entry is a link of any kind: a symbolic link, a Windows shortcut
// or a junction. Nothing that walks a tree here ever goes through one, or
// changes a mode through one -- both would act on whatever it points at.
auto IsLinkEntry(const QFileInfo& info) -> bool {
  return info.isSymLink() || info.isJunction();
}

// The entries of one directory, hidden and system ones included. A broken
// link is only listed with QDir::System.
auto DirectoryEntries(const QString& dir) -> QFileInfoList {
  return QDir(dir).entryInfoList(QDir::AllEntries | QDir::Hidden |
                                 QDir::System | QDir::NoDotAndDotDot);
}

void AddOwnerRwx(const QString& dir) {
  QFile::setPermissions(dir, QFile::permissions(dir) | QFileDevice::ReadOwner |
                                 QFileDevice::WriteOwner |
                                 QFileDevice::ExeOwner);
}

// Remove a link itself. A directory link on Windows (a junction, or a
// directory symlink) is only removed as a directory; elsewhere rmdir() on a
// link fails without following it.
auto RemoveLinkEntry(const QString& path) -> bool {
  if (QFile::remove(path)) return true;
  return QDir().rmdir(path);
}

void RemoveTreeInto(const QString& dir, QStringList& failed) {
  AddOwnerRwx(dir);

  for (const auto& entry : DirectoryEntries(dir)) {
    const auto path = entry.absoluteFilePath();

    if (IsLinkEntry(entry)) {
      if (!RemoveLinkEntry(path)) failed.append(path);
      continue;
    }

    if (entry.isDir()) {
      RemoveTreeInto(path, failed);
      continue;
    }

    if (QFile::remove(path)) continue;
    // Windows refuses to delete a read-only file. Not a link, so the mode
    // change lands on the file itself.
    QFile::setPermissions(path,
                          QFile::permissions(path) | QFileDevice::WriteOwner);
    if (!QFile::remove(path)) failed.append(path);
  }

  if (!QDir().rmdir(dir)) failed.append(dir);
}

// Remove a staged output, file or directory, with everything in it. A tree
// with read-only directories in it (an extracted archive can carry them) is
// made writable first rather than left behind with plaintext inside.
//
// Not QDir::removeRecursively(): when it cannot remove an entry it retries
// after a setPermissions() on it, and on a link that changes the mode of
// whatever the link points at, outside the tree.
auto RemoveStagedPath(const QString& path) -> bool {
  const QFileInfo info(path);
  if (info.isDir() && !IsLinkEntry(info)) {
    QStringList failed;
    RemoveTreeInto(info.absoluteFilePath(), failed);
    return failed.isEmpty();
  }
  return !info.exists() && !IsLinkEntry(info) ? true : RemoveLinkEntry(path);
}

}  // namespace

namespace GpgFrontend {

auto ReadFile(const QString& file_name, QByteArray& data) -> bool {
  data.clear();
  QFile file(file_name);
  if (!file.open(QIODevice::ReadOnly)) {
    LOG_W() << "failed to open file: " << file_name;
    return false;
  }
  data = file.readAll();
  // readAll() reports a failed read only through error(): half a file is not
  // the file.
  if (file.error() != QFileDevice::NoError) {
    LOG_W() << "failed to read file:" << file_name << file.errorString();
    data.clear();
    return false;
  }
  file.close();
  return true;
}

auto WriteFile(const QString& file_name, const QByteArray& data) -> bool {
  // Written beside the target and renamed over it on commit: a failed or
  // short write (a full disk) leaves the old file as it was, not truncated.
  QSaveFile file(file_name);
  if (!file.open(QIODevice::WriteOnly)) {
    LOG_W() << "failed to open file for writing: " << file_name;
    return false;
  }
  if (file.write(data) != data.size()) {
    LOG_W() << "failed to write the whole file:" << file_name;
    file.cancelWriting();
    return false;
  }
  if (!file.commit()) {
    LOG_W() << "failed to write the whole file:" << file_name
            << file.errorString();
    return false;
  }
  return true;
}

auto ReadFileGFBuffer(const QString& file_name) -> std::tuple<bool, GFBuffer> {
  QFile file(file_name);
  if (!file.open(QIODevice::ReadOnly)) {
    return {false, GFBuffer()};
  }

  auto file_size = file.size();
  // An empty file is read, and is empty. Only something that is not a regular
  // file reports no size it can be read by.
  if (file_size == 0 && QFileInfo(file_name).isFile())
    return {true, GFBuffer()};
  if (file_size <= 0) return {false, GFBuffer()};

  GFBuffer buf(static_cast<size_t>(file_size));
  auto n = file.read(buf.Data(), file_size);
  if (n <= 0 || n != file_size) return {false, GFBuffer()};

  return {true, std::move(buf)};
}

namespace {

#ifdef GF_BUILD_TESTS
std::atomic_bool g_refuse_owner_only{false};
#endif

auto MakeOwnerOnly(QFileDevice& file) -> bool {
#ifdef GF_BUILD_TESTS
  if (g_refuse_owner_only) return false;
#endif
  return file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
}

auto WriteGFBufferAtomically(const QString& file_name, const GFBuffer& data,
                             bool require_owner_only, bool& owner_only)
    -> bool {
  owner_only = false;

  // QSaveFile writes through a link to its target. Secret material must land
  // at the path that was chosen, not wherever a link there points.
  if (QFileInfo(file_name).isSymLink()) {
    LOG_W() << "refusing to write through a symbolic link:" << file_name;
    return false;
  }

  // Written to a new file beside the target and renamed over it on commit,
  // so a failed or short write never leaves a truncated file, and the content
  // is never readable by others: the new file is owner-only before any byte
  // is written. On Windows (Platform::OwnerOnlyPermissionsAreEnforced() is
  // false) the bits only clear the read-only attribute and the folder's ACL
  // decides who can read the file.
  QSaveFile file(file_name);
  if (!file.open(QIODevice::WriteOnly)) return false;

  owner_only = MakeOwnerOnly(file);
  if (!owner_only) {
    LOG_W() << "cannot restrict the permissions of:" << file_name;
    if (require_owner_only) {
      file.cancelWriting();
      return false;
    }
  }

  const auto size = static_cast<qint64>(data.Size());
  if (file.write(data.Data(), size) != size) {
    file.cancelWriting();
    return false;
  }

  if (!file.commit()) return false;

  // A file system without permissions can also take the change and keep
  // none of it (FAT mounted "quiet"): what counts is the mode it reports.
  if (owner_only && !require_owner_only &&
      Platform::OwnerOnlyPermissionsAreEnforced()) {
    constexpr auto kOthers = QFileDevice::ReadGroup | QFileDevice::WriteGroup |
                             QFileDevice::ReadOther | QFileDevice::WriteOther;
    owner_only = (QFileInfo(file_name).permissions() & kOthers) == 0;
  }
  return true;
}

}  // namespace

auto WriteFileGFBuffer(const QString& file_name, GFBuffer data) -> bool {
  bool owner_only = false;
  return WriteGFBufferAtomically(file_name, data, true, owner_only);
}

auto WriteFileGFBufferOwnerOnlyIfPossible(const QString& file_name,
                                          const GFBuffer& data,
                                          bool& owner_only) -> bool {
  return WriteGFBufferAtomically(file_name, data, false, owner_only);
}

#ifdef GF_BUILD_TESTS
void RefuseOwnerOnlyForTesting(bool refuse) { g_refuse_owner_only = refuse; }
#endif

auto CalculateFileHashInfo(const QString& file_path,
                           const std::atomic_bool* stop)
    -> QList<QPair<QString, QString>> {
  QList<QPair<QString, QString>> fields;

  QFileInfo const info(file_path);
  if (!info.isFile() || !info.isReadable()) return fields;

  // Read and hash the file exactly once; everything else is derived from these
  // fields so no consumer ever has to parse formatted text back into data.
  const auto digests = GetFileDigestsQt(file_path, stop);
  if (!digests) return fields;

  fields.append({QCoreApplication::tr("Filename"), info.fileName()});
  fields.append({QCoreApplication::tr("File Size") + u"(bytes)"_s,
                 QString::number(info.size())});
  fields.append({QCoreApplication::tr("File Size"),
                 GetHumanFriendlyFileSize(info.size())});
  fields.append({u"MD5"_s, QString::fromLatin1(digests->md5.toHex())});
  fields.append({u"SHA1"_s, QString::fromLatin1(digests->sha1.toHex())});
  fields.append({u"SHA256"_s, QString::fromLatin1(digests->sha256.toHex())});

  return fields;
}

auto FormatFileHashInfo(const QList<QPair<QString, QString>>& fields)
    -> QString {
  QString buffer;
  QTextStream ss(&buffer);

  ss << "# " << QCoreApplication::tr("File Hash Information") << Qt::endl;
  for (const auto& field : fields) {
    ss << "- " << field.first << QCoreApplication::tr(": ") << field.second
       << Qt::endl;
  }
  ss << Qt::endl;

  return ss.readAll();
}

namespace {

/// A new owner-only file in the temp directory holding @p data, or an empty
/// path when it could not be written whole. The temp directory may be shared
/// with other users, so the file is never readable by them, and never
/// created where something already is.
auto WriteNewPrivateTempFile(const char* data, qint64 size) -> QString {
  QTemporaryFile file(QDir::tempPath() + "/XXXXXX.data");
  file.setAutoRemove(false);
  // QTemporaryFile creates the file exclusively, owner-only (0600).
  if (!file.open()) {
    LOG_W() << "cannot create a temporary file:" << file.errorString();
    return {};
  }
  const auto path = file.fileName();
  if (file.write(data, size) != size || !file.flush()) {
    LOG_W() << "cannot write the temporary file:" << path;
    file.close();
    QFile::remove(path);
    return {};
  }
  file.close();
  return path;
}

}  // namespace

auto CreateTempFileAndWriteData(const QString& data) -> QString {
  const auto bytes = data.toUtf8();
  return WriteNewPrivateTempFile(bytes.constData(), bytes.size());
}

auto CreateTempFileAndWriteData(const GFBuffer& data) -> QString {
  return WriteNewPrivateTempFile(data.Data(), static_cast<qint64>(data.Size()));
}

auto TargetFilePreCheck(const QString& path, bool read)
    -> std::tuple<bool, QString> {
  QFileInfo const file_info(path);

  if (read) {
    if (!file_info.exists()) {
      return {false, QCoreApplication::tr("target path doesn't exists")};
    }
  } else {
    QFileInfo const path_info(file_info.absolutePath());
    if (!path_info.isWritable()) {
      return {false,
              QCoreApplication::tr("do NOT have permission to write path")};
    }
  }

  if (read ? !file_info.isReadable() : false) {
    return {false,
            QCoreApplication::tr("do NOT have permission to read/write file")};
  }

  return {true, QCoreApplication::tr("Success")};
}

auto MakeSafeOutputTempPath(const QString& final_path) -> QString {
  const QFileInfo info(final_path);
  const auto base_name = info.fileName();
  const auto final_dir = info.absolutePath();

  // mkdtemp semantics: a new directory, owner-only (0700), with a random
  // suffix. Nothing can be planted in it before the output is written.
  QTemporaryDir work_dir(
      QDir(final_dir).absoluteFilePath(SafeOutputWorkDirPrefix() + "XXXXXX"));
  if (work_dir.isValid()) {
    work_dir.setAutoRemove(false);
    return QDir(work_dir.path()).absoluteFilePath(base_name);
  }

  LOG_W() << "cannot create an output work directory in:" << final_dir
          << ", staging next to the final file instead";
  return QDir(final_dir).absoluteFilePath(
      QString(".%1.gpgfrontend.tmp.%2").arg(base_name, UnpredictableSuffix()));
}

auto CommitSafeOutputFile(const QString& temp_path, const QString& final_path,
                          SafeOutputCommitStep* failed_step) -> bool {
  const auto fail = [failed_step](SafeOutputCommitStep step) -> bool {
    if (failed_step != nullptr) *failed_step = step;
    return false;
  };

  if (!QFileInfo::exists(temp_path)) {
    return fail(SafeOutputCommitStep::kSTAGED_OUTPUT_MISSING);
  }

  const QFileInfo final_info(final_path);
  const auto backup_path =
      QDir(final_info.absolutePath())
          .absoluteFilePath(
              QString(".%1.gpgfrontend.backup.%2")
                  .arg(final_info.fileName(), UnpredictableSuffix()));

  bool has_backup = false;

  // A file over a file in one step. Moved aside first, as below, a crash
  // between the two renames left the user's file under a hidden name and
  // nothing at its own. The two steps stay for a folder, which no rename
  // replaces, and for a file the one step could not replace (read-only on
  // Windows), so this is never worse than before.
  const QFileInfo staged_info(temp_path);
  if (final_info.isFile() && !final_info.isSymLink() && staged_info.isFile() &&
      !staged_info.isSymLink() &&
      Platform::ReplaceFileRetryingWhileBusy(temp_path, final_path)) {
    return true;
  }

  // Files and directories alike (an archive decryption stages a directory).
  // Retried for a moment on Windows, where a virus scanner or the indexer
  // often holds a file just written.
  if (QFileInfo::exists(final_path) || QFileInfo(final_path).isSymLink()) {
    if (!Platform::RenameFileRetryingWhileBusy(final_path, backup_path)) {
      return fail(SafeOutputCommitStep::kMOVE_EXISTING_ASIDE);
    }

    has_backup = true;
  }

  if (!Platform::RenameFileRetryingWhileBusy(temp_path, final_path)) {
    if (has_backup &&
        !Platform::RenameFileRetryingWhileBusy(backup_path, final_path)) {
      // The original is not lost, but it is no longer where it was: say so
      // rather than "nothing changed".
      LOG_E() << "the replaced output could not be put back; it is at:"
              << backup_path;
      return fail(SafeOutputCommitStep::kRESTORE_EXISTING);
    }
    return fail(SafeOutputCommitStep::kMOVE_INTO_PLACE);
  }

  if (!has_backup) return true;

  // A folder is never deleted. Decrypting photos.tar.gpg produces "photos",
  // so replacing a folder of that name is the ordinary case, and removing the
  // old one took whatever it held that the archive did not.
  const QFileInfo backup_info(backup_path);
  if (backup_info.isDir() && !IsLinkEntry(backup_info)) {
    const auto kept = KeptFolderPath(final_path);
    if (!Platform::RenameFileRetryingWhileBusy(backup_path, kept)) {
      LOG_W() << "the replaced folder stays at:" << backup_path;
    }
    return true;
  }

  if (!RemoveStagedPath(backup_path)) {
    LOG_W() << "cannot remove the replaced output:" << backup_path;
  }

  return true;
}

auto KeptFolderPath(const QString& final_path) -> QString {
  const auto base = QDir::cleanPath(final_path) + ".bak";
  auto candidate = base;
  for (int n = 2;
       QFileInfo::exists(candidate) || QFileInfo(candidate).isSymLink(); ++n) {
    candidate = QString("%1-%2").arg(base).arg(n);
  }
  return candidate;
}

auto DiscardSafeOutput(const QString& temp_path) -> bool {
  if (temp_path.isEmpty()) return true;
  return RemoveStagedPath(temp_path);
}

void RemoveSafeOutputWorkDir(const QString& temp_path) {
  if (temp_path.isEmpty()) return;

  const auto dir = QFileInfo(temp_path).absolutePath();
  if (!QFileInfo(dir).fileName().startsWith(SafeOutputWorkDirPrefix())) return;

  QDir().rmdir(dir);
}

auto RemoveTreeWithoutFollowingLinks(const QString& root) -> QStringList {
  QStringList failed;
  const QFileInfo info(root);
  if (IsLinkEntry(info)) {
    if (!RemoveLinkEntry(root)) failed.append(root);
    return failed;
  }
  if (!info.exists()) return failed;
  if (!info.isDir()) {
    if (!QFile::remove(root)) failed.append(root);
    return failed;
  }

  RemoveTreeInto(info.absoluteFilePath(), failed);
  return failed;
}

auto DirectorySize(const QString& path) -> qint64 {
  const QFileInfo root(path);
  if (path.isEmpty() || IsLinkEntry(root) || !root.isDir()) return 0;

  qint64 total = 0;
  // Links are never entered, so a cycle needs something like a bind mount;
  // the visited set keeps even that from looping.
  QSet<QString> visited;
  QStringList pending{root.absoluteFilePath()};
  while (!pending.isEmpty()) {
    const auto dir = pending.takeLast();
    const auto canonical = QFileInfo(dir).canonicalFilePath();
    if (canonical.isEmpty() || visited.contains(canonical)) continue;
    visited.insert(canonical);

    for (const auto& entry : DirectoryEntries(dir)) {
      if (IsLinkEntry(entry)) continue;
      if (entry.isDir()) {
        pending.append(entry.absoluteFilePath());
      } else {
        // Asked of the file itself, not taken from the listing: on Windows
        // the listing keeps the size a file had when it was last closed, so
        // a database still open for writing was counted at its old size.
        total += QFileInfo(entry.absoluteFilePath()).size();
      }
    }
  }
  return total;
}

}  // namespace GpgFrontend