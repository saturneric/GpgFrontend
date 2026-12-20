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

#include <QCryptographicHash>
#include <QFile>
#include <QProcess>
#include <QTemporaryDir>
#include <atomic>
#include <thread>

#ifndef _WIN32
#include <unistd.h>
#endif

#include "core/thread/FileReadTask.h"
#include "core/thread/TaskRunnerGetter.h"
#include "core/utils/IOUtils.h"

namespace GpgFrontend::Test {

namespace {

auto WriteTempFile(const QString& dir, const QString& name,
                   const QByteArray& content) -> QString {
  const QString path = dir + "/" + name;
  QFile f(path);
  EXPECT_TRUE(f.open(QIODevice::WriteOnly));
  f.write(content);
  f.close();
  return path;
}

auto FindField(const QList<QPair<QString, QString>>& fields, const QString& key)
    -> QString {
  for (const auto& f : fields) {
    if (f.first == key) return f.second;
  }
  return {};
}

}  // namespace

TEST(IOUtilsHashTest, CalculateFileHashInfoProducesStructuredFields) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());

  const QByteArray content = "GpgFrontend file hash test payload";
  const QString path = WriteTempFile(temp_dir.path(), "payload.bin", content);

  const auto fields = CalculateFileHashInfo(path);

  // The card was rendering empty because the fields were dropped; the contract
  // here is that the structured data is never empty for a readable file.
  ASSERT_FALSE(fields.isEmpty());

  EXPECT_EQ(
      FindField(fields, "MD5"),
      QString::fromLatin1(
          QCryptographicHash::hash(content, QCryptographicHash::Md5).toHex()));
  EXPECT_EQ(
      FindField(fields, "SHA1"),
      QString::fromLatin1(
          QCryptographicHash::hash(content, QCryptographicHash::Sha1).toHex()));
  EXPECT_EQ(FindField(fields, "SHA256"),
            QString::fromLatin1(
                QCryptographicHash::hash(content, QCryptographicHash::Sha256)
                    .toHex()));
  EXPECT_EQ(FindField(fields, QCoreApplication::tr("Filename")),
            u"payload.bin"_s);
}

TEST(IOUtilsHashTest, FormatFileHashInfoRendersEveryField) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  const QString path =
      WriteTempFile(temp_dir.path(), "doc.txt", "some bytes here");

  const auto fields = CalculateFileHashInfo(path);
  const QString text = FormatFileHashInfo(fields);

  EXPECT_TRUE(text.contains(QCoreApplication::tr("File Hash Information")));

  // Every structured field must appear as a "- <key><sep><value>" line, using
  // the localized separator so the rendered report stays consistent with the
  // data it was built from.
  const QString sep = QCoreApplication::tr(": ");
  for (const auto& f : fields) {
    EXPECT_TRUE(text.contains(u"- "_s + f.first + sep + f.second))
        << "missing field: " << f.first.toStdString();
  }
}

// Calculate Hash can be cancelled: a stop set before the next read ends it,
// with nothing to report.
TEST(IOUtilsHashTest, AStoppedHashReportsNothing) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  const QString path =
      WriteTempFile(temp_dir.path(), "big.bin", QByteArray(64 * 1024, 'x'));

  std::atomic_bool stop{true};
  EXPECT_TRUE(CalculateFileHashInfo(path, &stop).isEmpty());

  stop = false;
  EXPECT_FALSE(CalculateFileHashInfo(path, &stop).isEmpty());
}

TEST(IOUtilsHashTest, CalculateFileHashInfoOnUnreadablePathIsEmpty) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  const QString missing = temp_dir.path() + "/does-not-exist.bin";

  EXPECT_TRUE(CalculateFileHashInfo(missing).isEmpty());
}

TEST(IOUtilsSafeOutputTest, TempPathIsStagedOutsideTheOutputDirectory) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());

  const QString final_path = temp_dir.path() + "/report.txt.gpg";
  const QString staged = MakeSafeOutputTempPath(final_path);

  ASSERT_FALSE(staged.isEmpty());

  // The staged file must not sit next to the final one: that directory is the
  // one being watched by the file browser.
  const QFileInfo staged_info(staged);
  EXPECT_NE(staged_info.absolutePath(), QDir(temp_dir.path()).absolutePath());
  EXPECT_EQ(QFileInfo(staged_info.absolutePath()).absolutePath(),
            QDir(temp_dir.path()).absolutePath());
  EXPECT_TRUE(QFileInfo(staged_info.absolutePath()).isDir());
  EXPECT_FALSE(QFileInfo::exists(staged));
}

TEST(IOUtilsSafeOutputTest, TempPathsForTheSameOutputDoNotCollide) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());

  const QString final_path = temp_dir.path() + "/report.txt.gpg";

  const QString first = MakeSafeOutputTempPath(final_path);
  ASSERT_TRUE(WriteFile(first, QByteArray("first")));

  const QString second = MakeSafeOutputTempPath(final_path);
  EXPECT_NE(first, second);
}

TEST(IOUtilsSafeOutputTest, CommitMovesStagedOutputIntoPlace) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());

  const QString final_path = temp_dir.path() + "/report.txt.gpg";
  const QString staged = MakeSafeOutputTempPath(final_path);
  ASSERT_TRUE(WriteFile(staged, QByteArray("ciphertext")));

  EXPECT_TRUE(CommitSafeOutputFile(staged, final_path));

  EXPECT_FALSE(QFileInfo::exists(staged));
  QByteArray content;
  ASSERT_TRUE(ReadFile(final_path, content));
  EXPECT_EQ(content, QByteArray("ciphertext"));
}

