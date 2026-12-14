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
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QTemporaryDir>

#include "MobileTest.h"
#include "core/profile/ProfileRegistry.h"
#include "core/profile/ProfileSession.h"
#include "model/ProfilesController.h"

namespace GpgFrontend::Test::Mobile {

using GpgFrontend::Mobile::ProfilesController;

namespace {

auto InstalledRoot() -> QString {
  return QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
}

auto ProfilesRoot() -> QString {
  const auto root =
      QCoreApplication::instance()->property("GFProfilesRoot").toString();
  return root.isEmpty() ? InstalledRoot() + "/profiles" : root;
}

auto FindProfile(const QVariantList& list, const QString& key,
                 const QString& value) -> QVariantMap {
  for (const auto& entry : list) {
    const auto map = entry.toMap();
    if (map.value(key).toString() == value) return map;
  }
  return {};
}

}  // namespace

/// One controller, on the interface thread, as the page has it; what it
/// reported, in order.
class ProfilesTest : public ::testing::Test {
 protected:
  ProfilesController* profiles_ = nullptr;
  QStringList events_;  ///< "exported:1", "passphrase:<error>", ...
  QString offered_name_;  ///< the name the last SignalNameNeeded offered
  QString imported_id_;
  QString imported_note_;
  QStringList made_;  ///< profiles to delete afterwards
  int restarts_ = 0;

  void SetUp() override {
    // Never the application's: that one shuts the test's core down.
    ProfilesController::SetRestarter([this]() {
      ++restarts_;
      return true;
    });
    RunOnMainThread([this]() {
      profiles_ = new ProfilesController();
      QObject::connect(profiles_, &ProfilesController::SignalExported,
                       [this](bool ok, const QString& error) {
                         events_
                             << QString("exported:%1:%2").arg(ok).arg(error);
                       });
      QObject::connect(
          profiles_, &ProfilesController::SignalPassphraseNeeded,
          [this](const QString& error) { events_ << "passphrase:" + error; });
      QObject::connect(profiles_, &ProfilesController::SignalNameNeeded,
                       [this](const QString& name, const QString& error) {
                         offered_name_ = name;
                         events_ << "name:" + error;
                       });
      QObject::connect(profiles_, &ProfilesController::SignalImported,
                       [this](bool ok, const QString& error, const QString& id,
                              const QString&, const QString& note) {
                         events_
                             << QString("imported:%1:%2").arg(ok).arg(error);
                         if (ok) imported_id_ = id;
                         imported_note_ = note;
                       });
      QObject::connect(
          profiles_, &ProfilesController::SignalFailed,
          [this](const QString& error) { events_ << "failed:" + error; });
    });
  }

  void TearDown() override {
    RunOnMainThread([this]() { delete profiles_; });
    ProfilesController::SetRestarter({});
    QFile::remove(ProfilesController::ChosenProfileFile(InstalledRoot()));
    for (const auto& id : made_) DeleteProfile(ProfilesRoot(), id);
  }

  /// Run @p op and wait until it has reported @p count more events.
  auto Act(const std::function<void(ProfilesController*)>& op, int count = 1)
      -> QStringList {
    int before = 0;
    RunOnMainThread([this, &before, &op]() {
      before = static_cast<int>(events_.size());
      op(profiles_);
    });
    EXPECT_TRUE(PollUntil(
        [this, before, count]() {
          int now = 0;
          RunOnMainThread(
              [this, &now]() { now = static_cast<int>(events_.size()); });
          return now >= before + count;
        },
        60000));
    QStringList copy;
    RunOnMainThread([this, &copy, before]() { copy = events_.mid(before); });
    return copy;
  }
};

TEST_F(ProfilesTest, ListsTheOpenProfile) {
  QVariantList list;
  QString name;
  RunOnMainThread([&]() {
    list = profiles_->Profiles();
    name = profiles_->CurrentName();
  });
  const auto current =
      FindProfile(list, "id", ProfileSession::Instance().Profile().Id());
  ASSERT_FALSE(current.isEmpty());
  EXPECT_TRUE(current.value("current").toBool());
  EXPECT_EQ(current.value("name").toString(), name);
  EXPECT_FALSE(name.isEmpty());
}

TEST_F(ProfilesTest, CreatesOneByName) {
  QString name;
  RunOnMainThread([&]() { name = profiles_->CurrentName(); });
  RunOnMainThread([&]() {
    EXPECT_FALSE(profiles_->nameProblem(" ").isEmpty());
    EXPECT_FALSE(profiles_->nameProblem(name.toUpper()).isEmpty());
    EXPECT_FALSE(profiles_->nameProblem(QString(65, 'x')).isEmpty());
    EXPECT_TRUE(profiles_->nameProblem("Travel").isEmpty());
  });

  QString id;
  RunOnMainThread([&]() { id = profiles_->create(" Travel "); });
  ASSERT_FALSE(id.isEmpty());
  made_ << id;

  QVariantList list;
  RunOnMainThread([&]() { list = profiles_->Profiles(); });
  const auto made = FindProfile(list, "id", id);
  ASSERT_FALSE(made.isEmpty());
  EXPECT_EQ(made.value("name").toString(), "Travel");
  EXPECT_FALSE(made.value("current").toBool());

  // Twice is refused.
  QString again;
  RunOnMainThread([&]() { again = profiles_->create("travel"); });
  EXPECT_TRUE(again.isEmpty());
}

TEST_F(ProfilesTest, ExportsAndImportsAPackage) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const auto url = QUrl::fromLocalFile(dir.filePath("backup.gfp"));

