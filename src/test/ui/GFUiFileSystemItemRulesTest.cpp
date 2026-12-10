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

#include <QCborArray>
#include <QCborMap>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include "GpgFrontendTest.h"
#include "plat/common/PlatformFs.h"
#include "ui/dialog/FileSystemItemNameDialog.h"
#include "ui/function/FileSystemItemRules.h"
#include "ui/function/UIStyle.h"

namespace GpgFrontend::Test {

using UI::FileSystemItemNameStatus;

namespace {

auto Creating(const QString& name, bool target_exists = false,
              bool reserved = false) -> FileSystemItemNameStatus {
  return UI::ValidateFileSystemItemName(name, {}, target_exists, reserved);
}

auto Renaming(const QString& name, const QString& original_name,
              bool target_exists = false, bool reserved = false)
    -> FileSystemItemNameStatus {
  return UI::ValidateFileSystemItemName(name, original_name, target_exists,
                                        reserved);
}

}  // namespace

TEST(FileSystemItemRulesTest, ANameOfNothingButSpaceIsNoName) {
  for (const auto* s : {"", " ", "\t", "   "}) {
    EXPECT_EQ(Creating(s), FileSystemItemNameStatus::kEMPTY);
  }
}

TEST(FileSystemItemRulesTest, TheDotNamesAreRefusedButALeadingDotIsFine) {
  EXPECT_EQ(Creating("."), FileSystemItemNameStatus::kDOT_NAME);
  EXPECT_EQ(Creating(".."), FileSystemItemNameStatus::kDOT_NAME);

  EXPECT_EQ(Creating(".gitignore"), FileSystemItemNameStatus::kOK);
  EXPECT_EQ(Creating("..."), FileSystemItemNameStatus::kOK);
}

TEST(FileSystemItemRulesTest, ANameIsNotAPath) {
  // both separators, on every platform: the name may end up on a share or in
  // an archive read elsewhere.
  EXPECT_EQ(Creating("a/b"), FileSystemItemNameStatus::kPATH_SEPARATOR);
  EXPECT_EQ(Creating("a\\b"), FileSystemItemNameStatus::kPATH_SEPARATOR);
  EXPECT_EQ(Creating("/abs"), FileSystemItemNameStatus::kPATH_SEPARATOR);
}

TEST(FileSystemItemRulesTest, WindowsDeviceNamesAreOnlyRefusedWhereTheyBite) {
  // "Con " too: Windows drops the trailing space and opens the device.
  for (const auto* s :
       {"CON", "con", "com1.txt", "LPT9", "NUL.tar.gz", "Con "}) {
    EXPECT_TRUE(UI::IsOSReservedName(s)) << s;
    EXPECT_EQ(Creating(s, false, true), FileSystemItemNameStatus::kOS_RESERVED);
    EXPECT_EQ(Creating(s, false, false), FileSystemItemNameStatus::kOK);
  }

  // a longer name that merely starts with one is not reserved.
  for (const auto* s : {"CONS", "COM10", "console.log"}) {
    EXPECT_FALSE(UI::IsOSReservedName(s)) << s;
    EXPECT_EQ(Creating(s, false, true), FileSystemItemNameStatus::kOK);
  }
}

// On Windows "a:b" made no file of that name but a hidden stream on "a", and
// "notes." became "notes". Elsewhere these are ordinary names.
TEST(FileSystemItemRulesTest, WindowsForbiddenCharactersAreRefusedThere) {
  for (const auto* s : {"a:b", "a<b", "a>b", "a\"b", "a|b", "a?b", "a*b",
                        "notes.", "notes ", "a\tb"}) {
    EXPECT_EQ(Creating(s, false, true), FileSystemItemNameStatus::kOS_FORBIDDEN)
        << s;
    EXPECT_EQ(Creating(s, false, false), FileSystemItemNameStatus::kOK) << s;
  }
  EXPECT_EQ(Creating(".hidden", false, true), FileSystemItemNameStatus::kOK);
  EXPECT_EQ(Creating("a b.txt", false, true), FileSystemItemNameStatus::kOK);
}

TEST(FileSystemItemRulesTest, RenamingToTheCurrentNameIsNotACollision) {
  // the item itself occupies the target path, so the existence check would
  // otherwise report the item colliding with itself.
  EXPECT_EQ(Renaming("notes.txt", "notes.txt", true),
            FileSystemItemNameStatus::kUNCHANGED);

  // only rename has an original name to be unchanged from.
  EXPECT_EQ(Creating("notes.txt", true),
            FileSystemItemNameStatus::kALREADY_EXISTS);
}

TEST(FileSystemItemRulesTest, ATakenNameIsRefusedInBothModes) {
  EXPECT_EQ(Creating("taken", true), FileSystemItemNameStatus::kALREADY_EXISTS);
  EXPECT_EQ(Renaming("taken", "before", true),
            FileSystemItemNameStatus::kALREADY_EXISTS);

  EXPECT_EQ(Renaming("free", "before", false), FileSystemItemNameStatus::kOK);
}

TEST(FileSystemItemRulesTest, TheShapeOfANameIsJudgedBeforeItsAvailability) {
  // a taken path must not mask the more useful complaint.
  EXPECT_EQ(Renaming("..", "before", true),
            FileSystemItemNameStatus::kDOT_NAME);
  EXPECT_EQ(Renaming("a/b", "before", true),
            FileSystemItemNameStatus::kPATH_SEPARATOR);
  EXPECT_EQ(Renaming("CON", "before", true, true),
            FileSystemItemNameStatus::kOS_RESERVED);
}

TEST(FileSystemItemRulesTest, DroppingAnItemOnItselfGoesNowhere) {
  EXPECT_TRUE(UI::IsMoveIntoItselfOrChild("/x/a", "/x/a", true));
  EXPECT_TRUE(UI::IsMoveIntoItselfOrChild("/x/f.txt", "/x/f.txt", false));
}

TEST(FileSystemItemRulesTest, AFolderCannotBeDroppedIntoItsOwnSubtree) {
  EXPECT_TRUE(UI::IsMoveIntoItselfOrChild("/x/a", "/x/a/b", true));
  EXPECT_TRUE(UI::IsMoveIntoItselfOrChild("/x/a", "/x/a/b/c/d", true));

  // a sibling whose name merely starts the same way is a different folder.
  EXPECT_FALSE(UI::IsMoveIntoItselfOrChild("/x/a", "/x/ab", true));
  EXPECT_FALSE(UI::IsMoveIntoItselfOrChild("/x/a", "/x/b", true));

  // only a directory can contain anything.
  EXPECT_FALSE(UI::IsMoveIntoItselfOrChild("/x/f.txt", "/x/f.txt/y", false));
}

TEST(FileSystemItemRulesTest, DropTargetsAreComparedAfterCleaning) {
  EXPECT_TRUE(UI::IsMoveIntoItselfOrChild("/x/./a", "/x/a", true));
  EXPECT_TRUE(UI::IsMoveIntoItselfOrChild("/x/a", "/x/b/../a/c", true));
  EXPECT_TRUE(UI::IsMoveIntoItselfOrChild("/x/a/", "/x/a", true));
}

// On a volume that ignores case, "/x/A" and "/x/a/b" are one folder and its
// child: the move was let through and copied the folder into itself.
TEST(FileSystemItemRulesTest, CaseIsIgnoredWhereTheVolumeIgnoresIt) {
  EXPECT_TRUE(UI::IsMoveIntoItselfOrChild("/x/Docs", "/x/docs/old", true,
                                          Qt::CaseInsensitive));
  EXPECT_TRUE(UI::IsMoveIntoItselfOrChild("/x/Docs", "/X/DOCS", true,
                                          Qt::CaseInsensitive));
  EXPECT_FALSE(UI::IsMoveIntoItselfOrChild("/x/Docs", "/x/docs/old", true,
                                           Qt::CaseSensitive));
  // A name that only starts the same way is still another folder.
  EXPECT_FALSE(UI::IsMoveIntoItselfOrChild("/x/Docs", "/x/docsold", true,
                                           Qt::CaseInsensitive));

  // The short form compares as the platform's filesystems do.
  EXPECT_EQ(UI::IsMoveIntoItselfOrChild("/x/Docs", "/x/docs/old", true),
            Platform::FileNameCaseSensitivity() == Qt::CaseInsensitive);
}

#ifndef _WIN32
// A folder dropped on a link that points inside it is a drop into itself: the
// copy found its own new folder in the tree and copied it again, 128 deep.
TEST(FileSystemItemRulesTest, AFolderCannotBeDroppedOnALinkIntoItself) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const auto folder = dir.path() + "/A";
  ASSERT_TRUE(QDir().mkpath(folder + "/sub"));
  ASSERT_TRUE(QFile::link(folder + "/sub", dir.path() + "/L"));
  ASSERT_TRUE(QFile::link(folder, dir.path() + "/same"));