TEST(IOUtilsSafeOutputTest, CommitReplacesAnExistingOutput) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());

  const QString final_path = temp_dir.path() + "/report.txt.gpg";
  ASSERT_TRUE(WriteFile(final_path, QByteArray("older")));

  const QString staged = MakeSafeOutputTempPath(final_path);
  ASSERT_TRUE(WriteFile(staged, QByteArray("newer")));

  EXPECT_TRUE(CommitSafeOutputFile(staged, final_path));

  QByteArray content;
  ASSERT_TRUE(ReadFile(final_path, content));
  EXPECT_EQ(content, QByteArray("newer"));

  // The backup taken while replacing must not survive the commit.
  const auto leftovers =
      QDir(temp_dir.path())
          .entryList({"*gpgfrontend.backup*"}, QDir::Files | QDir::Hidden);
  EXPECT_TRUE(leftovers.isEmpty());
}

// Moved aside and then replaced, the file was missing from its own name between
// the two renames, and a crash there left it only under a hidden one. Replaced
// in one rename, whoever looks finds the old file or the new one.
TEST(IOUtilsSafeOutputTest, AReplacedFileIsNeverMissingFromItsName) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());

  const QString final_path = temp_dir.path() + "/report.txt.gpg";
  ASSERT_TRUE(WriteFile(final_path, QByteArray("0")));

  std::atomic_bool done{false};
  std::atomic_int missing{0};
  std::thread watcher([&]() {
    while (!done.load()) {
      if (!QFileInfo::exists(final_path)) missing.fetch_add(1);
    }
  });

  // No ASSERT until the watcher is joined: a test returning with it running
  // ends the whole program.
  constexpr int kCommits = 200;
  bool committed = true;
  for (int i = 1; committed && i <= kCommits; ++i) {
    const QString staged = MakeSafeOutputTempPath(final_path);
    committed = WriteFile(staged, QByteArray::number(i)) &&
                CommitSafeOutputFile(staged, final_path);
    RemoveSafeOutputWorkDir(staged);
  }
  done.store(true);
  watcher.join();

  ASSERT_TRUE(committed);
  EXPECT_EQ(missing.load(), 0);
  QByteArray content;
  ASSERT_TRUE(ReadFile(final_path, content));
  EXPECT_EQ(content, QByteArray::number(kCommits));
  EXPECT_TRUE(
      QDir(temp_dir.path())
          .entryList({"*gpgfrontend.backup*"}, QDir::Files | QDir::Hidden)
          .isEmpty());
}

TEST(IOUtilsSafeOutputTest, CommitOfAMissingStagedFileKeepsTheOriginal) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());

  const QString final_path = temp_dir.path() + "/report.txt.gpg";
  ASSERT_TRUE(WriteFile(final_path, QByteArray("original")));

  const QString staged = MakeSafeOutputTempPath(final_path);
  EXPECT_FALSE(CommitSafeOutputFile(staged, final_path));

  QByteArray content;
  ASSERT_TRUE(ReadFile(final_path, content));
  EXPECT_EQ(content, QByteArray("original"));
}

TEST(IOUtilsSafeOutputTest, ACommitFailureNamesTheStepThatFailed) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());

  const QString final_path = temp_dir.path() + "/report.txt.gpg";
  const QString staged = MakeSafeOutputTempPath(final_path);

  auto step = SafeOutputCommitStep::kMOVE_INTO_PLACE;
  EXPECT_FALSE(CommitSafeOutputFile(staged, final_path, &step));
  EXPECT_EQ(step, SafeOutputCommitStep::kSTAGED_OUTPUT_MISSING);
}

#ifndef _WIN32
TEST(IOUtilsSafeOutputTest, ACommitIntoAReadOnlyDirectoryNamesTheRename) {
  // Permissions do not stop root, so there is nothing to observe there.
  if (geteuid() == 0) GTEST_SKIP() << "running as root";

  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  const QString out_dir = temp_dir.path() + "/out";
  ASSERT_TRUE(QDir().mkpath(out_dir));

  const QString fresh = out_dir + "/fresh.txt.gpg";
  const QString fresh_staged = MakeSafeOutputTempPath(fresh);
  ASSERT_TRUE(WriteFile(fresh_staged, QByteArray("new")));

  const QString existing = out_dir + "/existing.txt.gpg";
  ASSERT_TRUE(WriteFile(existing, QByteArray("original")));
  const QString existing_staged = MakeSafeOutputTempPath(existing);
  ASSERT_TRUE(WriteFile(existing_staged, QByteArray("new")));

  ASSERT_TRUE(QFile::setPermissions(
      out_dir, QFileDevice::ReadOwner | QFileDevice::ExeOwner));

  auto step = SafeOutputCommitStep::kSTAGED_OUTPUT_MISSING;
  EXPECT_FALSE(CommitSafeOutputFile(existing_staged, existing, &step));
  EXPECT_EQ(step, SafeOutputCommitStep::kMOVE_EXISTING_ASIDE);

  // Nothing to move aside: the staged output's own rename is what fails. Its
  // work directory stays writable; the destination directory does not.
  step = SafeOutputCommitStep::kSTAGED_OUTPUT_MISSING;
  EXPECT_FALSE(CommitSafeOutputFile(fresh_staged, fresh, &step));
  EXPECT_EQ(step, SafeOutputCommitStep::kMOVE_INTO_PLACE);

  QFile::setPermissions(out_dir, QFileDevice::ReadOwner |
                                     QFileDevice::WriteOwner |
                                     QFileDevice::ExeOwner);
  QByteArray content;
  ASSERT_TRUE(ReadFile(existing, content));
  EXPECT_EQ(content, QByteArray("original"));
}
#endif

