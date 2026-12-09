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

#include "shell/rules/FileNameRules.h"
#include "shell/rules/FileOperationRules.h"

namespace GpgFrontend::Test {

using Shell::FileOperand;
using Shell::FileOperation;
using Shell::FileOperationAllowed;

namespace {

auto File(const QString& name) -> FileOperand { return {.name = name}; }

auto Dir(const QString& name) -> FileOperand {
  return {.name = name, .is_file = false, .is_dir = true};
}

}  // namespace

TEST(ShellFileOperationRulesTest, PlainFilesAreEncryptedAndSigned) {
  const QList<FileOperand> plain{File(u"notes.txt"_s), File(u"photo.jpg"_s)};
  EXPECT_TRUE(FileOperationAllowed(FileOperation::kEncrypt, plain));
  EXPECT_TRUE(FileOperationAllowed(FileOperation::kSign, plain));
  EXPECT_FALSE(FileOperationAllowed(FileOperation::kDecrypt, plain));
  EXPECT_FALSE(FileOperationAllowed(FileOperation::kVerify, plain));
}

TEST(ShellFileOperationRulesTest, AFolderIsOnlyEncrypted) {
  const QList<FileOperand> folder{Dir(u"photos"_s)};
  EXPECT_TRUE(FileOperationAllowed(FileOperation::kEncrypt, folder));
  EXPECT_FALSE(FileOperationAllowed(FileOperation::kSign, folder));
}

TEST(ShellFileOperationRulesTest, OpenPGPDataIsDecryptedOrVerified) {
  const QList<FileOperand> messages{File(u"a.txt.gpg"_s), File(u"b.asc"_s)};
  EXPECT_TRUE(FileOperationAllowed(FileOperation::kDecrypt, messages));
  EXPECT_TRUE(FileOperationAllowed(FileOperation::kVerify, messages));
  EXPECT_FALSE(FileOperationAllowed(FileOperation::kEncrypt, messages));

  // A detached signature verifies, and decrypts nothing.
  const QList<FileOperand> signature{File(u"a.txt.sig"_s)};
  EXPECT_TRUE(FileOperationAllowed(FileOperation::kVerify, signature));
  EXPECT_FALSE(FileOperationAllowed(FileOperation::kDecrypt, signature));
}

TEST(ShellFileOperationRulesTest, AMixedChoiceAllowsOnlyWhatFitsAll) {
  const QList<FileOperand> mixed{File(u"notes.txt"_s), File(u"a.txt.gpg"_s)};
  for (const auto op : {FileOperation::kEncrypt, FileOperation::kSign,
                        FileOperation::kDecrypt, FileOperation::kVerify}) {
    EXPECT_FALSE(FileOperationAllowed(op, mixed));
  }
  EXPECT_FALSE(FileOperationAllowed(FileOperation::kEncrypt, {}));
}

TEST(ShellFileOperationRulesTest, ASignatureIsPairedWithTheFileItNames) {
  const auto sig = Shell::MatchVerifyFile(u"report.pdf.SIG"_s);
  EXPECT_EQ(sig.role, Shell::VerifyFileRole::kSignature);
  EXPECT_EQ(sig.partner_names, QStringList{u"report.pdf"_s});

  const auto data = Shell::MatchVerifyFile(u"report.pdf"_s);
  EXPECT_EQ(data.role, Shell::VerifyFileRole::kData);
  EXPECT_EQ(data.partner_names,
            (QStringList{u"report.pdf.sig"_s, u"report.pdf.asc"_s}));

  const auto both = Shell::MatchVerifyFile(u"report.pdf.gpg"_s);
  EXPECT_EQ(both.role, Shell::VerifyFileRole::kCombined);
  EXPECT_TRUE(both.partner_names.isEmpty());
}

// An .asc may be a message signed in the clear; verifying one alone asked
// for a data file that was never there.
TEST(ShellFileOperationRulesTest, AnAscWithoutItsDataIsVerifiedAlone) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const auto touch = [&dir](const QString& name) {
    QFile file(dir.filePath(name));
    return file.open(QIODevice::WriteOnly);
  };
  ASSERT_TRUE(touch(u"letter.txt.asc"_s));
  ASSERT_TRUE(touch(u"report.pdf.asc"_s));
  ASSERT_TRUE(touch(u"report.pdf"_s));
  ASSERT_TRUE(touch(u"report.pdf.sig"_s));