  EXPECT_TRUE(UI::IsMoveIntoItselfOrChild(folder, dir.path() + "/L", true));
  EXPECT_TRUE(UI::IsMoveIntoItselfOrChild(folder, dir.path() + "/same", true));
  // A link elsewhere is a folder like any other.
  ASSERT_TRUE(QDir().mkpath(dir.path() + "/B"));
  ASSERT_TRUE(QFile::link(dir.path() + "/B", dir.path() + "/toB"));
  EXPECT_FALSE(UI::IsMoveIntoItselfOrChild(folder, dir.path() + "/toB", true));
}
#endif

TEST(FileSystemItemRulesTest, ADropIsANoOpOnlyWhenEverySourceIsAlreadyThere) {
  EXPECT_TRUE(UI::IsSameDirectoryOperation({"/x/a", "/x/b"}, "/x"));
  EXPECT_TRUE(UI::IsSameDirectoryOperation({"/x/./a"}, "/x"));

  EXPECT_FALSE(UI::IsSameDirectoryOperation({"/x/a", "/y/b"}, "/x"));
  EXPECT_FALSE(UI::IsSameDirectoryOperation({"/y/b"}, "/x"));

  // nothing to move is, vacuously, nothing to do.
  EXPECT_TRUE(UI::IsSameDirectoryOperation({}, "/x"));
}

