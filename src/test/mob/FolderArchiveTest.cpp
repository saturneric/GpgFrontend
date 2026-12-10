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

#include <QDir>
#include <QFile>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <algorithm>
#include <atomic>

#include "MobileTest.h"
#include "core/function/ArchiveFileOperator.h"
#include "files/FolderArchive.h"
#include "plat/common/PlatformFolder.h"

namespace GpgFrontend::Test::Mobile {

using GpgFrontend::Mobile::ArchivePaths;
using GpgFrontend::Mobile::DescribeArchiveRefusal;
using GpgFrontend::Mobile::ExtractArchiveToFolder;
using GpgFrontend::Mobile::FolderArchiveFormat;
using GpgFrontend::Mobile::FolderArchiveFormatNamed;
using GpgFrontend::Mobile::FolderArchiveSuffix;
using GpgFrontend::Mobile::LooksLikeFolderArchive;
using GpgFrontend::Mobile::LooksLikeTarArchive;
using GpgFrontend::Mobile::LooksLikeZipArchive;
using GpgFrontend::Mobile::PackFolderTree;

namespace {

void Write(const QString& path, const QByteArray& content) {
  QDir().mkpath(QFileInfo(path).absolutePath());
  QFile file(path);
  ASSERT_TRUE(file.open(QIODevice::WriteOnly));
  file.write(content);
}

auto Node(const QString& path, bool folder = false) -> FolderNode {
  return {path, QUrl(), folder, 0};
}

/// An archive at @p path whose one entry is named @p name, as a hostile
/// one would be: written as given, nothing checked. TAR unless @p format says.
void HostileArchive(const QString& path, const QString& name,
                    ArchiveFormat format = ArchiveFormat::kPAX_RESTRICTED) {
  QFile out(path);
  ASSERT_TRUE(out.open(QIODevice::WriteOnly));
  bool given = false;
  const auto status = ArchiveFileOperator::NewArchiveFromMembersToSink(
      [&given, &name](ArchiveMemberEntry& member) {
        if (given) return false;
        given = true;
        member.relative_path = name;
        member.bytes = GFBuffer(QByteArray("escaped"));
        return true;
      },
      [&out](const char* data, qint64 size) {
        return out.write(data, size) == size;
      },
      ArchiveCompression::kNONE, format);
  ASSERT_EQ(status, 0);
}

}  // namespace

// What a folder's documents are called in its archive: safe components,
// never a name twice (nor twice but for case), a renamed folder's files
// under its new name.
TEST(FolderArchiveTest, EachDocumentHasASafeAndDistinctPath) {
  const auto paths = ArchivePaths({
      Node("Docs", true),
      Node("docs", true),
      Node("docs/a.txt"),
      Node("Docs/A.txt"),
      Node("Docs/a.txt"),
      Node(".."),
      Node("."),
      Node(QStringLiteral("bad\x01name\\x")),
  });
  ASSERT_TRUE(paths.has_value());
  EXPECT_EQ(*paths,
            (QStringList{"Docs", "docs (2)", "docs (2)/a.txt", "Docs/A.txt",
                         "Docs/a (2).txt", "_", "_ (2)", "badname_x"}));
  // A file whose folder never came first: not placed anywhere.
  EXPECT_FALSE(ArchivePaths({Node("nowhere/a.txt")}).has_value());
}

// Packing that is stopped leaves no archive; a folder whose listing was cut
// short is not packed as if it were whole.
TEST(FolderArchiveTest, AStoppedOrPartialPackLeavesNothing) {
  QTemporaryDir dir;
  Write(dir.filePath("in/a.txt"), "a");
  const auto tree = FolderTreeOf(QUrl::fromLocalFile(dir.filePath("in")));
  ASSERT_TRUE(tree.has_value());
  const auto to = dir.filePath("out.tar");

  std::atomic_bool stop{true};
  auto result =
      PackFolderTree(*tree, to, FolderArchiveFormat::kTar, 1 << 20, stop);
  EXPECT_FALSE(result.ok);
  EXPECT_TRUE(result.cancelled);
  EXPECT_FALSE(QFile::exists(to));

  auto partial = *tree;
  partial.truncated = true;
  stop = false;
  result =
      PackFolderTree(partial, to, FolderArchiveFormat::kTar, 1 << 20, stop);
  EXPECT_FALSE(result.ok);
  EXPECT_TRUE(result.too_large);
  EXPECT_FALSE(QFile::exists(to));

  // More than it may come to: refused, nothing kept.
  result = PackFolderTree(*tree, to, FolderArchiveFormat::kTar, 100, stop);
  EXPECT_FALSE(result.ok);
  EXPECT_TRUE(result.too_large);
  EXPECT_FALSE(QFile::exists(to));

  result = PackFolderTree(*tree, to, FolderArchiveFormat::kTar, 1 << 20, stop);
  EXPECT_TRUE(result.ok);
  EXPECT_TRUE(LooksLikeTarArchive(to));
}

// An archive that would write outside its folder, or holds a link, is
// refused whole: nothing at all lands in the destination.
TEST(FolderArchiveTest, AnUnsafeArchiveExtractsNothing) {
  QTemporaryDir dir;
  const auto destination = QUrl::fromLocalFile(dir.filePath("dest"));
  ASSERT_TRUE(QDir().mkpath(dir.filePath("dest")));
  std::atomic_bool stop{false};

  for (const auto format :
       {ArchiveFormat::kPAX_RESTRICTED, ArchiveFormat::kZIP}) {
    for (const auto* name :
         {"../escaped.txt", "/abs/escaped.txt", "a/../../escaped.txt"}) {
      const auto archive = dir.filePath("hostile.archive");
      HostileArchive(archive, QString::fromLatin1(name), format);
      const auto staging = dir.filePath("staging");
      const auto result = ExtractArchiveToFolder(archive, destination, "out",
                                                 staging, 1 << 20, stop);
      EXPECT_FALSE(result.ok) << name;
      EXPECT_FALSE(result.reason.isEmpty()) << name;
      // In the app's words, never the core's diagnosis of the entry.
      EXPECT_FALSE(result.reason.contains('"')) << result.reason.toStdString();
      if (QString::fromLatin1(name) == "../escaped.txt") {
        EXPECT_EQ(result.reason,
                  DescribeArchiveRefusal(ArchiveRefusal::kBAD_NAME));
      }
      EXPECT_TRUE(QDir(dir.filePath("dest")).isEmpty()) << name;
      EXPECT_FALSE(QFile::exists(dir.filePath("escaped.txt"))) << name;
      EXPECT_FALSE(QFile::exists(staging)) << name;
    }
  }

  // A link, made by the system's tar where there is one.
  const auto tar = QStandardPaths::findExecutable("tar");
  if (tar.isEmpty()) return;
  ASSERT_TRUE(QDir().mkpath(dir.filePath("linked")));
  ASSERT_TRUE(QFile::link("/etc/hostname", dir.filePath("linked/link")));
  QProcess process;
  process.setWorkingDirectory(dir.filePath("linked"));
  process.start(tar, {"-cf", dir.filePath("link.tar"), "link"});
  ASSERT_TRUE(process.waitForFinished(10000));
  const auto result =
      ExtractArchiveToFolder(dir.filePath("link.tar"), destination, "out",
                             dir.filePath("staging"), 1 << 20, stop);
  EXPECT_FALSE(result.ok);
  EXPECT_EQ(result.reason, DescribeArchiveRefusal(ArchiveRefusal::kLINK));
  EXPECT_TRUE(QDir(dir.filePath("dest")).isEmpty());
}

// Stopped, an extraction stops while it unpacks: it says it was stopped,
// not that the archive was refused for what comes later in it, and leaves
// nothing.
TEST(FolderArchiveTest, AStoppedExtractionStopsAsItUnpacks) {
  QTemporaryDir dir;
  const auto archive = dir.filePath("twice.tar");
  {
    QFile out(archive);
    ASSERT_TRUE(out.open(QIODevice::WriteOnly));
    int given = 0;
    // The second entry is refused (a name twice), once the first is out.
    const auto status = ArchiveFileOperator::NewArchiveFromMembersToSink(
        [&given](ArchiveMemberEntry& member) {
          if (given == 2) return false;
          ++given;
          member.relative_path = QStringLiteral("a.txt");
          member.bytes = GFBuffer(QByteArray(4096, 'a'));
          return true;
        },
        [&out](const char* data, qint64 size) {
          return out.write(data, size) == size;
        },
        ArchiveCompression::kNONE, ArchiveFormat::kPAX_RESTRICTED);
    ASSERT_EQ(status, 0);
  }
  ASSERT_TRUE(QDir().mkpath(dir.filePath("dest")));
  const auto destination = QUrl::fromLocalFile(dir.filePath("dest"));
  const auto staging = dir.filePath("staging");

  std::atomic_bool stop{false};
  auto result = ExtractArchiveToFolder(archive, destination, "out", staging,
                                       1 << 20, stop);
  EXPECT_FALSE(result.cancelled);
  EXPECT_EQ(result.reason, DescribeArchiveRefusal(ArchiveRefusal::kNAME_TWICE));

  stop = true;
  result = ExtractArchiveToFolder(archive, destination, "out", staging, 1 << 20,
                                  stop);
  EXPECT_FALSE(result.ok);
  EXPECT_TRUE(result.cancelled);
  EXPECT_TRUE(result.reason.isEmpty()) << result.reason.toStdString();
  EXPECT_TRUE(QDir(dir.filePath("dest")).isEmpty());
  EXPECT_FALSE(QFile::exists(staging));
}

// The unpacking is shown too, not only the copy over: the first half of the
// way, then the copy the second, never going back.
TEST(FolderArchiveTest, AnExtractionShowsHowFarItIsInBothPasses) {
  QTemporaryDir dir;
  const auto archive = dir.filePath("large.tar");
  {
    QFile out(archive);
    ASSERT_TRUE(out.open(QIODevice::WriteOnly));
    bool given = false;
    const auto status = ArchiveFileOperator::NewArchiveFromMembersToSink(
        [&given](ArchiveMemberEntry& member) {
          if (given) return false;
          given = true;
          member.relative_path = QStringLiteral("large.bin");
          member.bytes = GFBuffer(QByteArray(3 * 1024 * 1024, 'l'));
          return true;
        },
        [&out](const char* data, qint64 size) {
          return out.write(data, size) == size;
        },
        ArchiveCompression::kNONE, ArchiveFormat::kPAX_RESTRICTED);
    ASSERT_EQ(status, 0);
  }
  ASSERT_TRUE(QDir().mkpath(dir.filePath("dest")));
  const auto destination = QUrl::fromLocalFile(dir.filePath("dest"));

  QList<double> shares;
  std::atomic_bool stop{false};
  const auto result = ExtractArchiveToFolder(
      archive, destination, "out", dir.filePath("staging"), 16 << 20, stop,
      [&shares](qint64 done, qint64 total) {
        ASSERT_GT(total, 0);
        shares.append(static_cast<double>(done) / static_cast<double>(total));
      });
  ASSERT_TRUE(result.ok) << result.reason.toStdString();
  EXPECT_EQ(result.files, 1);

  ASSERT_FALSE(shares.isEmpty());
  EXPECT_LT(shares.front(), 0.5);  // heard while it unpacks
  EXPECT_TRUE(shares.contains(0.5));
  EXPECT_GT(shares.back(), 0.5);  // and while it is copied over
  EXPECT_LE(shares.back(), 1.0);
  EXPECT_TRUE(std::is_sorted(shares.begin(), shares.end()));
}

// What is not a TAR archive is not taken for one, whatever it is called.
TEST(FolderArchiveTest, OnlyATarHeaderMakesAnArchive) {
  QTemporaryDir dir;
  Write(dir.filePath("plain.tar"), QByteArray(2048, 'x'));
  Write(dir.filePath("short.tar"), "tiny");
  Write(dir.filePath("zeros.tar"), QByteArray(1024, '\0'));
  EXPECT_FALSE(LooksLikeTarArchive(dir.filePath("plain.tar")));
  EXPECT_FALSE(LooksLikeTarArchive(dir.filePath("short.tar")));
  EXPECT_FALSE(LooksLikeTarArchive(dir.filePath("zeros.tar")));
  EXPECT_FALSE(LooksLikeTarArchive(dir.filePath("missing.tar")));
  // A real one, under any name.
  HostileArchive(dir.filePath("real.bin"), "fine.txt");
  EXPECT_TRUE(LooksLikeTarArchive(dir.filePath("real.bin")));
}

// The phone packs a folder into a ZIP by default: deflated, names as they
// were, empty folders kept, and it extracts back to the same tree.
TEST(FolderArchiveTest, AFolderPacksIntoAZipThatExtractsBack) {
  QTemporaryDir dir;
  Write(dir.filePath("in/notes/a.txt"),
        QByteArray("same line\n").repeated(500));
  Write(dir.filePath("in/Grüße/写真.txt"), "unicode");
  ASSERT_TRUE(QDir().mkpath(dir.filePath("in/empty")));
  const auto tree = FolderTreeOf(QUrl::fromLocalFile(dir.filePath("in")));
  ASSERT_TRUE(tree.has_value());

  const auto zip = dir.filePath("out.zip");
  std::atomic_bool stop{false};
  const auto packed =
      PackFolderTree(*tree, zip, FolderArchiveFormat::kZip, 1 << 20, stop);
  ASSERT_TRUE(packed.ok);
  EXPECT_TRUE(LooksLikeZipArchive(zip));
  EXPECT_FALSE(LooksLikeTarArchive(zip));
  EXPECT_TRUE(LooksLikeFolderArchive(zip));
  // Deflated: the repeated text takes far less than its 5000 bytes.
  EXPECT_LT(QFileInfo(zip).size(), 5000 + 10240);

  ASSERT_TRUE(QDir().mkpath(dir.filePath("dest")));
  const auto result =
      ExtractArchiveToFolder(zip, QUrl::fromLocalFile(dir.filePath("dest")),
                             "in", dir.filePath("staging"), 1 << 20, stop);
  ASSERT_TRUE(result.ok) << result.reason.toStdString();
  EXPECT_EQ(result.files, 2);
  QFile back(dir.filePath("dest/in/Grüße/写真.txt"));
  ASSERT_TRUE(back.open(QIODevice::ReadOnly));
  EXPECT_EQ(back.readAll(), QByteArray("unicode"));
  EXPECT_TRUE(QDir(dir.filePath("dest/in/empty")).exists());
}

// Only the start of a zip makes one: a local file header, or the end record
// of an empty one.
TEST(FolderArchiveTest, OnlyAZipHeaderMakesAZip) {
  QTemporaryDir dir;
  Write(dir.filePath("fake.zip"), "PK but nothing else");
  Write(dir.filePath("empty.bin"),
        QByteArray("PK\x05\x06", 4) + QByteArray(18, '\0'));
  EXPECT_FALSE(LooksLikeZipArchive(dir.filePath("fake.zip")));
  EXPECT_FALSE(LooksLikeZipArchive(dir.filePath("missing.zip")));
  EXPECT_TRUE(LooksLikeZipArchive(dir.filePath("empty.bin")));
  HostileArchive(dir.filePath("real.bin"), "fine.txt", ArchiveFormat::kZIP);
  EXPECT_TRUE(LooksLikeZipArchive(dir.filePath("real.bin")));
  EXPECT_TRUE(LooksLikeFolderArchive(dir.filePath("real.bin")));
}

// What Settings stores names the format; anything unknown is ZIP.
TEST(FolderArchiveTest, AFormatIsKnownByItsName) {
  EXPECT_EQ(FolderArchiveFormatNamed("tar"), FolderArchiveFormat::kTar);
  EXPECT_EQ(FolderArchiveFormatNamed("TAR"), FolderArchiveFormat::kTar);
  EXPECT_EQ(FolderArchiveFormatNamed("zip"), FolderArchiveFormat::kZip);
  EXPECT_EQ(FolderArchiveFormatNamed("rar"), FolderArchiveFormat::kZip);
  EXPECT_EQ(FolderArchiveSuffix(FolderArchiveFormat::kZip), "zip");
  EXPECT_EQ(FolderArchiveSuffix(FolderArchiveFormat::kTar), "tar");
}

// A folder's tree, as the desktop lists one: a folder before what is in it,
// empty folders too, sizes from the files.
TEST(FolderArchiveTest, AFolderTreeListsAFolderBeforeItsContents) {
  QTemporaryDir dir;
  Write(dir.filePath("Top/b/c/deep.txt"), "deep");
  Write(dir.filePath("Top/a.txt"), "aa");
  ASSERT_TRUE(QDir().mkpath(dir.filePath("Top/empty")));
  const auto tree = FolderTreeOf(QUrl::fromLocalFile(dir.filePath("Top")));
  ASSERT_TRUE(tree.has_value());
  EXPECT_EQ(tree->name, "Top");
  EXPECT_FALSE(tree->truncated);
  QStringList paths;
  for (const auto& node : tree->nodes) {
    paths << node.path;
    if (node.path == "a.txt") EXPECT_EQ(node.size, 2);
  }
  EXPECT_EQ(paths, (QStringList{"a.txt", "b", "empty", "b/c", "b/c/deep.txt"}));
  EXPECT_FALSE(FolderTreeOf(QUrl::fromLocalFile(dir.filePath("none"))));
}

}  // namespace GpgFrontend::Test::Mobile