TEST(IOUtilsSafeOutputTest, CommitReplacingADirectoryKeepsItVisibly) {
  // An archive decryption stages a directory. The folder it replaces is often
  // the user's own ("photos" for photos.tar.gpg), so it is kept beside the
  // new one under a visible name, never deleted and never hidden.
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());

  const QString final_path = temp_dir.path() + "/archive";
  ASSERT_TRUE(QDir().mkpath(final_path));
  ASSERT_TRUE(WriteFile(final_path + "/old.txt", QByteArray("older")));

  const QString staged = MakeSafeOutputTempPath(final_path);
  ASSERT_TRUE(QDir().mkpath(staged));
  ASSERT_TRUE(WriteFile(staged + "/new.txt", QByteArray("newer")));

  const auto kept = KeptFolderPath(final_path);
  EXPECT_TRUE(CommitSafeOutputFile(staged, final_path));
  EXPECT_TRUE(QFileInfo::exists(final_path + "/new.txt"));
  EXPECT_FALSE(QFileInfo::exists(final_path + "/old.txt"));
  EXPECT_TRUE(QFileInfo::exists(kept + "/old.txt"));

  const auto leftovers =
      QDir(temp_dir.path())
          .entryList({"*gpgfrontend.backup*"},
                     QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot);
  EXPECT_TRUE(leftovers.isEmpty()) << leftovers.join(", ").toStdString();
}

TEST(IOUtilsSafeOutputTest, CommitReplacingAReadOnlyTreeLeavesNoBackup) {
  // A previous archive extraction can contain read-only directories. The
  // replaced tree is kept, visibly, like any other folder; nothing of it may
  // survive as a hidden backup just because a directory was not writable.
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());

  const QString final_path = temp_dir.path() + "/archive";
  ASSERT_TRUE(QDir().mkpath(final_path + "/locked"));
  ASSERT_TRUE(WriteFile(final_path + "/locked/old.txt", QByteArray("older")));
  ASSERT_TRUE(QFile::setPermissions(
      final_path + "/locked", QFileDevice::ReadOwner | QFileDevice::ExeOwner));

  const QString staged = MakeSafeOutputTempPath(final_path);
  ASSERT_TRUE(QDir().mkpath(staged));
  ASSERT_TRUE(WriteFile(staged + "/new.txt", QByteArray("newer")));

  const auto kept = KeptFolderPath(final_path);
  EXPECT_TRUE(CommitSafeOutputFile(staged, final_path));
  EXPECT_TRUE(QFileInfo::exists(final_path + "/new.txt"));
  EXPECT_TRUE(QFileInfo::exists(kept + "/locked/old.txt"));

  const auto leftovers =
      QDir(temp_dir.path())
          .entryList({"*gpgfrontend.backup*"},
                     QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot);
  EXPECT_TRUE(leftovers.isEmpty()) << leftovers.join(", ").toStdString();

  // Let QTemporaryDir clean up the kept tree and whatever a failure left.
  QStringList trees = {kept};
  for (const auto& leftover : leftovers) {
    trees.append(temp_dir.path() + "/" + leftover);
  }
  for (const auto& tree : trees) {
    QFile::setPermissions(tree + "/locked", QFileDevice::ReadOwner |
                                                QFileDevice::WriteOwner |
                                                QFileDevice::ExeOwner);
  }
}

TEST(IOUtilsSafeOutputTest, AKeptFolderNeverTakesAnExistingName) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  const QString final_path = temp_dir.path() + "/photos";

  EXPECT_EQ(KeptFolderPath(final_path), final_path + ".bak");
  ASSERT_TRUE(QDir().mkpath(final_path + ".bak"));
  EXPECT_EQ(KeptFolderPath(final_path), final_path + ".bak-2");
  ASSERT_TRUE(WriteFile(final_path + ".bak-2", QByteArray("a file")));
  EXPECT_EQ(KeptFolderPath(final_path), final_path + ".bak-3");
}

TEST(IOUtilsSafeOutputTest, DiscardRemovesAStagedTreeWithReadOnlyDirs) {
  // An extraction that is discarded must not leave plaintext behind in a
  // directory the archive marked read-only.
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());

  const QString staged = MakeSafeOutputTempPath(temp_dir.path() + "/archive");
  ASSERT_TRUE(QDir().mkpath(staged + "/locked"));
  ASSERT_TRUE(WriteFile(staged + "/locked/secret.txt", QByteArray("plain")));
  ASSERT_TRUE(QFile::setPermissions(
      staged + "/locked", QFileDevice::ReadOwner | QFileDevice::ExeOwner));

  EXPECT_TRUE(DiscardSafeOutput(staged));
  EXPECT_FALSE(QFileInfo::exists(staged));

  if (QFileInfo::exists(staged + "/locked")) {
    QFile::setPermissions(staged + "/locked", QFileDevice::ReadOwner |
                                                  QFileDevice::WriteOwner |
                                                  QFileDevice::ExeOwner);
  }
}

TEST(IOUtilsWriteGFBufferTest, WrittenFileIsOwnerOnlyAndRoundTrips) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());

  const QString path = temp_dir.path() + "/secret.asc";
  ASSERT_TRUE(WriteFileGFBuffer(path, GFBuffer(QString("secret key"))));

  auto [ok, read_back] = ReadFileGFBuffer(path);
  ASSERT_TRUE(ok);
  EXPECT_EQ(read_back.ConvertToQByteArray(), QByteArray("secret key"));

#ifndef _WIN32
  EXPECT_EQ(QFileInfo(path).permissions() &
                (QFileDevice::ReadGroup | QFileDevice::WriteGroup |
                 QFileDevice::ExeGroup | QFileDevice::ReadOther |
                 QFileDevice::WriteOther | QFileDevice::ExeOther),
            QFileDevice::Permissions{});
#endif
}

TEST(IOUtilsWriteGFBufferTest, ExistingFileIsReplacedNotTruncatedInPlace) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());

  const QString path = temp_dir.path() + "/secret.asc";
  ASSERT_TRUE(WriteFile(path, QByteArray("an older and longer content")));
  ASSERT_TRUE(QFile::setPermissions(
      path, QFileDevice::ReadOwner | QFileDevice::WriteOwner |
                QFileDevice::ReadGroup | QFileDevice::ReadOther));

