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

#include <gtest/gtest.h>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>

#include "core/function/ArchiveFileOperator.h"
#include "plat/common/PlatformFs.h"
#include "plat/common/PlatformModule.h"

#ifdef Q_OS_UNIX
#include <fcntl.h>
#endif

#ifdef Q_OS_MACOS
#include <sys/xattr.h>

#include <array>
#endif

namespace GpgFrontend::Test {

// The portable half of the platform layer, and the parts of the OS half whose
// answer this machine can be asked for without mounting or touching anything
// outside a temporary directory.

TEST(PlatformFsTest, NearestExistingAncestorOfAnExistingPathIsItself) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());

  EXPECT_EQ(Platform::NearestExistingAncestor(dir.path()),
            QDir::cleanPath(dir.path()));
}

TEST(PlatformFsTest, NearestExistingAncestorWalksUpPastMissingLevels) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());

  EXPECT_EQ(Platform::NearestExistingAncestor(dir.path() + "/not/yet/here"),
            QDir::cleanPath(dir.path()));
}

TEST(PlatformFsTest, NearestExistingAncestorOfEmptyIsEmpty) {
  EXPECT_TRUE(Platform::NearestExistingAncestor({}).isEmpty());
}

TEST(PlatformFsTest, StatRegularFileRefusesWhatIsNotARegularFile) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());

  EXPECT_EQ(Platform::StatRegularFile(dir.path()).size, -1);
  EXPECT_EQ(Platform::StatRegularFile(dir.path() + "/missing").size, -1);
}

TEST(PlatformFsTest, StatRegularFileReportsSizeAndStaysStable) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());

  const auto path = dir.filePath("file");
  QFile file(path);
  ASSERT_TRUE(file.open(QIODevice::WriteOnly));
  file.write("twelve bytes");
  file.close();

  const auto first = Platform::StatRegularFile(path);
  EXPECT_EQ(first.size, 12);
  EXPECT_GE(first.modified_ms, 0);

  const auto second = Platform::StatRegularFile(path);
  EXPECT_EQ(first.size, second.size);
  EXPECT_EQ(first.modified_ms, second.modified_ms);
  EXPECT_EQ(first.file_id, second.file_id);
  EXPECT_TRUE(first.SameAs(second));

#ifdef Q_OS_UNIX
  EXPECT_NE(first.file_id, 0U);
  EXPECT_GE(first.changed_ns, 0);
#endif
}

// A file renamed over the path is another file, even with the same size and
// modification time: its inode, and the change time no one can set back,
// tell them apart.
TEST(PlatformFsTest, AFileSwappedInWithTheSameTimesIsNotTheSame) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());

  const auto path = dir.filePath("module");
  const auto other = dir.filePath("swap");
  for (const auto& name : {path, other}) {
    QFile file(name);
    ASSERT_TRUE(file.open(QIODevice::WriteOnly));
    file.write("same bytes");
    file.close();
  }
  const auto modified =
      QFileInfo(path).fileTime(QFileDevice::FileModificationTime);
  {
    QFile file(other);
    ASSERT_TRUE(file.open(QIODevice::ReadWrite));
    ASSERT_TRUE(file.setFileTime(modified, QFileDevice::FileModificationTime));
  }

  const auto before = Platform::StatRegularFile(path);
  ASSERT_TRUE(QFile::remove(path));
  ASSERT_TRUE(QFile::rename(other, path));
  const auto after = Platform::StatRegularFile(path);

  EXPECT_EQ(before.size, after.size);
  EXPECT_EQ(before.modified_ms, after.modified_ms);
#ifdef Q_OS_UNIX
  EXPECT_EQ(before.device_id, after.device_id);
#endif
  EXPECT_FALSE(before.SameAs(after));
}