#ifndef _WIN32
// A dropped folder is copied without following links: a link to a folder was
// copied as that folder's contents, and a link to a parent never ended.
TEST(FileSystemItemRulesTest, CopyIntoDirectorySkipsLinksAndKeepsGoing) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const auto source = dir.path() + "/src";
  const auto target = dir.path() + "/dst";
  ASSERT_TRUE(QDir().mkpath(source + "/sub"));
  ASSERT_TRUE(QDir().mkpath(target));
  {
    QFile file(source + "/sub/a.txt");
    ASSERT_TRUE(file.open(QIODevice::WriteOnly));
    file.write("a");
  }
  ASSERT_TRUE(QFile::link(dir.path(), source + "/up"));

  QStringList errors;
  EXPECT_FALSE(UI::CopyIntoDirectory(source, target, errors));
  EXPECT_TRUE(QFileInfo::exists(target + "/src/sub/a.txt"));
  EXPECT_FALSE(QFileInfo(target + "/src/up").exists());
  EXPECT_EQ(errors.size(), 1) << errors.join("; ").toStdString();

  // An existing name is refused, not merged into.
  errors.clear();
  EXPECT_FALSE(UI::CopyIntoDirectory(source, target, errors));
  EXPECT_EQ(errors.size(), 1);
}
#endif

// A copy the person stopped copies nothing more, and reports no error per
// item it left.
TEST(FileSystemItemRulesTest, AStoppedCopyCopiesNothingMore) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const auto source = dir.path() + "/src";
  const auto target = dir.path() + "/dst";
  ASSERT_TRUE(QDir().mkpath(source + "/sub"));
  ASSERT_TRUE(QDir().mkpath(target));

  const std::atomic_bool stop{true};
  QStringList errors;
  EXPECT_FALSE(UI::CopyIntoDirectory(source, target, errors, 0, &stop));
  EXPECT_FALSE(QFileInfo::exists(target + "/src"));
  EXPECT_TRUE(errors.isEmpty()) << errors.join("; ").toStdString();
}

// --- Files a drag carries by content (GF_UI_MIME_NAMED_FILES) -------------

