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

#include <QTemporaryDir>

#include "shell/rules/FolderBatchRules.h"

namespace GpgFrontend::Test {

using Shell::FolderBatchOutputRoot;
using Shell::FolderBatchSignedFolderOf;
using Shell::ScanFolderForBatch;

namespace {

void Touch(const QString& path, const QByteArray& content = "x") {
  QDir().mkpath(QFileInfo(path).absolutePath());
  QFile f(path);
  ASSERT_TRUE(f.open(QIODevice::WriteOnly)) << path.toStdString();
  f.write(content);
}

auto Inputs(const Shell::FolderBatchScan& scan, const QString& base)
    -> QStringList {
  QStringList out;
  for (const auto& item : scan.items) {
    out.append(QDir(base).relativeFilePath(item.input));
  }
  return out;
}

auto Outputs(const Shell::FolderBatchScan& scan, const QString& base)
    -> QStringList {
  QStringList out;
  for (const auto& item : scan.items) {
    out.append(QDir(base).relativeFilePath(item.output));
  }
  return out;
}

}  // namespace

TEST(ShellFolderBatchRulesTest, ResultsGoToAFolderBesideNamedForWhatWasDone) {
  EXPECT_EQ(FolderBatchOutputRoot("/data/Photos", kENCRYPT),
            "/data/Photos (encrypted)");
  EXPECT_EQ(FolderBatchOutputRoot("/data/Photos/", kENCRYPT_SIGN),
            "/data/Photos (encrypted)");
  EXPECT_EQ(FolderBatchOutputRoot("/data/Photos", kSIGN),
            "/data/Photos (signatures)");
  // Decrypting an encrypted copy names the result after the original.
  EXPECT_EQ(FolderBatchOutputRoot("/data/Photos (encrypted)", kDECRYPT),
            "/data/Photos (decrypted)");
  // Never into the folder itself.
  EXPECT_EQ(FolderBatchOutputRoot("/data/Photos (encrypted)", kENCRYPT),
            "/data/Photos (encrypted) (encrypted)");
  // Verifying writes nothing; a root has no folder beside it.
  EXPECT_TRUE(FolderBatchOutputRoot("/data/Photos", kVERIFY).isEmpty());
  EXPECT_TRUE(FolderBatchOutputRoot("/", kENCRYPT).isEmpty());
}

TEST(ShellFolderBatchRulesTest, EncryptingListsEachFileAndMirrorsTheTree) {
  QTemporaryDir tmp;
  ASSERT_TRUE(tmp.isValid());
  const auto photos = tmp.path() + "/Photos";
  Touch(photos + "/b.txt", "bb");
  Touch(photos + "/a.jpg", "aaa");
  Touch(photos + "/sub/c.txt", "c");
  Touch(photos + "/sub/d.txt.gpg");  // already encrypted
  Touch(photos + "/.hidden");
  Touch(photos + "/.git/config");
  Touch(tmp.path() + "/Photos (encrypted)/a.jpg.gpg");  // done before
#ifndef Q_OS_WINDOWS
  ASSERT_TRUE(QFile::link(photos + "/a.jpg", photos + "/link.jpg"));
  ASSERT_TRUE(QFile::link(tmp.path(), photos + "/loop"));
#endif

  const auto scan = ScanFolderForBatch(photos, kENCRYPT, false, 1000);

  EXPECT_EQ(Inputs(scan, photos), (QStringList{"a.jpg", "b.txt", "sub/c.txt"}));
  EXPECT_EQ(Outputs(scan, tmp.path()),
            (QStringList{"Photos (encrypted)/a.jpg.gpg",
                         "Photos (encrypted)/b.txt.gpg",
                         "Photos (encrypted)/sub/c.txt.gpg"}));
  EXPECT_TRUE(scan.items.at(0).output_exists);
  EXPECT_FALSE(scan.items.at(1).output_exists);
  EXPECT_EQ(scan.total_bytes, 6);
  EXPECT_EQ(scan.skipped_other, 1);
  EXPECT_EQ(scan.skipped_hidden, 2);
#ifndef Q_OS_WINDOWS
  EXPECT_EQ(scan.skipped_links, 2);
#endif
  EXPECT_FALSE(scan.truncated);

  // Armored output is named so.
  const auto armored = ScanFolderForBatch(photos, kENCRYPT, true, 1000);
  EXPECT_TRUE(armored.items.at(0).output.endsWith("a.jpg.asc"));
}

TEST(ShellFolderBatchRulesTest, DecryptingTakesOnlyOpenPGPDataAndArchives) {
  QTemporaryDir tmp;
  ASSERT_TRUE(tmp.isValid());
  const auto enc = tmp.path() + "/Photos (encrypted)";
  Touch(enc + "/a.jpg.gpg");
  Touch(enc + "/notes.txt");
  Touch(enc + "/sub/b.txt.asc");
  Touch(enc + "/sub/album.tar.gpg");
  // A signature beside its data file is not a message.
  Touch(enc + "/y.txt");
  Touch(enc + "/y.txt.asc");

  const auto scan = ScanFolderForBatch(enc, kDECRYPT, false, 1000);

  EXPECT_EQ(Inputs(scan, enc),
            (QStringList{"a.jpg.gpg", "sub/album.tar.gpg", "sub/b.txt.asc"}));
  EXPECT_EQ(
      Outputs(scan, tmp.path()),
      (QStringList{"Photos (decrypted)/a.jpg", "Photos (decrypted)/sub/album",
                   "Photos (decrypted)/sub/b.txt"}));
  EXPECT_EQ(scan.skipped_other, 3);  // notes.txt, y.txt, y.txt.asc
}

TEST(ShellFolderBatchRulesTest, VerifyingPairsEachSignatureWithItsData) {
  QTemporaryDir tmp;
  ASSERT_TRUE(tmp.isValid());
  const auto photos = tmp.path() + "/Photos";
  const auto sigs = tmp.path() + "/Photos (signatures)";
  Touch(photos + "/a.jpg");
  Touch(photos + "/sub/c.txt");
  Touch(sigs + "/a.jpg.sig");      // data in the signed folder
  Touch(sigs + "/sub/c.txt.asc");  // the same, armored
  Touch(sigs + "/b.txt");          // data beside its signature
  Touch(sigs + "/b.txt.sig");
  Touch(sigs + "/orphan.sig");  // no data anywhere

  EXPECT_EQ(FolderBatchSignedFolderOf(sigs), QDir::cleanPath(photos));
  EXPECT_TRUE(FolderBatchSignedFolderOf(photos).isEmpty());

  const auto scan = ScanFolderForBatch(sigs, kVERIFY, false, 1000);

  EXPECT_EQ(Inputs(scan, sigs),
            (QStringList{"a.jpg.sig", "b.txt.sig", "sub/c.txt.asc"}));
  EXPECT_EQ(Outputs(scan, tmp.path()),
            (QStringList{"Photos/a.jpg", "Photos (signatures)/b.txt",
                         "Photos/sub/c.txt"}));
  EXPECT_TRUE(scan.output_root.isEmpty());
  // orphan.sig, and b.txt, which is data
  EXPECT_EQ(scan.skipped_other, 2);
}

TEST(ShellFolderBatchRulesTest, AScanStopsAtItsLimitAndWhenCancelled) {
  QTemporaryDir tmp;
  ASSERT_TRUE(tmp.isValid());
  const auto dir = tmp.path() + "/many";
  for (int i = 0; i < 600; ++i)
    Touch(dir + QString("/f%1.txt").arg(i, 4, 10, QChar('0')));

  const auto limited = ScanFolderForBatch(dir, kENCRYPT, false, 100);
  EXPECT_TRUE(limited.truncated);
  EXPECT_EQ(limited.items.size(), 100);

  int asked = 0;
  const auto stopped = ScanFolderForBatch(dir, kENCRYPT, false, 1000,
                                          [&]() { return ++asked >= 2; });
  EXPECT_TRUE(stopped.cancelled);
  EXPECT_LT(stopped.items.size(), 600);
}

}  // namespace GpgFrontend::Test