TEST(PlatformFsTest, RenameRetryingWhileBusyMovesButNeverReplaces) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());

  const auto from = dir.filePath("from");
  const auto to = dir.filePath("to");
  const auto taken = dir.filePath("taken");
  for (const auto& name : {from, taken}) {
    QFile file(name);
    ASSERT_TRUE(file.open(QIODevice::WriteOnly));
    file.write(name.toUtf8());
  }

  EXPECT_TRUE(Platform::RenameFileRetryingWhileBusy(from, to));
  EXPECT_FALSE(QFileInfo::exists(from));
  EXPECT_TRUE(QFileInfo::exists(to));

  EXPECT_FALSE(Platform::RenameFileRetryingWhileBusy(to, taken));
  QFile kept(taken);
  ASSERT_TRUE(kept.open(QIODevice::ReadOnly));
  EXPECT_EQ(kept.readAll(), taken.toUtf8());

  EXPECT_FALSE(Platform::RenameFileRetryingWhileBusy(from, to));

  // A staged archive output is a directory: it moves the same way.
  ASSERT_TRUE(QDir(dir.path()).mkpath("staged/inner"));
  EXPECT_TRUE(Platform::RenameFileRetryingWhileBusy(dir.filePath("staged"),
                                                    dir.filePath("placed")));
  EXPECT_TRUE(QFileInfo(dir.filePath("placed/inner")).isDir());
  EXPECT_FALSE(
      Platform::RenameFileRetryingWhileBusy(dir.filePath("placed"), taken));
}

TEST(PlatformFsTest, ReplaceRetryingWhileBusyPutsAFileOverAFile) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());

  const auto from = dir.filePath("from");
  const auto to = dir.filePath("to");
  for (const auto& name : {from, to}) {
    QFile file(name);
    ASSERT_TRUE(file.open(QIODevice::WriteOnly));
    file.write(name.toUtf8());
  }

  EXPECT_TRUE(Platform::ReplaceFileRetryingWhileBusy(from, to));
  EXPECT_FALSE(QFileInfo::exists(from));
  QFile replaced(to);
  ASSERT_TRUE(replaced.open(QIODevice::ReadOnly));
  EXPECT_EQ(replaced.readAll(), from.toUtf8());

  // Nothing there is a plain move.
  EXPECT_TRUE(
      Platform::ReplaceFileRetryingWhileBusy(to, dir.filePath("fresh")));
  EXPECT_TRUE(QFileInfo::exists(dir.filePath("fresh")));

  // A folder is never put over anything, an empty one included.
  ASSERT_TRUE(QDir(dir.path()).mkpath("staged"));
  ASSERT_TRUE(QDir(dir.path()).mkpath("empty"));
  EXPECT_FALSE(Platform::ReplaceFileRetryingWhileBusy(dir.filePath("staged"),
                                                      dir.filePath("empty")));
  EXPECT_TRUE(QFileInfo(dir.filePath("staged")).isDir());
}

TEST(PlatformFsTest, CaseIsFoldedOnlyWhereNoFilesystemKeepsItApart) {
  const QString path = u"/Some/Key DB"_s;
#ifdef Q_OS_WINDOWS
  EXPECT_EQ(Platform::CaseFoldedPath(path), u"/some/key db"_s);
#else
  // A macOS volume may be case-sensitive: folding would name another file.
  EXPECT_EQ(Platform::CaseFoldedPath(path), path);
#endif
#if defined(Q_OS_WINDOWS) || defined(Q_OS_MACOS)
  EXPECT_EQ(Platform::FileNameCaseSensitivity(), Qt::CaseInsensitive);
#else
  EXPECT_EQ(Platform::FileNameCaseSensitivity(), Qt::CaseSensitive);
#endif
}

// The archive policy, the file panel and the export names all ask this one
// question, so they cannot disagree about which platform refuses the names.
TEST(PlatformFsTest, OnlyWindowsRefusesWindowsUnsafeNames) {
#ifdef Q_OS_WINDOWS
  EXPECT_TRUE(Platform::RefusesWindowsUnsafeNames());
#else
  EXPECT_FALSE(Platform::RefusesWindowsUnsafeNames());
#endif
  EXPECT_EQ(ArchiveExtractPolicy{}.reject_windows_unsafe_names,
            Platform::RefusesWindowsUnsafeNames());
}