#ifndef _WIN32
  // A second name for the old file. An in-place truncate rewrites the file
  // this name points at; an atomic replace gives the path a new file and
  // leaves the old one whole until it is dropped.
  const QString alias = temp_dir.path() + "/alias.asc";
  ASSERT_EQ(
      ::link(path.toLocal8Bit().constData(), alias.toLocal8Bit().constData()),
      0);
#endif

  ASSERT_TRUE(WriteFileGFBuffer(path, GFBuffer(QString("newer"))));

  QByteArray content;
  ASSERT_TRUE(ReadFile(path, content));
  EXPECT_EQ(content, QByteArray("newer"));

#ifndef _WIN32
  QByteArray alias_content;
  ASSERT_TRUE(ReadFile(alias, alias_content));
  EXPECT_EQ(alias_content, QByteArray("an older and longer content"));

  EXPECT_EQ(QFileInfo(path).permissions() &
                (QFileDevice::ReadGroup | QFileDevice::ReadOther),
            QFileDevice::Permissions{});
#endif
}

// A file system without permissions (FAT on a USB stick) refuses to make a
// file owner-only. The strict write refuses with it; the tolerant one writes
// and says so.
TEST(IOUtilsWriteGFBufferTest, WithoutPermissionsOnlyTheTolerantWriteGoesOn) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());

  RefuseOwnerOnlyForTesting(true);
  const auto restore = qScopeGuard([] { RefuseOwnerOnlyForTesting(false); });

  const QString strict = temp_dir.path() + "/strict.asc";
  EXPECT_FALSE(WriteFileGFBuffer(strict, GFBuffer(QString("secret key"))));
  EXPECT_FALSE(QFileInfo::exists(strict));

  const QString tolerant = temp_dir.path() + "/tolerant.asc";
  bool owner_only = true;
  ASSERT_TRUE(WriteFileGFBufferOwnerOnlyIfPossible(
      tolerant, GFBuffer(QString("secret key")), owner_only));
  EXPECT_FALSE(owner_only);

  auto [ok, read_back] = ReadFileGFBuffer(tolerant);
  ASSERT_TRUE(ok);
  EXPECT_EQ(read_back.ConvertToQByteArray(), QByteArray("secret key"));
}

TEST(IOUtilsWriteGFBufferTest, TheTolerantWriteSaysWhenItIsOwnerOnly) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());

  const QString path = temp_dir.path() + "/secret.asc";
  bool owner_only = false;
  ASSERT_TRUE(WriteFileGFBufferOwnerOnlyIfPossible(
      path, GFBuffer(QString("secret key")), owner_only));
  EXPECT_TRUE(owner_only);

  // Nor does it write through a link.
  const QString victim = temp_dir.path() + "/victim.txt";
  ASSERT_TRUE(WriteFile(victim, QByteArray("keep")));
  const QString link = temp_dir.path() + "/link.asc";
  ASSERT_TRUE(QFile::link(victim, link));
  EXPECT_FALSE(WriteFileGFBufferOwnerOnlyIfPossible(
      link, GFBuffer(QString("secret key")), owner_only));
}

TEST(IOUtilsWriteGFBufferTest, ALinkAtTheTargetIsNotFollowed) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());

  const QString victim = temp_dir.path() + "/victim.txt";
  ASSERT_TRUE(WriteFile(victim, QByteArray("keep")));

  const QString path = temp_dir.path() + "/secret.asc";
  ASSERT_TRUE(QFile::link(victim, path));

  EXPECT_FALSE(WriteFileGFBuffer(path, GFBuffer(QString("secret key"))));

  QByteArray content;
  ASSERT_TRUE(ReadFile(victim, content));
  EXPECT_EQ(content, QByteArray("keep"));
}

TEST(IOUtilsSafeOutputTest, WorkDirsArePrivateAndUnpredictable) {
  // A predictable, world-readable work directory in a shared folder can be
  // created in advance by someone else, who could then plant links in it.
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());

  const QString final_path = temp_dir.path() + "/report.txt.gpg";
  const QString first = MakeSafeOutputTempPath(final_path);
  const QString second = MakeSafeOutputTempPath(final_path);
  const QString first_dir = QFileInfo(first).absolutePath();
  const QString second_dir = QFileInfo(second).absolutePath();

  EXPECT_NE(first_dir, second_dir);

  // Both live in a fresh `.gpgfrontend.tmp.<random>` directory: the template
  // placeholder was replaced by a real random suffix, not kept literally.
  const QString prefix = u".gpgfrontend.tmp."_s;
  for (const auto& dir : {first_dir, second_dir}) {
    const QString name = QFileInfo(dir).fileName();
    ASSERT_TRUE(name.startsWith(prefix)) << name.toStdString();
    const QString suffix = name.mid(prefix.size());
    EXPECT_EQ(suffix.size(), 6) << name.toStdString();
    EXPECT_NE(suffix, u"XXXXXX"_s);
  }
  EXPECT_NE(QFileInfo(first_dir).fileName().mid(prefix.size()),
            QFileInfo(second_dir).fileName().mid(prefix.size()));

  EXPECT_EQ(QFileInfo(first_dir).permissions() &
                (QFileDevice::ReadGroup | QFileDevice::WriteGroup |
                 QFileDevice::ExeGroup | QFileDevice::ReadOther |
                 QFileDevice::WriteOther | QFileDevice::ExeOther),
            QFileDevice::Permissions{});
}

TEST(IOUtilsSafeOutputTest, DiscardRemovesAStagedDirectoryWithItsContents) {
  // A failed batch must not leave an extracted plaintext tree behind.
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());

  const QString staged = MakeSafeOutputTempPath(temp_dir.path() + "/archive");
  ASSERT_TRUE(QDir().mkpath(staged + "/nested"));
  ASSERT_TRUE(WriteFile(staged + "/nested/secret.txt", QByteArray("plain")));

  EXPECT_TRUE(DiscardSafeOutput(staged));
  EXPECT_FALSE(QFileInfo::exists(staged));

  RemoveSafeOutputWorkDir(staged);
  EXPECT_FALSE(QFileInfo::exists(QFileInfo(staged).absolutePath()));
}

