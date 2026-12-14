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

using Shell::FileOperand;
using Shell::FileOperation;
using Shell::FolderBatchOperationAllowed;
using Shell::FolderBatchOutput;
using Shell::FolderBatchOutputRoot;
using Shell::FolderBatchSignedFolderOf;
using Shell::ScanSelectionForBatch;

namespace {

constexpr auto kBeside = FolderBatchOutput::kBeside;
constexpr auto kMirror = FolderBatchOutput::kMirror;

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

TEST(ShellFolderBatchRulesTest, AMirrorFolderIsNamedForWhatWasDone) {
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

TEST(ShellFolderBatchRulesTest, EncryptingPutsEachResultBesideItsFile) {
  QTemporaryDir tmp;
  ASSERT_TRUE(tmp.isValid());
  const auto photos = tmp.path() + "/Photos";
  Touch(photos + "/b.txt", "bb");
  Touch(photos + "/a.jpg", "aaa");
  Touch(photos + "/a.jpg.gpg");  // done before
  Touch(photos + "/sub/c.txt", "c");
  Touch(photos + "/sub/d.txt.gpg");  // already encrypted
  Touch(photos + "/.hidden");
  Touch(photos + "/.git/config");
#ifndef Q_OS_WINDOWS
  ASSERT_TRUE(QFile::link(photos + "/b.txt", photos + "/link.txt"));
  ASSERT_TRUE(QFile::link(tmp.path(), photos + "/loop"));
#endif

  const auto scan =
      ScanSelectionForBatch({photos}, kENCRYPT, false, kBeside, 1000);

  EXPECT_EQ(scan.folders, QStringList{QDir::cleanPath(photos)});
  EXPECT_TRUE(scan.output_roots.isEmpty());
  EXPECT_EQ(Inputs(scan, photos), (QStringList{"a.jpg", "b.txt", "sub/c.txt"}));
  EXPECT_EQ(Outputs(scan, photos),
            (QStringList{"a.jpg.gpg", "b.txt.gpg", "sub/c.txt.gpg"}));
  // A second run never takes its own results, and offers to skip the done.
  EXPECT_TRUE(scan.items.at(0).output_exists);
  EXPECT_FALSE(scan.items.at(1).output_exists);
  EXPECT_EQ(scan.total_bytes, 6);
  EXPECT_EQ(scan.skipped_other, 2);  // a.jpg.gpg, sub/d.txt.gpg
  EXPECT_EQ(scan.skipped_hidden, 2);
#ifndef Q_OS_WINDOWS
  EXPECT_EQ(scan.skipped_links, 2);
#endif
  EXPECT_FALSE(scan.truncated);

  // Armored output is named so.
  const auto armored =
      ScanSelectionForBatch({photos}, kENCRYPT, true, kBeside, 1000);
  EXPECT_TRUE(armored.items.at(0).output.endsWith("Photos/a.jpg.asc"));
}

// A folder batch takes symmetric encryption, but named each result
// "<file>.out", as no operation does.
TEST(ShellFolderBatchRulesTest,
     SymmetricEncryptionNamesItsResultsAsEncrypting) {
  QTemporaryDir tmp;
  ASSERT_TRUE(tmp.isValid());
  const auto photos = tmp.path() + "/Photos";
  Touch(photos + "/a.jpg");
  Touch(photos + "/sub/b.txt");

  const auto binary =
      ScanSelectionForBatch({photos}, kSYMMETRIC_ENCRYPT, false, kBeside, 1000);
  EXPECT_EQ(Outputs(binary, photos),
            (QStringList{"a.jpg.gpg", "sub/b.txt.gpg"}));

  const auto armored =
      ScanSelectionForBatch({photos}, kSYMMETRIC_ENCRYPT, true, kBeside, 1000);
  EXPECT_EQ(Outputs(armored, photos),
            (QStringList{"a.jpg.asc", "sub/b.txt.asc"}));

  EXPECT_EQ(FolderBatchOutputRoot(photos, kSYMMETRIC_ENCRYPT),
            QDir::cleanPath(photos) + " (encrypted)");
}

TEST(ShellFolderBatchRulesTest, InAMirrorTheResultsKeepTheirPlaceInTheTree) {
  QTemporaryDir tmp;
  ASSERT_TRUE(tmp.isValid());
  const auto photos = tmp.path() + "/Photos";
  Touch(photos + "/a.jpg");
  Touch(photos + "/sub/c.txt");
  Touch(tmp.path() + "/Photos (encrypted)/a.jpg.gpg");  // done before

  const auto scan =
      ScanSelectionForBatch({photos}, kENCRYPT, false, kMirror, 1000);

  EXPECT_EQ(scan.output_roots,
            QStringList{QDir::cleanPath(tmp.path() + "/Photos (encrypted)")});
  EXPECT_EQ(Outputs(scan, tmp.path()),
            (QStringList{"Photos (encrypted)/a.jpg.gpg",
                         "Photos (encrypted)/sub/c.txt.gpg"}));
  EXPECT_TRUE(scan.items.at(0).output_exists);

  // A root has nothing beside it: the scan stops there.
  const auto root = ScanSelectionForBatch({"/"}, kENCRYPT, false, kMirror, 10);
  EXPECT_EQ(root.no_output_root, "/");
  EXPECT_TRUE(root.items.isEmpty());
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

  const auto beside =
      ScanSelectionForBatch({enc}, kDECRYPT, false, kBeside, 1000);
  EXPECT_EQ(Inputs(beside, enc),
            (QStringList{"a.jpg.gpg", "sub/album.tar.gpg", "sub/b.txt.asc"}));
  EXPECT_EQ(Outputs(beside, enc),
            (QStringList{"a.jpg", "sub/album", "sub/b.txt"}));
  EXPECT_EQ(beside.skipped_other, 3);  // notes.txt, y.txt, y.txt.asc

  const auto mirror =
      ScanSelectionForBatch({enc}, kDECRYPT, false, kMirror, 1000);
  EXPECT_EQ(
      Outputs(mirror, tmp.path()),
      (QStringList{"Photos (decrypted)/a.jpg", "Photos (decrypted)/sub/album",
                   "Photos (decrypted)/sub/b.txt"}));
}

TEST(ShellFolderBatchRulesTest, VerifyingPairsEachSignatureWithItsData) {
  QTemporaryDir tmp;
  ASSERT_TRUE(tmp.isValid());
  const auto photos = tmp.path() + "/Photos";
  const auto sigs = tmp.path() + "/Photos (signatures)";
  Touch(photos + "/a.jpg");
  Touch(photos + "/sub/c.txt");
  Touch(photos + "/e.txt");
  Touch(photos + "/e.txt.sig");    // beside its data, in the signed folder
  Touch(sigs + "/a.jpg.sig");      // data in the signed folder
  Touch(sigs + "/sub/c.txt.asc");  // the same, armored
  Touch(sigs + "/b.txt");          // data beside its signature
  Touch(sigs + "/b.txt.sig");
  Touch(sigs + "/orphan.sig");  // no data anywhere

  EXPECT_EQ(FolderBatchSignedFolderOf(sigs), QDir::cleanPath(photos));
  EXPECT_TRUE(FolderBatchSignedFolderOf(photos).isEmpty());

  const auto scan =
      ScanSelectionForBatch({sigs}, kVERIFY, false, kBeside, 1000);

  EXPECT_EQ(Inputs(scan, sigs),
            (QStringList{"a.jpg.sig", "b.txt.sig", "sub/c.txt.asc"}));
  EXPECT_EQ(Outputs(scan, tmp.path()),
            (QStringList{"Photos/a.jpg", "Photos (signatures)/b.txt",
                         "Photos/sub/c.txt"}));
  EXPECT_TRUE(scan.output_roots.isEmpty());
  // orphan.sig, and b.txt, which is data
  EXPECT_EQ(scan.skipped_other, 2);

  // The same in the signed folder itself, and for a signature chosen alone.
  const auto in_place =
      ScanSelectionForBatch({photos}, kVERIFY, false, kBeside, 1000);
  EXPECT_EQ(Outputs(in_place, photos), QStringList{"e.txt"});
  const auto chosen = ScanSelectionForBatch({sigs + "/a.jpg.sig"}, kVERIFY,
                                            false, kBeside, 1000);
  EXPECT_EQ(Outputs(chosen, tmp.path()), QStringList{"Photos/a.jpg"});
}

TEST(ShellFolderBatchRulesTest, ASelectionOfFoldersAndFilesListsEachInputOnce) {
  QTemporaryDir tmp;
  ASSERT_TRUE(tmp.isValid());
  const auto photos = tmp.path() + "/Photos";
  const auto docs = tmp.path() + "/Docs";
  Touch(photos + "/a.jpg");
  Touch(photos + "/sub/c.txt");
  Touch(docs + "/d.txt");
  Touch(tmp.path() + "/report.pdf");
  Touch(tmp.path() + "/.chosen");  // hidden, but chosen itself

  const QStringList selection{photos,
                              photos + "/sub",
                              photos + "/a.jpg",
                              docs,
                              tmp.path() + "/report.pdf",
                              tmp.path() + "/.chosen"};
  for (const auto where : {kBeside, kMirror}) {
    const auto scan =
        ScanSelectionForBatch(selection, kSIGN, false, where, 1000);
    EXPECT_EQ(Inputs(scan, tmp.path()),
              (QStringList{"Photos/a.jpg", "Photos/sub/c.txt", "Docs/d.txt",
                           "report.pdf", ".chosen"}));
    // A file chosen itself has its result beside it, whatever the mode.
    EXPECT_EQ(Outputs(scan, tmp.path()).mid(3),
              (QStringList{"report.pdf.sig", ".chosen.sig"}));
    EXPECT_EQ(scan.folders.size(), 3);
  }

  const auto mirror =
      ScanSelectionForBatch(selection, kSIGN, false, kMirror, 1000);
  EXPECT_EQ(Outputs(mirror, tmp.path()).mid(0, 3),
            (QStringList{"Photos (signatures)/a.jpg.sig",
                         "Photos (signatures)/sub/c.txt.sig",
                         "Docs (signatures)/d.txt.sig"}));
}

TEST(ShellFolderBatchRulesTest, AScanStopsAtItsLimitAndWhenCancelled) {
  QTemporaryDir tmp;
  ASSERT_TRUE(tmp.isValid());
  const auto dir = tmp.path() + "/many";
  for (int i = 0; i < 600; ++i)
    Touch(dir + QString("/f%1.txt").arg(i, 4, 10, QChar('0')));

  const auto limited =
      ScanSelectionForBatch({dir}, kENCRYPT, false, kBeside, 100);
  EXPECT_TRUE(limited.truncated);
  EXPECT_EQ(limited.items.size(), 100);

  int asked = 0;
  const auto stopped = ScanSelectionForBatch(
      {dir}, kENCRYPT, false, kBeside, 1000, [&]() { return ++asked >= 2; });
  EXPECT_TRUE(stopped.cancelled);
  EXPECT_LT(stopped.items.size(), 600);
}

TEST(ShellFolderBatchRulesTest, AFolderQualifiesForEveryOperation) {
  const FileOperand folder{.name = "Photos", .is_file = false, .is_dir = true};
  const FileOperand plain{.name = "a.txt"};
  const FileOperand message{.name = "a.txt.gpg"};
  const FileOperand signature{.name = "a.txt.sig"};

  for (const auto op : {FileOperation::kEncrypt, FileOperation::kSign,
                        FileOperation::kDecrypt, FileOperation::kVerify}) {
    EXPECT_TRUE(FolderBatchOperationAllowed(op, {folder}));
  }
  EXPECT_TRUE(
      FolderBatchOperationAllowed(FileOperation::kDecrypt, {folder, message}));
  EXPECT_FALSE(
      FolderBatchOperationAllowed(FileOperation::kDecrypt, {folder, plain}));
  EXPECT_TRUE(
      FolderBatchOperationAllowed(FileOperation::kSign, {folder, plain}));
  EXPECT_TRUE(
      FolderBatchOperationAllowed(FileOperation::kVerify, {folder, signature}));
  EXPECT_FALSE(FolderBatchOperationAllowed(FileOperation::kEncrypt, {}));

  // The phone's rule is as it was: a folder is only ever encrypted.
  EXPECT_FALSE(Shell::FileOperationAllowed(FileOperation::kDecrypt, {folder}));
  EXPECT_TRUE(Shell::FileOperationAllowed(FileOperation::kEncrypt, {folder}));
}

}  // namespace GpgFrontend::Test