  EXPECT_EQ(
      Shell::MatchVerifyFileAt(QFileInfo(dir.filePath(u"letter.txt.asc"_s)))
          .role,
      Shell::VerifyFileRole::kCombined);
  const auto detached =
      Shell::MatchVerifyFileAt(QFileInfo(dir.filePath(u"report.pdf.asc"_s)));
  EXPECT_EQ(detached.role, Shell::VerifyFileRole::kSignature);
  EXPECT_EQ(detached.partner_names, QStringList{u"report.pdf"_s});
  // A .sig is never a message.
  EXPECT_EQ(
      Shell::MatchVerifyFileAt(QFileInfo(dir.filePath(u"missing.bin.sig"_s)))
          .role,
      Shell::VerifyFileRole::kSignature);
}

// Decrypted, an archive becomes a folder named without its suffixes; a name
// that was nothing but suffixes named the folder the archive was in.
TEST(ShellFileOperationRulesTest, AnArchiveDecryptsIntoAFolderOfItsName) {
  const auto out = [](const QString& path) {
    return SetExtensionOfOutputFileForArchive(path, kDECRYPT, false);
  };
  EXPECT_EQ(out(u"/d/photos.tar.gpg"_s), u"/d/photos"_s);
  EXPECT_EQ(out(u"/d/photos.ZIP.asc"_s), u"/d/photos"_s);
  EXPECT_EQ(out(u"/d/my.backup.tar.pgp"_s), u"/d/my.backup"_s);
  EXPECT_EQ(out(u"/d/plain.gpg"_s), u"/d/plain"_s);
  EXPECT_EQ(out(u"/d/.tar.gpg"_s), u"/d/.tar.gpg.out"_s);
  EXPECT_EQ(out(u"/d/photos.tar"_s), u"/d/photos.tar.out"_s);

  EXPECT_EQ(SetExtensionOfOutputFile(u"/d/.gpg"_s, kDECRYPT, false),
            u"/d/.gpg.out"_s);
}

// A taken name is numbered before its last extension; a dot-file's leading
// dot is not one, and a folder's dots never are.
TEST(ShellFileOperationRulesTest, ATakenNameIsNumberedBeforeItsExtension) {
  EXPECT_EQ(NumberedFileName(u"report.txt"_s, 2), u"report (2).txt"_s);
  EXPECT_EQ(NumberedFileName(u"photos.tar.gz"_s, 3), u"photos.tar (3).gz"_s);
  EXPECT_EQ(NumberedFileName(u"notes"_s, 2), u"notes (2)"_s);
  EXPECT_EQ(NumberedFileName(u".htaccess"_s, 2), u".htaccess (2)"_s);
  EXPECT_EQ(NumberedFileName(u"v1.2"_s, 2, true), u"v1.2 (2)"_s);
}

TEST(ShellFileOperationRulesTest, AFileIsTheSameFileByAnyPath) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const auto file = dir.filePath(u"f.txt"_s);
  {
    QFile f(file);
    ASSERT_TRUE(f.open(QIODevice::WriteOnly));
  }
  const auto link = dir.filePath(u"link.txt"_s);
  ASSERT_TRUE(QFile::link(file, link));
  const auto other = dir.filePath(u"g.txt"_s);

  const auto key = FileIdentityKey(file);
  EXPECT_FALSE(key.isEmpty());
  EXPECT_EQ(FileIdentityKey(link), key);
  EXPECT_EQ(FileIdentityKey(dir.path() + u"/./sub/../f.txt"_s), key);
  EXPECT_NE(FileIdentityKey(other), key);
}

}  // namespace GpgFrontend::Test