TEST(IOUtilsSafeOutputTest, DiscardRemovesAStagedFileAndToleratesNone) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());

  const QString staged = MakeSafeOutputTempPath(temp_dir.path() + "/out.txt");
  EXPECT_TRUE(DiscardSafeOutput(staged));  // nothing written yet
  ASSERT_TRUE(WriteFile(staged, QByteArray("plain")));
  EXPECT_TRUE(DiscardSafeOutput(staged));
  EXPECT_FALSE(QFileInfo::exists(staged));
  EXPECT_TRUE(DiscardSafeOutput({}));
}

TEST(IOUtilsSafeOutputTest, DiscardRemovesALinkWithoutFollowingIt) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());

  const QString victim = temp_dir.path() + "/victim";
  ASSERT_TRUE(QDir().mkpath(victim));
  ASSERT_TRUE(WriteFile(victim + "/keep.txt", QByteArray("keep")));

  const QString staged = MakeSafeOutputTempPath(temp_dir.path() + "/out");
  ASSERT_TRUE(QFile::link(victim, staged));

  EXPECT_TRUE(DiscardSafeOutput(staged));
  EXPECT_FALSE(QFileInfo(staged).isSymLink());
  EXPECT_TRUE(QFileInfo::exists(victim + "/keep.txt"));
}

TEST(IOUtilsSafeOutputTest, WorkDirIsRemovedOnlyOnceItIsEmpty) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());

  const QString final_path = temp_dir.path() + "/report.txt.gpg";
  const QString staged = MakeSafeOutputTempPath(final_path);
  const QString work_dir = QFileInfo(staged).absolutePath();
  ASSERT_TRUE(WriteFile(staged, QByteArray("ciphertext")));

  // A staged file still in the directory means the operation left something
  // behind — keep it rather than deleting the evidence.
  RemoveSafeOutputWorkDir(staged);
  EXPECT_TRUE(QFileInfo::exists(work_dir));

  ASSERT_TRUE(QFile::remove(staged));
  RemoveSafeOutputWorkDir(staged);
  EXPECT_FALSE(QFileInfo::exists(work_dir));
}

TEST(IOUtilsSafeOutputTest, RemoveWorkDirIgnoresPathsItDidNotStage) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());

  const QString foreign = temp_dir.path() + "/plain.txt";
  ASSERT_TRUE(WriteFile(foreign, QByteArray("data")));

  RemoveSafeOutputWorkDir(foreign);
  RemoveSafeOutputWorkDir({});

  EXPECT_TRUE(QFileInfo::exists(temp_dir.path()));
  EXPECT_TRUE(QFileInfo::exists(foreign));
}

// -----------------------------------------------------------------------------
// Tree walks that never go through a link: removal, making a tree removable,
// and measuring it.
// -----------------------------------------------------------------------------

namespace {

constexpr auto kReadOnlyDir = QFileDevice::ReadOwner | QFileDevice::ExeOwner;

#ifdef Q_OS_WIN
// A junction, made the way a user or an installer would make one.
auto MakeJunction(const QString& link, const QString& target) -> bool {
  QProcess mklink;
  mklink.start("cmd.exe", {"/c", "mklink", "/J", QDir::toNativeSeparators(link),
                           QDir::toNativeSeparators(target)});
  return mklink.waitForFinished(10000) && mklink.exitCode() == 0 &&
         QFileInfo(link).isJunction();
}
#endif

}  // namespace

TEST(IOUtilsTreeWalkTest, RemoveTreeWithoutFollowingLinksLeavesTargetsAlone) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  const auto tree = temp_dir.path() + "/tree";
  const auto outside = temp_dir.path() + "/outside";
  ASSERT_TRUE(QDir().mkpath(tree + "/a/b"));
  ASSERT_TRUE(QDir().mkpath(outside));
  WriteTempFile(tree + "/a/b", "inner", "inner");
  const auto sentinel = WriteTempFile(outside, "sentinel", "outside");

  // Read-only on the far side of the link: making the tree removable must not
  // reach through it.
  QFile::setPermissions(sentinel, QFileDevice::ReadOwner);
  QFile::setPermissions(outside, kReadOnlyDir);
  const auto outside_mode = QFile::permissions(outside);
  const auto sentinel_mode = QFile::permissions(sentinel);

  ASSERT_TRUE(QFile::link(outside, tree + "/a/to-outside"));
  ASSERT_TRUE(QFile::link(sentinel, tree + "/a/b/to-file"));
  QFile::setPermissions(tree + "/a/b", kReadOnlyDir);
  QFile::setPermissions(tree + "/a", kReadOnlyDir);

  EXPECT_TRUE(RemoveTreeWithoutFollowingLinks(tree).isEmpty());
  EXPECT_FALSE(QFileInfo::exists(tree));

  EXPECT_TRUE(QFileInfo::exists(sentinel));
  EXPECT_EQ(QFile::permissions(outside), outside_mode);
  EXPECT_EQ(QFile::permissions(sentinel), sentinel_mode);

  QFile::setPermissions(outside, outside_mode | QFileDevice::WriteOwner);
}

TEST(IOUtilsTreeWalkTest,
     RemoveTreeWithoutFollowingLinksOnALinkRemovesTheLink) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  const auto outside = temp_dir.path() + "/outside";
  ASSERT_TRUE(QDir().mkpath(outside));
  WriteTempFile(outside, "keep", "keep");
  ASSERT_TRUE(QFile::link(outside, temp_dir.path() + "/link"));

  EXPECT_TRUE(
      RemoveTreeWithoutFollowingLinks(temp_dir.path() + "/link").isEmpty());
  EXPECT_FALSE(QFileInfo(temp_dir.path() + "/link").isSymLink());
  EXPECT_TRUE(QFileInfo::exists(outside + "/keep"));

  EXPECT_TRUE(
      RemoveTreeWithoutFollowingLinks(temp_dir.path() + "/missing").isEmpty());
}