  QString offered;
  RunOnMainThread([&]() { offered = profiles_->exportFileName(); });
  EXPECT_TRUE(offered.endsWith(".gfp"));

  // Too short a passphrase is refused before anything is written.
  auto events = Act([&](auto* p) { p->exportTo(url, "short"); });
  ASSERT_EQ(events.size(), 1);
  EXPECT_TRUE(events.front().startsWith("exported:0:"));
  EXPECT_FALSE(QFile::exists(url.toLocalFile()));

  // Counted in characters, as the desktop counts them: four emoji are four,
  // not the eight UTF-16 units they are stored as.
  const auto emoji =
      QString::fromUcs4(U"\U0001F511\U0001F511\U0001F511\U0001F511");
  ASSERT_GE(emoji.size(), kMinSecretLength);
  int counted = 0;
  RunOnMainThread([&]() { counted = profiles_->secretLength(emoji); });
  EXPECT_EQ(counted, 4);
  events = Act([&](auto* p) { p->exportTo(url, emoji); });
  ASSERT_EQ(events.size(), 1);
  EXPECT_TRUE(events.front().startsWith("exported:0:"));
  EXPECT_FALSE(QFile::exists(url.toLocalFile()));

  events = Act([&](auto* p) { p->exportTo(url, "a good passphrase"); });
  ASSERT_EQ(events.size(), 1);
  EXPECT_TRUE(events.front().startsWith("exported:1"))
      << events.front().toStdString();
  ASSERT_TRUE(QFile::exists(url.toLocalFile()));
  EXPECT_GT(QFileInfo(url.toLocalFile()).size(), 0);

  // Sealed: asked for, then asked again after a wrong one.
  events = Act([&](auto* p) { p->importFrom(url); });
  ASSERT_EQ(events.size(), 1);
  EXPECT_EQ(events.front(), "passphrase:");
  events = Act([&](auto* p) { p->importWith("not the passphrase"); });
  ASSERT_EQ(events.size(), 1);
  EXPECT_TRUE(events.front().startsWith("passphrase:"));
  EXPECT_GT(events.front().size(), QString("passphrase:").size());

  // Read: its name asked for, as the desktop asks, one free here offered.
  events = Act([&](auto* p) { p->importWith("a good passphrase"); });
  ASSERT_EQ(events.size(), 1);
  EXPECT_EQ(events.front(), "name:");
  QString open_name;
  RunOnMainThread([&]() { open_name = profiles_->CurrentName(); });
  EXPECT_EQ(offered_name_, open_name + " (2)");
  const auto free_name = offered_name_;

  // A name already here is refused, and asked for again, the name typed kept.
  const auto taken = " " + open_name.toUpper();
  events = Act([&](auto* p) { p->importAs(taken); });
  ASSERT_EQ(events.size(), 1);
  EXPECT_TRUE(events.front().startsWith("name:"));
  EXPECT_GT(events.front().size(), QString("name:").size());
  EXPECT_EQ(offered_name_, taken);

  events = Act([&](auto* p) { p->importAs(free_name); });
  ASSERT_EQ(events.size(), 1);
  EXPECT_TRUE(events.front().startsWith("imported:1"))
      << events.front().toStdString();
  ASSERT_FALSE(imported_id_.isEmpty());
  made_ << imported_id_;
  // Its key databases all travelled: nothing more to say of it.
  EXPECT_TRUE(imported_note_.isEmpty()) << imported_note_.toStdString();

  // A copy beside the original, named so the two can be told apart.
  QVariantList list;
  QString name;
  RunOnMainThread([&]() {
    list = profiles_->Profiles();
    name = profiles_->CurrentName();
  });
  const auto copy = FindProfile(list, "id", imported_id_);
  ASSERT_FALSE(copy.isEmpty());
  EXPECT_EQ(copy.value("name").toString(), name + " (2)");
  EXPECT_FALSE(copy.value("current").toBool());