// Every question has an answer on every platform, so callers need no
// #ifdef: where the platform has no such thing, the answer is no, with a
// reason.
TEST(PlatformFsTest, EveryPlatformAnswersEveryQuestion) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());

  QString reason;
  const auto encrypted = Platform::EncryptDirectory(dir.path(), reason);
#ifndef Q_OS_WINDOWS
  EXPECT_FALSE(encrypted);
  EXPECT_FALSE(reason.isEmpty());
#else
  Q_UNUSED(encrypted)
#endif

  reason.clear();
  const auto fscrypt = Platform::IsFscryptCapableOrigin(dir.path(), reason);
  EXPECT_TRUE(fscrypt || !reason.isEmpty());

  reason.clear();
  const auto in_memory = Platform::IsRamBackedPath(dir.path(), reason);
  EXPECT_TRUE(in_memory || !reason.isEmpty());

#ifdef Q_OS_UNIX
  EXPECT_TRUE(Platform::OwnerOnlyPermissionsAreEnforced());
#else
  EXPECT_FALSE(Platform::OwnerOnlyPermissionsAreEnforced());
  EXPECT_EQ(Platform::EffectiveUserId(), 0U);
  EXPECT_FALSE(Platform::ClaimPrivateDirectory(dir.filePath("p"), reason));
#endif
}

// Which places a session's profile may go is the platform's answer, so the
// storage probe needs no #ifdef of its own.
TEST(PlatformFsTest, SessionStorageRungsFollowThePlatform) {
  const auto rungs = Platform::AvailableSessionStorageRungs();
#if defined(Q_OS_LINUX) || defined(Q_OS_FREEBSD)
  EXPECT_TRUE(rungs.memory);
  EXPECT_TRUE(rungs.fscrypt);
  EXPECT_TRUE(rungs.shared_temp_folder);
#else
  EXPECT_FALSE(rungs.memory);
  EXPECT_FALSE(rungs.fscrypt);
  EXPECT_FALSE(rungs.shared_temp_folder);
#endif
#ifdef Q_OS_WINDOWS
  EXPECT_TRUE(rungs.efs);
#else
  EXPECT_FALSE(rungs.efs);
#endif
}

TEST(PlatformFsTest, OnlyThisPlatformsLibraryHeaderIsANativeImage) {
  const QByteArray elf(
      "\x7f"
      "ELF\x02\x01\x01",
      7);
  const QByteArray pe("MZ\x90\x00", 4);
  const QByteArray mach_o("\xcf\xfa\xed\xfe", 4);
#if defined(Q_OS_WINDOWS)
  EXPECT_TRUE(Platform::HasNativeImageHeader(pe));
  EXPECT_FALSE(Platform::HasNativeImageHeader(elf));
#elif defined(Q_OS_MACOS)
  EXPECT_TRUE(Platform::HasNativeImageHeader(mach_o));
  EXPECT_FALSE(Platform::HasNativeImageHeader(elf));
#else
  EXPECT_TRUE(Platform::HasNativeImageHeader(elf));
  EXPECT_FALSE(Platform::HasNativeImageHeader(pe));
  EXPECT_FALSE(Platform::HasNativeImageHeader(mach_o));
#endif
  EXPECT_FALSE(Platform::HasNativeImageHeader("#!/bin/sh\n"));
  EXPECT_FALSE(Platform::HasNativeImageHeader({}));
}

TEST(PlatformFsTest, LockedMemoryLimitIsALimitOrUnknown) {
  EXPECT_GE(Platform::LockedMemoryLimit(), -1);
}

TEST(PlatformFsTest, DuplicateFdGivesAnIndependentDescriptor) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());

  QFile file(dir.filePath("file"));
  ASSERT_TRUE(file.open(QIODevice::WriteOnly));

  const auto copy = Platform::DuplicateFd(file.handle());
  ASSERT_GE(copy, 0);
  EXPECT_NE(copy, file.handle());
  EXPECT_EQ(Platform::CloseFd(copy), 0);

  // The original is untouched by closing the copy.
  EXPECT_EQ(file.write("still open"), 10);
}