TEST(IOUtilsTreeWalkTest, MakingAStagedTreeRemovableNeverReachesThroughALink) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  const auto outside = temp_dir.path() + "/outside";
  ASSERT_TRUE(QDir().mkpath(outside));
  QFile::setPermissions(outside, kReadOnlyDir);
  const auto outside_mode = QFile::permissions(outside);

  // Read-only, so the first removal attempt fails and the tree is made
  // removable before the second.
  const auto staged = MakeSafeOutputTempPath(temp_dir.path() + "/out");
  ASSERT_TRUE(QDir().mkpath(staged + "/locked"));
  WriteTempFile(staged + "/locked", "plain", "text");
  ASSERT_TRUE(QFile::link(outside, staged + "/locked/to-outside"));
  QFile::setPermissions(staged + "/locked", kReadOnlyDir);

  EXPECT_TRUE(DiscardSafeOutput(staged));
  EXPECT_FALSE(QFileInfo::exists(staged));
  EXPECT_EQ(QFile::permissions(outside), outside_mode);

  QFile::setPermissions(outside, outside_mode | QFileDevice::WriteOwner);
}

TEST(IOUtilsTreeWalkTest, DirectorySizeCountsFilesButNotLinks) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  const auto tree = temp_dir.path() + "/tree";
  const auto outside = temp_dir.path() + "/outside";
  ASSERT_TRUE(QDir().mkpath(tree + "/sub"));
  ASSERT_TRUE(QDir().mkpath(outside));
  WriteTempFile(tree, "a", QByteArray(10, 'a'));
  WriteTempFile(tree + "/sub", "b", QByteArray(20, 'b'));
  WriteTempFile(outside, "big", QByteArray(1000, 'x'));

  ASSERT_TRUE(QFile::link(outside, tree + "/to-outside"));
  ASSERT_TRUE(QFile::link(outside + "/big", tree + "/to-big"));
  // A loop back up the tree.
  ASSERT_TRUE(QFile::link(tree, tree + "/sub/loop"));

  EXPECT_EQ(DirectorySize(tree), 30);
  EXPECT_EQ(DirectorySize(tree + "/to-outside"), 0);
  EXPECT_EQ(DirectorySize(tree + "/a"), 0);
  EXPECT_EQ(DirectorySize(temp_dir.path() + "/missing"), 0);
}

TEST(IOUtilsTreeWalkTest, DirectorySizeCountsAFileStillBeingWritten) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  WriteTempFile(temp_dir.path(), "closed", QByteArray(10, 'c'));
  // Like a key database's file, held open while it grows.
  QFile open(temp_dir.path() + "/open");
  ASSERT_TRUE(open.open(QIODevice::WriteOnly));
  ASSERT_EQ(open.write(QByteArray(5, 'o')), 5);
  ASSERT_TRUE(open.flush());
  open.close();
  ASSERT_TRUE(open.open(QIODevice::Append));
  ASSERT_EQ(open.write(QByteArray(4096, 'o')), 4096);
  ASSERT_TRUE(open.flush());

  EXPECT_EQ(DirectorySize(temp_dir.path()), 10 + 5 + 4096);
}

#ifdef Q_OS_WIN
TEST(IOUtilsTreeWalkTest, ANestedJunctionIsRemovedWithoutEnteringIt) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  const auto tree = temp_dir.path() + "/tree";
  const auto outside = temp_dir.path() + "/outside";
  ASSERT_TRUE(QDir().mkpath(tree + "/a"));
  ASSERT_TRUE(QDir().mkpath(outside));
  const auto sentinel = WriteTempFile(outside, "sentinel", "outside");
  QFile::setPermissions(sentinel, QFileDevice::ReadOwner);
  const auto sentinel_mode = QFile::permissions(sentinel);
  ASSERT_TRUE(MakeJunction(tree + "/a/junction", outside));

  EXPECT_EQ(DirectorySize(tree), 0);
  EXPECT_TRUE(RemoveTreeWithoutFollowingLinks(tree).isEmpty());
  EXPECT_FALSE(QFileInfo::exists(tree));
  EXPECT_TRUE(QFileInfo::exists(sentinel));
  EXPECT_EQ(QFile::permissions(sentinel), sentinel_mode);

  QFile::setPermissions(sentinel, sentinel_mode | QFileDevice::WriteOwner);
}
#endif

// A temp file holding data is made new, owner-only and whole: the temp
// directory may be shared with other users.
TEST(IOUtilsTempFileTest, TempDataFileIsOwnerOnlyAndHoldsTheData) {
  const auto path = CreateTempFileAndWriteData(GFBuffer(QString("payload")));
  ASSERT_FALSE(path.isEmpty());
  QByteArray read;
  EXPECT_TRUE(ReadFile(path, read));
  EXPECT_EQ(read, QByteArray("payload"));
#ifndef _WIN32
  EXPECT_EQ(QFile::permissions(path) &
                (QFileDevice::ReadGroup | QFileDevice::ReadOther |
                 QFileDevice::WriteGroup | QFileDevice::WriteOther),
            QFileDevice::Permissions());
#endif
  EXPECT_NE(CreateTempFileAndWriteData(QString("x")), path);
  QFile::remove(path);
}

// Reading something that opens but cannot be read is a failure, not an empty
// file.
TEST(IOUtilsTempFileTest, ReadFileOfADirectoryFails) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  QByteArray data("stale");
  EXPECT_FALSE(ReadFile(temp_dir.path(), data));
  EXPECT_TRUE(data.isEmpty());
}

