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

#include <QFile>
#include <QTemporaryDir>

#include "core/profile/ProfilePackage.h"
#include "core/profile/ProfileRegistry.h"
#include "shell/present/ProfileStatus.h"
#include "shell/rules/ProfileNameRules.h"

namespace GpgFrontend::Test {

using Shell::CheckProfileName;
using Shell::DescribeProfileNameProblem;
using Shell::FreeProfileName;
using Shell::kMaxProfileNameLength;
using Shell::ProfileNameProblem;
using Shell::ProfilePackageFileName;
using Shell::ProfilePackageSaveTargetFor;
using Shell::TakenProfileNames;

TEST(ShellProfileNameRulesTest, ANameIsNeededAndNotTooLong) {
  EXPECT_EQ(CheckProfileName({}), ProfileNameProblem::kEmpty);
  EXPECT_EQ(CheckProfileName(QStringLiteral("   ")),
            ProfileNameProblem::kEmpty);
  EXPECT_EQ(CheckProfileName(QStringLiteral(" Work ")),
            ProfileNameProblem::kNone);
  EXPECT_EQ(CheckProfileName(QString(kMaxProfileNameLength, u'a')),
            ProfileNameProblem::kNone);
  EXPECT_EQ(CheckProfileName(QString(kMaxProfileNameLength + 1, u'a')),
            ProfileNameProblem::kTooLong);
  // Measured trimmed: spaces around a name of the longest length are fine.
  EXPECT_EQ(CheckProfileName(QStringLiteral("  ") +
                             QString(kMaxProfileNameLength, u'a') +
                             QStringLiteral("  ")),
            ProfileNameProblem::kNone);
}

TEST(ShellProfileNameRulesTest, ATakenNameIsRefusedWhateverItsCase) {
  const QStringList taken{QStringLiteral("Default"), QStringLiteral("Work")};
  EXPECT_EQ(CheckProfileName(QStringLiteral("work"), taken),
            ProfileNameProblem::kTaken);
  EXPECT_EQ(CheckProfileName(QStringLiteral(" DEFAULT "), taken),
            ProfileNameProblem::kTaken);
  EXPECT_EQ(CheckProfileName(QStringLiteral("Home"), taken),
            ProfileNameProblem::kNone);
}

// A name stored with spaces around it is still the name.
TEST(ShellProfileNameRulesTest, ATakenNameIsComparedTrimmed) {
  const QStringList taken{QStringLiteral(" Work  ")};
  EXPECT_EQ(CheckProfileName(QStringLiteral("work"), taken),
            ProfileNameProblem::kTaken);
}

// The name a profile is offered to be exported as, on either interface.
TEST(ShellProfileNameRulesTest, APackageIsNamedAfterTheProfile) {
  EXPECT_EQ(ProfilePackageFileName(QStringLiteral("Work Keys")),
            QStringLiteral("work-keys.gfp"));
  EXPECT_EQ(ProfilePackageFileName(QStringLiteral("  Work   Keys ")),
            QStringLiteral("work-keys.gfp"));
  // What no filesystem takes is left out.
  EXPECT_EQ(ProfilePackageFileName(QStringLiteral("Work: 2026")),
            QStringLiteral("work-2026.gfp"));
  EXPECT_EQ(ProfilePackageFileName(QStringLiteral("a/b")),
            QStringLiteral("ab.gfp"));
  // Nothing left: still a name.
  EXPECT_EQ(ProfilePackageFileName({}), QStringLiteral("profile.gfp"));
  EXPECT_EQ(ProfilePackageFileName(QStringLiteral("???")),
            QStringLiteral("profile.gfp"));
}

TEST(ShellProfileNameRulesTest, EveryRefusalWorthSayingHasASentence) {
  EXPECT_TRUE(DescribeProfileNameProblem(ProfileNameProblem::kNone).isEmpty());
  // Said by each interface in its own way, or not at all.
  EXPECT_TRUE(DescribeProfileNameProblem(ProfileNameProblem::kEmpty).isEmpty());
  EXPECT_TRUE(DescribeProfileNameProblem(ProfileNameProblem::kTooLong)
                  .contains(QString::number(kMaxProfileNameLength)));
  EXPECT_FALSE(
      DescribeProfileNameProblem(ProfileNameProblem::kTaken).isEmpty());
}

TEST(ShellProfileNameRulesTest, ARootProfileTakesTheNameItIsShownUnder) {
  ProfileRegistryData registry;
  ProfileRegistryEntry installed;
  installed.name = QStringLiteral("Default");
  installed.kind = ProfileKind::kINSTALLED_ROOT;
  ProfileRegistryEntry work;
  work.name = QStringLiteral(" Work ");
  ProfileRegistryEntry unnamed;
  registry.profiles = {installed, work, unnamed};

  const auto taken = TakenProfileNames(registry);
  // The entry's own name and the one the phone and the status bar show.
  EXPECT_TRUE(taken.contains(QStringLiteral("Default")));
  EXPECT_TRUE(
      taken.contains(Shell::ProfileKindName(ProfileKind::kINSTALLED_ROOT)));
  EXPECT_TRUE(taken.contains(QStringLiteral("Work")));
  EXPECT_FALSE(taken.contains(QString()));
  EXPECT_EQ(taken.count(QStringLiteral("Default")), 1);
  EXPECT_EQ(CheckProfileName(QStringLiteral("default"), taken),
            ProfileNameProblem::kTaken);
}

TEST(ShellProfileNameRulesTest, AFreeNameIsTheOneWantedWhenItIsFree) {
  EXPECT_EQ(FreeProfileName(QStringLiteral(" Work "), {}), "Work");
  EXPECT_EQ(FreeProfileName(QStringLiteral("Work"), {QStringLiteral("Home")}),
            "Work");
  EXPECT_TRUE(FreeProfileName(QStringLiteral("  "), {}).isEmpty());
}

TEST(ShellProfileNameRulesTest, AFreeNameIsNumberedPastTheTakenOnes) {
  // Taken as CheckProfileName() sees it: whatever the case.
  EXPECT_EQ(FreeProfileName(QStringLiteral("Work"), {QStringLiteral("work")}),
            "Work (2)");
  EXPECT_EQ(
      FreeProfileName(QStringLiteral("Work"),
                      {QStringLiteral("Work"), QStringLiteral("Work (2)")}),
      "Work (3)");
}

TEST(ShellProfileNameRulesTest, AFreeNameFitsTheLongestName) {
  const QString longest(kMaxProfileNameLength + 6, u'a');
  const auto fitted = FreeProfileName(longest, {});
  EXPECT_EQ(fitted, QString(kMaxProfileNameLength, u'a'));

  const auto numbered = FreeProfileName(longest, {fitted});
  EXPECT_EQ(CheckProfileName(numbered, {fitted}), ProfileNameProblem::kNone);
  EXPECT_TRUE(numbered.endsWith(QStringLiteral(" (2)")));
  EXPECT_EQ(numbered.size(), kMaxProfileNameLength);
}

// A save dialog asks before replacing the name typed. The extension added
// after it names another file, which nobody was asked about: an older backup
// typed as "work" for "work.gfp" was replaced without a word.
TEST(ShellProfileNameRulesTest, ReplacingAFileTheDialogDidNotNameIsAsked) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const auto ext = QLatin1StringView(kProfilePackageExtension);
  const auto existing = dir.filePath(u"work"_s + ext);
  {
    QFile file(existing);
    ASSERT_TRUE(file.open(QIODevice::WriteOnly));
    file.write("last month's backup");
  }

  const auto stem = ProfilePackageSaveTargetFor(dir.filePath(u"work"_s));
  EXPECT_EQ(stem.path, existing);
  EXPECT_TRUE(stem.unasked_replace);

  // Typed in full: the dialog asked about this very file.
  const auto full = ProfilePackageSaveTargetFor(existing);
  EXPECT_EQ(full.path, existing);
  EXPECT_FALSE(full.unasked_replace);

  const auto upper = ProfilePackageSaveTargetFor(
      dir.filePath(u"work"_s + ext.toString().toUpper()));
  EXPECT_FALSE(upper.unasked_replace);
  EXPECT_FALSE(upper.path.endsWith(QString(ext) + ext, Qt::CaseInsensitive));

  const auto fresh = ProfilePackageSaveTargetFor(dir.filePath(u"home"_s));
  EXPECT_EQ(fresh.path, dir.filePath(u"home"_s + ext));
  EXPECT_FALSE(fresh.unasked_replace);
}

}  // namespace GpgFrontend::Test