TEST(PlatformFsTest, FlushToDiskSaysWhetherTheDataIsDurable) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());

  QFile file(dir.filePath("file"));
  ASSERT_TRUE(file.open(QIODevice::WriteOnly));
  ASSERT_EQ(file.write("bytes"), 5);
  ASSERT_TRUE(file.flush());

  EXPECT_TRUE(Platform::FlushToDisk(file.handle()));
}

TEST(PlatformFsTest, ExcludeFromIndexAndBackupLeavesTheDirectoryUsable) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());

  Platform::ExcludeFromIndexAndBackup(dir.path());

  QFile file(dir.filePath("after"));
  EXPECT_TRUE(file.open(QIODevice::WriteOnly));
}

#ifdef Q_OS_MACOS

TEST(PlatformFsTest, ExcludeFromIndexAndBackupMarksTheFolderAsTimeMachineDoes) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());

  Platform::ExcludeFromIndexAndBackup(dir.path());

  EXPECT_TRUE(QFileInfo::exists(dir.filePath(".metadata_never_index")));
  // What `tmutil addexclusion` writes: "com.apple.backupd" as a binary
  // property list.
  std::array<char, 128> value{};
  const auto size = getxattr(QFile::encodeName(dir.path()).constData(),
                             "com.apple.metadata:com_apple_backup_excludeItem",
                             value.data(), value.size(), 0, 0);
  ASSERT_GT(size, 0);
  const QByteArray stored(value.data(), static_cast<qsizetype>(size));
  EXPECT_TRUE(stored.startsWith("bplist00"));
  EXPECT_TRUE(stored.contains("com.apple.backupd"));
}

#endif  // Q_OS_MACOS

#ifdef Q_OS_UNIX

TEST(PlatformFsTest, FlushToDiskRefusesAClosedDescriptor) {
  EXPECT_FALSE(Platform::FlushToDisk(-1));
}

/**
 * A duplicated descriptor keeps close-on-exec: dup() drops it, and the copy
 * then leaks into every process started while it is open.
 */
TEST(PlatformFsTest, DuplicateFdKeepsCloseOnExec) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());

  QFile file(dir.filePath("file"));
  ASSERT_TRUE(file.open(QIODevice::WriteOnly));

  const auto copy = Platform::DuplicateFd(file.handle());
  ASSERT_GE(copy, 0);
  EXPECT_NE(::fcntl(copy, F_GETFD) & FD_CLOEXEC, 0);
  EXPECT_EQ(Platform::CloseFd(copy), 0);
}

TEST(PlatformFsTest, ClaimPrivateDirectoryCreatesOwnerOnly) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());

  const auto path = dir.filePath("claimed");
  QString reason;
  ASSERT_TRUE(Platform::ClaimPrivateDirectory(path, reason))
      << reason.toStdString();

  EXPECT_EQ(QFile::permissions(path) &
                (QFile::ReadGroup | QFile::WriteGroup | QFile::ExeGroup |
                 QFile::ReadOther | QFile::WriteOther | QFile::ExeOther),
            QFile::Permissions{});

  // Claimed again, it is already ours.
  EXPECT_TRUE(Platform::ClaimPrivateDirectory(path, reason))
      << reason.toStdString();
}

TEST(PlatformFsTest, ClaimPrivateDirectoryRefusesAnOpenDirectory) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());

  const auto path = dir.filePath("open");
  ASSERT_TRUE(QDir().mkdir(path));
  ASSERT_TRUE(QFile::setPermissions(
      path, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner |
                QFile::ReadGroup | QFile::ExeGroup | QFile::ReadOther |
                QFile::ExeOther));

  QString reason;
  EXPECT_FALSE(Platform::ClaimPrivateDirectory(path, reason));
  EXPECT_FALSE(reason.isEmpty());
}

TEST(PlatformFsTest, ClaimPrivateDirectoryRefusesASymlink) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());

  const auto target = dir.filePath("target");
  QString reason;
  ASSERT_TRUE(Platform::ClaimPrivateDirectory(target, reason));

  const auto link = dir.filePath("link");
  ASSERT_TRUE(QFile::link(target, link));

  EXPECT_FALSE(Platform::ClaimPrivateDirectory(link, reason));
}

#endif

}  // namespace GpgFrontend::Test