// WriteFile replaces a file through a staged copy and leaves nothing beside
// it.
TEST(IOUtilsTempFileTest, WriteFileReplacesTheWholeFile) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  const auto path = WriteTempFile(temp_dir.path(), "out.txt", "a longer old");
  ASSERT_TRUE(WriteFile(path, "new"));
  QByteArray read;
  ASSERT_TRUE(ReadFile(path, read));
  EXPECT_EQ(read, QByteArray("new"));
  EXPECT_EQ(QDir(temp_dir.path())
                .entryList(QDir::Files | QDir::Hidden | QDir::NoDotAndDotDot)
                .size(),
            1);
}

namespace {

/// What a FileReadTask reported, written from the runner thread.
struct FileReadOutcome {
  std::atomic<bool> ended{false};
  std::atomic<bool> failed{false};
  std::atomic<bool> destroyed{false};
  std::atomic<int> bytes{0};
};

/// Run a FileReadTask on @p path, asking for each next chunk at once, and
/// wait up to 10 s for it to be destroyed.
auto ReadWithFileReadTask(const QString& path)
    -> std::shared_ptr<FileReadOutcome> {
  auto outcome = std::make_shared<FileReadOutcome>();
  auto* task = new Thread::FileReadTask(path);
  QObject::connect(
      task, &Thread::FileReadTask::SignalFileBytesRead, task,
      [outcome, task](const QByteArray& bytes) {
        outcome->bytes += static_cast<int>(bytes.size());
        emit task->SignalFileBytesReadNext();
      },
      Qt::DirectConnection);
  QObject::connect(
      task, &Thread::FileReadTask::SignalFileBytesReadEnd, task,
      [outcome]() { outcome->ended = true; }, Qt::DirectConnection);
  QObject::connect(
      task, &Thread::FileReadTask::SignalFileReadFailed, task,
      [outcome]() { outcome->failed = true; }, Qt::DirectConnection);
  QObject::connect(task, &QObject::destroyed,
                   [outcome]() { outcome->destroyed = true; });

  Thread::TaskRunnerGetter::GetInstance()
      .GetTaskRunner(Thread::TaskRunnerGetter::kTaskRunnerType_IO)
      ->PostTask(task);

  PollUntil([&] { return outcome->destroyed.load(); }, 10000);
  return outcome;
}

}  // namespace

TEST(FileReadTaskTest, ReadsTheWholeFileAndEnds) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  const auto path =
      WriteTempFile(temp_dir.path(), "big.txt", QByteArray(20000, 'x'));

  const auto outcome = ReadWithFileReadTask(path);
  EXPECT_TRUE(outcome->destroyed.load());
  EXPECT_TRUE(outcome->ended.load());
  EXPECT_FALSE(outcome->failed.load());
  EXPECT_EQ(outcome->bytes.load(), 20000);
}

// A path that is not a file reads as empty, and the task still ends: it used
// to stay alive for good, holding its runner slot.
TEST(FileReadTaskTest, ADirectoryReadsAsEmptyAndTheTaskEnds) {
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());

  const auto outcome = ReadWithFileReadTask(temp_dir.path());
  EXPECT_TRUE(outcome->destroyed.load());
  EXPECT_TRUE(outcome->ended.load());
  EXPECT_FALSE(outcome->failed.load());
}

