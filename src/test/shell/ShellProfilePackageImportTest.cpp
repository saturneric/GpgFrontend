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

#include "core/profile/ProfileMember.h"
#include "core/profile/ProfilePackage.h"
#include "core/utils/BuildInfoUtils.h"
#include "shell/rules/ProfilePackageImport.h"

namespace GpgFrontend::Test {

namespace {

using Shell::AdoptImportedProfilePackage;
using Shell::ProfilePackageImportStage;
using Shell::ProfilePackageStaging;
using Shell::ReadProfilePackageForImport;

void WriteTestFile(const QString& path, const QByteArray& content) {
  QDir().mkpath(QFileInfo(path).absolutePath());
  QFile file(path);
  ASSERT_TRUE(file.open(QIODevice::WriteOnly));
  file.write(content);
}

/// Write a small profile at @p dir/work into @p dir/work.gfp, sealed with
/// @p passphrase, made by a build @p schema_ahead layouts newer than this.
auto WritePackage(const QTemporaryDir& dir, const GFBuffer& passphrase,
                  int schema_ahead = 0) -> QString {
  const auto root = dir.filePath("work");
  WriteTestFile(root + "/profile.json", R"({"schema_version":3})");
  WriteTestFile(root + "/config/config.ini", "[basic]\nlanguage=en_US\n");
  WriteTestFile(root + "/db/pubring.kbx", "keyring");

  ProfileMember key;
  key.path = "secure/app.key";
  key.area = ProfileArea::kSecure;
  key.bytes = GFBuffer(QByteArray("0123456789abcdef0123456789abcdef"));

  ProfileExportRequest request;
  request.profile_root = root;
  request.dest_path = dir.filePath("work.gfp");
  request.secure_members = {key};
  request.settings.insert("basic/language", "en_US");
  request.protection = ProfilePackageProtection::kPIN;
  request.passphrase = passphrase;
  request.manifest.schema_version = GetAppProfileSchemaVersion() + schema_ahead;
  request.manifest.min_reader_version =
      GetAppProfileSchemaVersion() + schema_ahead;
  request.manifest.app_profile = GetAppProfileName();
  request.manifest.display_name = "Work";
  request.manifest.profile_id = "work";

  const auto written = ExportProfilePackage(request);
  EXPECT_TRUE(written.ok) << written.error.toStdString();
  return request.dest_path;
}

}  // namespace

TEST(ShellProfilePackageImportTest, TheStagingFolderGoesWithItsHolder) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());

  QString path;
  {
    const ProfilePackageStaging staging(dir.path());
    path = staging.Path();
    ASSERT_FALSE(path.isEmpty());
    // Named, not made: the read makes it.
    EXPECT_FALSE(QFileInfo::exists(path));
    WriteTestFile(path + "/profile/secure/app.key", "unprotected");
  }
  EXPECT_FALSE(QFileInfo::exists(path));
}

TEST(ShellProfilePackageImportTest, AMovedStagingFolderIsRemovedOnce) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());

  ProfilePackageStaging first(dir.path());
  const auto path = first.Path();
  WriteTestFile(path + "/file", "x");
  {
    const auto taken = std::move(first);
    EXPECT_EQ(taken.Path(), path);
    // NOLINTNEXTLINE(bugprone-use-after-move): what a move leaves is the point
    EXPECT_TRUE(first.Path().isEmpty());
    EXPECT_TRUE(QFileInfo::exists(path));
  }
  EXPECT_FALSE(QFileInfo::exists(path));
}

TEST(ShellProfilePackageImportTest, APackageIsReadThenAdopted) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const GFBuffer passphrase(QString("correct horse battery staple"));
  const auto package = WritePackage(dir, passphrase);
  const auto profiles_root = dir.filePath("profiles");
  ASSERT_TRUE(QDir().mkpath(profiles_root));

  {
    // Each attempt in a folder of its own, as the interfaces make them.
    const ProfilePackageStaging attempt(profiles_root);
    const auto wrong = ReadProfilePackageForImport(package, attempt.Path(),
                                                   GFBuffer(QString("nope")));
    EXPECT_EQ(wrong.stage, ProfilePackageImportStage::kBadPassphrase);
    EXPECT_TRUE(wrong.suggested_name.isEmpty());
  }

  const ProfilePackageStaging staging(profiles_root);
  const auto read =
      ReadProfilePackageForImport(package, staging.Path(), passphrase);
  ASSERT_EQ(read.stage, ProfilePackageImportStage::kRead)
      << read.read.detail.toStdString();
  EXPECT_EQ(read.suggested_name, "Work");

  // A database that pointed outside the profile is named; one that
  // travelled is not.
  auto manifest = read.read.manifest;
  manifest.key_databases.append({.name = "Office",
                                 .stored_path = "/elsewhere/office",
                                 .backend_type = {},
                                 .external = true});
  manifest.key_databases.append({.name = "Home",
                                 .stored_path = "/elsewhere/home",
                                 .backend_type = {},
                                 .external = true});

  const auto imported = AdoptImportedProfilePackage(
      staging.Path(), profiles_root, "Work (2)", manifest);
  ASSERT_TRUE(imported.error.isEmpty()) << imported.error.toStdString();
  EXPECT_FALSE(imported.id.isEmpty());
  EXPECT_TRUE(
      QFileInfo::exists(profiles_root + "/" + imported.id + "/secure/app.key"));
  // Only the first: the fix is the same for all of them.
  EXPECT_EQ(imported.unavailable_database, "Office");
}

TEST(ShellProfilePackageImportTest, NothingTravelledOutsideIsNamedAsNothing) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const GFBuffer passphrase(QString("correct horse battery staple"));
  const auto package = WritePackage(dir, passphrase);
  const auto profiles_root = dir.filePath("profiles");
  ASSERT_TRUE(QDir().mkpath(profiles_root));

  const ProfilePackageStaging staging(profiles_root);
  const auto read =
      ReadProfilePackageForImport(package, staging.Path(), passphrase);
  ASSERT_EQ(read.stage, ProfilePackageImportStage::kRead);

  const auto imported = AdoptImportedProfilePackage(
      staging.Path(), profiles_root, "Work", read.read.manifest);
  ASSERT_TRUE(imported.error.isEmpty()) << imported.error.toStdString();
  EXPECT_TRUE(imported.unavailable_database.isEmpty());
}

TEST(ShellProfilePackageImportTest, APackageFromANewerBuildIsNotAdopted) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const GFBuffer passphrase(QString("correct horse battery staple"));
  const auto package = WritePackage(dir, passphrase, 1);
  const auto profiles_root = dir.filePath("profiles");
  ASSERT_TRUE(QDir().mkpath(profiles_root));

  const ProfilePackageStaging staging(profiles_root);
  const auto read =
      ReadProfilePackageForImport(package, staging.Path(), passphrase);
  EXPECT_EQ(read.stage, ProfilePackageImportStage::kTooNew);
  // Read, so the interface can say which version made it.
  EXPECT_TRUE(read.read.Ok());
  EXPECT_TRUE(read.suggested_name.isEmpty());
}

TEST(ShellProfilePackageImportTest, WhatIsNotAPackageIsUnreadable) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const auto path = dir.filePath("not.gfp");
  WriteTestFile(path, "not a profile package");

  const ProfilePackageStaging staging(dir.path());
  const auto read = ReadProfilePackageForImport(path, staging.Path(), {});
  EXPECT_EQ(read.stage, ProfilePackageImportStage::kUnreadable);
  EXPECT_FALSE(read.read.Ok());
  EXPECT_FALSE(read.read.detail.isEmpty());
}

}  // namespace GpgFrontend::Test