  // Nothing of the packages is left in the cache.
  const QDir cache(
      QStandardPaths::writableLocation(QStandardPaths::CacheLocation) +
      "/profile-packages");
  EXPECT_TRUE(cache.entryList(QDir::Files).isEmpty());
}

// Dropped while its name is asked for: nothing is added, and the profile
// unpacked for it is not left behind.
TEST_F(ProfilesTest, AnImportDroppedAtItsNameAddsNothing) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const auto url = QUrl::fromLocalFile(dir.filePath("dropped.gfp"));
  auto events = Act([&](auto* p) { p->exportTo(url, "a good passphrase"); });
  ASSERT_EQ(events.size(), 1);
  ASSERT_TRUE(events.front().startsWith("exported:1"));

  int before = 0;
  RunOnMainThread(
      [&]() { before = static_cast<int>(profiles_->Profiles().size()); });
  const auto unpacked = [&]() {
    return QDir(ProfilesRoot())
        .entryList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::Hidden)
        .size();
  };
  const auto folders = unpacked();

  events = Act([&](auto* p) { p->importFrom(url); });
  ASSERT_EQ(events.size(), 1);
  ASSERT_EQ(events.front(), "passphrase:");
  events = Act([&](auto* p) { p->importWith("a good passphrase"); });
  ASSERT_EQ(events.size(), 1);
  ASSERT_EQ(events.front(), "name:");

  RunOnMainThread([&]() { profiles_->cancelImport(); });
  int after = 0;
  RunOnMainThread(
      [&]() { after = static_cast<int>(profiles_->Profiles().size()); });
  EXPECT_EQ(after, before);
  EXPECT_TRUE(PollUntil([&]() { return unpacked() == folders; }, 10000));

  // Nothing waits for a name any more.
  events = Act([&](auto* p) { p->importAs("Too Late"); });
  ASSERT_EQ(events.size(), 1);
  EXPECT_TRUE(events.front().startsWith("imported:0:"));
}

// The page hands the export's passphrase over before the save picker opens:
// held here, in secure memory, until the picker answers.
TEST_F(ProfilesTest, AnExportsPassphraseIsHeldUntilThePickerAnswers) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const auto url = QUrl::fromLocalFile(dir.filePath("held.gfp"));

  // Cancelled: forgotten, and nothing can be written with it.
  bool held = false;
  RunOnMainThread([&]() {
    profiles_->holdExportPassphrase("a good passphrase");
    held = profiles_->HoldsExportPassphrase();
    profiles_->dropExportPassphrase();
  });
  EXPECT_TRUE(held);
  auto events = Act([&](auto* p) { p->exportHeldTo(url); });
  ASSERT_EQ(events.size(), 1);
  EXPECT_TRUE(events.front().startsWith("exported:0:"));
  EXPECT_FALSE(QFile::exists(url.toLocalFile()));

  // Saved: written with it, and it is held no longer.
  events = Act([&](auto* p) {
    p->holdExportPassphrase("a good passphrase");
    p->exportHeldTo(url);
    held = p->HoldsExportPassphrase();
  });
  EXPECT_FALSE(held);
  ASSERT_EQ(events.size(), 1);
  EXPECT_TRUE(events.front().startsWith("exported:1"))
      << events.front().toStdString();
  EXPECT_TRUE(QFile::exists(url.toLocalFile()));
}

TEST_F(ProfilesTest, APageLeftWhileExportingLeavesNoPackageBehind) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const auto url = QUrl::fromLocalFile(dir.filePath("backup.gfp"));
  const auto scratch =
      QStandardPaths::writableLocation(QStandardPaths::CacheLocation) +
      "/profile-packages";
  // Hidden ones too: the package is written under a hidden name first.
  const auto packages = [&scratch]() {
    return QDir(scratch).entryList(QDir::Files | QDir::Hidden).size();
  };
  ProfilesController::RemoveLeftPackages();

  // Left at once: the package is still being written.
  RunOnMainThread([&]() {
    profiles_->exportTo(url, "a good passphrase");
    delete profiles_;
    profiles_ = nullptr;
  });
  // Written (it is there for two Argon2id derivations at least: sealing
  // and reading back), then gone with the work, though nobody heard how it
  // went: before, it stayed for good.
  ASSERT_TRUE(PollUntil([&]() { return packages() > 0; }, 30000))
      << "no package was written in " << scratch.toStdString();
  EXPECT_TRUE(PollUntil([&]() { return packages() == 0; }, 30000))
      << "a package stayed in " << scratch.toStdString();

  // One left by a run that ended: gone at the next start.
  QDir().mkpath(scratch);
  QFile left(scratch + "/left.gfp");
  ASSERT_TRUE(left.open(QIODevice::WriteOnly));
  left.close();
  ProfilesController::RemoveLeftPackages();
  EXPECT_EQ(packages(), 0);
}