TEST(FileSystemItemRulesTest, NamedFilesAreReadFromTheirCborArray) {
  QCborArray array;
  array.append(QCborMap{{QStringLiteral("name"), QStringLiteral("a.eml")},
                        {QStringLiteral("data"), QByteArray("one")}});
  // Not the shape asked for: left out.
  array.append(QCborMap{{QStringLiteral("name"), 3},
                        {QStringLiteral("data"), QByteArray("two")}});
  array.append(QStringLiteral("not a map"));

  const auto files = UI::DecodeNamedFiles(array.toCborValue().toCbor());

  ASSERT_EQ(files.size(), 1);
  EXPECT_EQ(files.front().name, QStringLiteral("a.eml"));
  EXPECT_EQ(files.front().data, QByteArray("one"));
  EXPECT_TRUE(UI::DecodeNamedFiles("garbage").isEmpty());
}

TEST(FileSystemItemRulesTest, ANamedFileNeverNamesAPath) {
  EXPECT_EQ(UI::SanitizedFileName(QStringLiteral("../../etc/passwd")),
            QStringLiteral(".._.._etc_passwd"));
  EXPECT_EQ(UI::SanitizedFileName(QStringLiteral("a\\b:c?.eml")),
            QStringLiteral("a_b_c_.eml"));
  EXPECT_EQ(UI::SanitizedFileName(QStringLiteral("line\nbreak")),
            QStringLiteral("line_break"));
  EXPECT_EQ(UI::SanitizedFileName(QStringLiteral("..")),
            QStringLiteral("untitled"));
  EXPECT_EQ(UI::SanitizedFileName(QStringLiteral("  ")),
            QStringLiteral("untitled"));
  EXPECT_EQ(UI::SanitizedFileName(QStringLiteral("trailing. ")),
            QStringLiteral("trailing"));
  EXPECT_EQ(UI::SanitizedFileName(QStringLiteral("CON.eml")),
            QStringLiteral("_CON.eml"));
}

TEST(FileSystemItemRulesTest, ADroppedFileNeverReplacesOne) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  {
    QFile existing(QDir(dir.path()).filePath(QStringLiteral("Hello.eml")));
    ASSERT_TRUE(existing.open(QIODevice::WriteOnly));
    existing.write("kept");
  }

  QStringList errors;
  const auto path = UI::WriteNamedFile(
      {QStringLiteral("Hello.eml"), QByteArray("new")}, dir.path(), errors);

  EXPECT_TRUE(errors.isEmpty());
  EXPECT_EQ(QFileInfo(path).fileName(), QStringLiteral("Hello (2).eml"));
  QFile written(path);
  ASSERT_TRUE(written.open(QIODevice::ReadOnly));
  EXPECT_EQ(written.readAll(), QByteArray("new"));
  QFile kept(QDir(dir.path()).filePath(QStringLiteral("Hello.eml")));
  ASSERT_TRUE(kept.open(QIODevice::ReadOnly));
  EXPECT_EQ(kept.readAll(), QByteArray("kept"));
}

// The dialog says what is wrong with a name in the same row where it says
// what will happen with a good one. The two must not look alike: the error
// is drawn as one, the confirmation and the prompt for a name are muted.
TEST(FileSystemItemRulesTest, TheNameDialogDrawsAnErrorAsOne) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  {
    QFile taken(QDir(dir.path()).filePath(QStringLiteral("taken.txt")));
    ASSERT_TRUE(taken.open(QIODevice::WriteOnly));
  }

  RunOnMainThread([&] {
    UI::FileSystemItemNameDialog dialog(
        UI::FileSystemItemNameDialog::ItemType::kFILE, dir.path());
    auto* edit = dialog.findChild<QLineEdit*>();
    ASSERT_NE(edit, nullptr);

    // The row that carries the hint is the one whose text changes with it.
    const auto hint_colour = [&dialog](const QString& text) -> QColor {
      for (auto* label : dialog.findChildren<QLabel*>()) {
        if (label->text() == text) {
          return label->palette().color(QPalette::WindowText);
        }
      }
      return {};
    };

    const auto danger = UI::DangerColor(dialog.palette());
    const auto muted = UI::MutedTextColor(dialog.palette());

    EXPECT_EQ(hint_colour(QStringLiteral("Enter a file name.")), muted);

    edit->setText(QStringLiteral("taken.txt"));
    EXPECT_EQ(hint_colour(QStringLiteral(
                  "A file or folder with this name already exists.")),
              danger);

    edit->setText(QStringLiteral("fresh.txt"));
    EXPECT_EQ(hint_colour(QStringLiteral(
                  "An empty file will be created in the selected location.")),
              muted);
  });
}

}  // namespace GpgFrontend::Test