#ifndef _WIN32
// A file that cannot be opened is reported as a failure, not as an empty
// file the editor would then show (and save) as empty, and the task ends.
TEST(FileReadTaskTest, AnUnreadableFileFailsAndTheTaskEnds) {
  if (::geteuid() == 0) GTEST_SKIP() << "root reads any file";
  QTemporaryDir temp_dir;
  ASSERT_TRUE(temp_dir.isValid());
  const auto path = WriteTempFile(temp_dir.path(), "locked.txt", "secret");
  ASSERT_TRUE(QFile::setPermissions(path, QFileDevice::Permissions()));

  const auto outcome = ReadWithFileReadTask(path);
  QFile::setPermissions(path, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
  EXPECT_TRUE(outcome->destroyed.load());
  EXPECT_TRUE(outcome->failed.load());
  EXPECT_FALSE(outcome->ended.load());
  EXPECT_EQ(outcome->bytes.load(), 0);
}
#endif

// A task that holds its own life cycle and throws in Run() is still ended:
// nothing else would ever end it.
TEST(TaskLifeCycleTest, AHeldTaskThatThrowsStillEnds) {
  class ThrowingTask : public Thread::Task {
   public:
    ThrowingTask() : Task("throwing_task") { HoldOnLifeCycle(true); }
    auto Run() -> int override { throw std::runtime_error("boom"); }
  };

  auto destroyed = std::make_shared<std::atomic<bool>>(false);
  auto* task = new ThrowingTask();
  QObject::connect(task, &QObject::destroyed,
                   [destroyed]() { *destroyed = true; });
  Thread::TaskRunnerGetter::GetInstance()
      .GetTaskRunner(Thread::TaskRunnerGetter::kTaskRunnerType_IO)
      ->PostTask(task);

  PollUntil([&] { return destroyed->load(); }, 10000);
  EXPECT_TRUE(destroyed->load());
}

// A subclass task (Task(QString)) ignored DeliverCallbacksToThisThread and
// always ended on the application's thread.
TEST(TaskLifeCycleTest, ASubclassTaskEndsWhereItWasAskedFor) {
  class NamedTask : public Thread::Task {
   public:
    NamedTask() : Task("named_task") {}
    auto Run() -> int override { return 0; }
  };

  auto ended_on = std::make_shared<std::atomic<QThread*>>(nullptr);
  Thread::Task* task = nullptr;
  {
    const Thread::DeliverCallbacksToThisThread here;
    task = new NamedTask();
  }
  QObject::connect(task, &Thread::Task::SignalTaskEnd,
                   [ended_on]() { ended_on->store(QThread::currentThread()); });
  QEventLoop loop;
  QObject::connect(task, &Thread::Task::SignalTaskEnd, &loop, &QEventLoop::quit,
                   Qt::QueuedConnection);
  QTimer::singleShot(10000, &loop, &QEventLoop::quit);
  Thread::TaskRunnerGetter::GetInstance()
      .GetTaskRunner(Thread::TaskRunnerGetter::kTaskRunnerType_IO)
      ->PostTask(task);
  loop.exec();

  EXPECT_EQ(ended_on->load(), QThread::currentThread());
}

// A task that holds its life cycle may end on two paths at once (it finished,
// and it was stopped from outside). Only the first end counts: the second
// would run the callback again and reach the task after it was deleted.
TEST(TaskLifeCycleTest, AHeldTaskThatEndsTwiceEndsOnce) {
  struct Seen {
    std::atomic<int> callbacks{0};
    std::atomic<int> rtn{Thread::Task::kInitialRTN};
    std::atomic<bool> destroyed{false};
  };
  class TwiceEndingTask : public Thread::Task {
   public:
    explicit TwiceEndingTask(Thread::Task::TaskCallback callback)
        : Task({}, "twice_ending_task", nullptr, std::move(callback)) {
      HoldOnLifeCycle(true);
    }
    auto Run() -> int override {
      emit SignalTaskShouldEnd(0);
      emit SignalTaskShouldEnd(1);
      return 0;
    }
  };

  auto seen = std::make_shared<Seen>();
  auto* task = new TwiceEndingTask([seen](int rtn, const DataObjectPtr&) {
    seen->rtn = rtn;
    ++seen->callbacks;
  });
  QObject::connect(task, &QObject::destroyed,
                   [seen]() { seen->destroyed = true; });
  Thread::TaskRunnerGetter::GetInstance()
      .GetTaskRunner(Thread::TaskRunnerGetter::kTaskRunnerType_IO)
      ->PostTask(task);

  PollUntil([&] { return seen->destroyed.load(); }, 10000);
  // Room for a second end, had it been delivered.
  PollUntil([] { return false; }, 200);
  EXPECT_TRUE(seen->destroyed.load());
  EXPECT_EQ(seen->callbacks.load(), 1);
  EXPECT_EQ(seen->rtn.load(), 0);
}

// Cancel drops a task that has not started: its runnable never runs and its
// callback is never called. Once started, Cancel leaves it alone, and it ends
// through its callback as usual.
TEST(TaskLifeCycleTest, CancelOnlyDropsATaskThatHasNotStarted) {
  struct Seen {
    std::atomic<int> runs{0};
    std::atomic<int> callbacks{0};
    std::atomic<bool> destroyed{false};
  };
  auto runner = Thread::TaskRunnerGetter::GetInstance().GetTaskRunner(
      Thread::TaskRunnerGetter::kTaskRunnerType_IO);

  auto dropped = std::make_shared<Seen>();
  auto handler = runner->RegisterTask(
      "dropped",
      [dropped](const DataObjectPtr&) {
        ++dropped->runs;
        return 0;
      },
      [dropped](int, const DataObjectPtr&) { ++dropped->callbacks; }, nullptr);
  QObject::connect(handler.GetTask(), &QObject::destroyed,
                   [dropped]() { dropped->destroyed = true; });
  handler.Cancel();

  auto kept = std::make_shared<Seen>();
  auto started = runner->RegisterTask(
      "kept",
      [kept](const DataObjectPtr&) {
        ++kept->runs;
        return 0;
      },
      [kept](int, const DataObjectPtr&) { ++kept->callbacks; }, nullptr);
  QObject::connect(started.GetTask(), &QObject::destroyed,
                   [kept]() { kept->destroyed = true; });
  started.Start();
  started.Cancel();  // already started: left alone

  PollUntil([&] { return dropped->destroyed.load() && kept->destroyed.load(); },
            10000);
  EXPECT_TRUE(dropped->destroyed.load());
  EXPECT_EQ(dropped->runs.load(), 0);
  EXPECT_EQ(dropped->callbacks.load(), 0);
  EXPECT_TRUE(kept->destroyed.load());
  EXPECT_EQ(kept->runs.load(), 1);
  EXPECT_EQ(kept->callbacks.load(), 1);
}

// Every slot connected to SignalTaskEnd runs, the late ones too. The task was
// deleted on its runner thread as soon as the first connection, its own
// deleteLater, was queued; a slot after a slow one then found the task gone
// and was skipped (a key database refresh that never finished).
TEST(TaskLifeCycleTest, EverySlotOnTheEndRunsBeforeTheTaskIsDeleted) {
  struct Seen {
    std::atomic<bool> slow{false};
    std::atomic<bool> late{false};
    std::atomic<bool> destroyed{false};
  };
  auto seen = std::make_shared<Seen>();

  auto* task = new Thread::Task([](const DataObjectPtr&) { return 0; },
                                "end_slots_task");
  auto* main_thread_receiver = QCoreApplication::instance();
  QObject::connect(task, &Thread::Task::SignalTaskEnd, main_thread_receiver,
                   [seen]() {
                     std::this_thread::sleep_for(std::chrono::milliseconds(50));
                     seen->slow = true;
                   });
  QObject::connect(task, &Thread::Task::SignalTaskEnd, main_thread_receiver,
                   [seen]() { seen->late = true; });
  QObject::connect(task, &QObject::destroyed,
                   [seen]() { seen->destroyed = true; });
  Thread::TaskRunnerGetter::GetInstance()
      .GetTaskRunner(Thread::TaskRunnerGetter::kTaskRunnerType_IO)
      ->PostTask(task);

  for (int waited = 0; !seen->destroyed.load() && waited < 10000; ++waited) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  EXPECT_TRUE(seen->destroyed.load());
  EXPECT_TRUE(seen->slow.load());
  EXPECT_TRUE(seen->late.load());
}

}  // namespace GpgFrontend::Test