TEST_F(ProfilesTest, AProfileLeftUnpackedIsGoneAtTheNextStart) {
  // An import waiting for its name when the application was killed: the
  // profile unpacked, its key in it unprotected.
  const auto left = ProfilesRoot() + "/.gfp-extract-left";
  ASSERT_TRUE(QDir().mkpath(left + "/profile/secure"));
  QFile key(left + "/profile/secure/app.key");
  ASSERT_TRUE(key.open(QIODevice::WriteOnly));
  key.write("unprotected");
  key.close();
  // Beside it, what is not an unpacked import: a profile's folder, and the
  // scratch of another purpose.
  const auto profile = ProfilesRoot() + "/sweep-neighbour";
  const auto staging = ProfilesRoot() + "/.gfp-staging-left";
  ASSERT_TRUE(QDir().mkpath(profile));
  ASSERT_TRUE(QDir().mkpath(staging));

  ProfilesController::RemoveLeftPackages();

  EXPECT_FALSE(QFileInfo::exists(left));
  EXPECT_TRUE(QFileInfo::exists(profile));
  EXPECT_TRUE(QFileInfo::exists(staging));

  QDir(profile).removeRecursively();
  QDir(staging).removeRecursively();
}

TEST_F(ProfilesTest, ImportRefusesWhatIsNotAPackage) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  QFile file(dir.filePath("not.gfp"));
  ASSERT_TRUE(file.open(QIODevice::WriteOnly));
  file.write("not a profile package");
  file.close();

  const auto events = Act(
      [&](auto* p) { p->importFrom(QUrl::fromLocalFile(file.fileName())); });
  ASSERT_EQ(events.size(), 1);
  EXPECT_TRUE(events.front().startsWith("imported:0:"));
  EXPECT_GT(events.front().size(), QString("imported:0:").size());
}

TEST_F(ProfilesTest, SwitchingRemembersTheChoiceAndRestarts) {
  QString id;
  RunOnMainThread([&]() { id = profiles_->create("Elsewhere"); });
  ASSERT_FALSE(id.isEmpty());
  made_ << id;

  // The open one: nothing to do.
  bool switched = false;
  RunOnMainThread([&]() {
    switched = profiles_->switchTo(ProfileSession::Instance().Profile().Id());
  });
  EXPECT_TRUE(switched);
  EXPECT_EQ(restarts_, 0);

  RunOnMainThread([&]() { switched = profiles_->switchTo("no-such-one"); });
  EXPECT_FALSE(switched);
  EXPECT_EQ(restarts_, 0);

  RunOnMainThread([&]() { switched = profiles_->switchTo(id); });
  EXPECT_TRUE(switched);
  EXPECT_EQ(restarts_, 1);

  // The next start names it, while it is there.
  const auto saved = qgetenv("GF_PROFILE");
  EXPECT_TRUE(ProfilesController::ApplyChosenProfile(InstalledRoot()));
  EXPECT_EQ(qEnvironmentVariable("GF_PROFILE"), id);

  // It will not open, say: the way back forgets it and starts again.
  EXPECT_TRUE(ProfilesController::OpenDefaultProfile(InstalledRoot()));
  EXPECT_EQ(restarts_, 2);
  EXPECT_FALSE(
      QFile::exists(ProfilesController::ChosenProfileFile(InstalledRoot())));
  qunsetenv("GF_PROFILE");
  EXPECT_FALSE(ProfilesController::ApplyChosenProfile(InstalledRoot()));
  EXPECT_TRUE(qEnvironmentVariable("GF_PROFILE").isEmpty());
  RunOnMainThread([&]() { switched = profiles_->switchTo(id); });
  ASSERT_TRUE(switched);
  EXPECT_EQ(restarts_, 3);

  DeleteProfile(ProfilesRoot(), id);
  made_.clear();
  qunsetenv("GF_PROFILE");
  EXPECT_FALSE(ProfilesController::ApplyChosenProfile(InstalledRoot()));
  EXPECT_TRUE(qEnvironmentVariable("GF_PROFILE").isEmpty());
  EXPECT_FALSE(
      QFile::exists(ProfilesController::ChosenProfileFile(InstalledRoot())));

  if (saved.isEmpty()) {
    qunsetenv("GF_PROFILE");
  } else {
    qputenv("GF_PROFILE", saved);
  }
}

}  // namespace GpgFrontend::Test::Mobile
