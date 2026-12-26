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

#include <QClipboard>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <chrono>
#include <thread>

#ifdef Q_OS_UNIX
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "MobileCryptoTest.h"
#include "core/function/openpgp/ChannelHandle.h"
#include "core/function/openpgp/KeyGroupRepository.h"
#include "core/function/rpgp/PasswordFetcher.h"
#include "core/module/GlobalRegisterTableKeys.h"
#include "core/module/ModuleManager.h"
#include "core/utils/GpgUtils.h"
#include "core/utils/IOUtils.h"
#include "core/utils/RustUtils.h"
#include "crypto/BiometricUnlock.h"
#include "crypto/KeySelection.h"
#include "crypto/WorkSelection.h"
#include "files/OutputActions.h"
#include "model/KeyActionsController.h"
#include "model/KeyCategoriesController.h"
#include "model/KeyDescription.h"
#include "model/KeyFilterModel.h"
#include "model/KeyGenProfilesController.h"
#include "model/KeyGroupsController.h"
#include "model/KeyImportController.h"
#include "model/KeyListController.h"
#include "shell/KeyGenSettingsStore.h"
#include "shell/rules/KeyExportRules.h"
#include "shell/rules/KeyGenProfile.h"
#include "shell/rules/KeyGroupRules.h"
#include "shell/rules/PassphraseEntryRules.h"

namespace GpgFrontend::Test::Mobile {

using GpgFrontend::Mobile::KeyActionsController;
using GpgFrontend::Mobile::KeyCategoriesController;
using GpgFrontend::Mobile::KeyGenProfilesController;
using GpgFrontend::Mobile::KeyImportController;
using GpgFrontend::Mobile::OutputActions;
using GpgFrontend::Mobile::PassphraseEntryName;
using GpgFrontend::Mobile::SetUnlockPlatformForTest;
using GpgFrontend::Mobile::UnlockPlatform;

namespace {

struct Finished {
  QString action;
  bool succeeded = false;
  QVariantMap detail;
};

auto HasKey(const QString& fingerprint) -> bool {
  const auto channel = UsableDefaultChannelHandle();
  GpgKeyRepository::GetInstance(channel).FlushKeyCache();
  return GpgKeyRepository::GetInstance(channel).GetKeyPtr(
             fingerprint.toUpper()) != nullptr;
}

}  // namespace

/// One controller of each, on the interface thread, as the pages have them.
class KeyActionsTest : public ::testing::Test {
 protected:
  KeyActionsController* actions_ = nullptr;
  KeyImportController* importer_ = nullptr;
  Finished last_;
  int finished_ = 0;
  int answered_ = 0;  ///< prompts Act() answered

  void SetUp() override {
    RunOnMainThread([this]() {
      actions_ = new KeyActionsController();
      importer_ = new KeyImportController();
      QObject::connect(actions_, &KeyActionsController::SignalFinished,
                       [this](const QString& action, bool ok,
                              const QVariantMap& detail) {
                         last_ = {action, ok, detail};
                         ++finished_;
                       });
    });
  }

  void TearDown() override {
    RunOnMainThread([]() { Broker()->CancelAll(); });
    RunOnMainThread([this]() {
      delete actions_;
      delete importer_;
    });
  }

  /// Run @p op and wait for its SignalFinished, answering a passphrase
  /// prompt with @p passphrase if one comes.
  auto Act(const std::function<void(KeyActionsController*)>& op,
           const QString& passphrase = {}) -> Finished {
    const int before = finished_;
    RunOnMainThread([this, &op]() { op(actions_); });
    EXPECT_TRUE(PollUntil(
        [this, before, &passphrase]() {
          if (!passphrase.isEmpty() && !CurrentRequest().isEmpty()) {
            Answer(passphrase);
            ++answered_;
          }
          int now = 0;
          RunOnMainThread([this, &now]() { now = finished_; });
          return now > before;
        },
        30000));
    Finished copy;
    RunOnMainThread([this, &copy]() { copy = last_; });
    return copy;
  }

  auto Import(const std::function<void(KeyImportController*)>& op)
      -> QVariantMap {
    RunOnMainThread([this, &op]() { op(importer_); });
    bool busy = true;
    EXPECT_TRUE(PollUntil(
        [this, &busy]() {
          RunOnMainThread([this, &busy]() { busy = importer_->Busy(); });
          return !busy;
        },
        30000));
    QVariantMap result;
    RunOnMainThread([this, &result]() { result = importer_->Result(); });
    return result;
  }
};

TEST_F(KeyActionsTest, TheRecommendedProfileComesFirst) {
  QVariantList profiles;
  RunOnMainThread([this, &profiles]() { profiles = actions_->Profiles(); });
  ASSERT_FALSE(profiles.isEmpty());
  EXPECT_TRUE(profiles.front().toMap().value("name").toString().contains(
      "P-384", Qt::CaseInsensitive));
  EXPECT_TRUE(profiles.front().toMap().value("warning").toString().isEmpty());
  // Each says the name it is stored under, which tells it from another
  // shown under the same translated name. The built-ins on 256-bit curves
  // are hidden, so none offered carries the warning.
  for (const auto& p : profiles) {
    const auto map = p.toMap();
    EXPECT_FALSE(map.value("storedName").toString().isEmpty());
    EXPECT_FALSE(map.value("storedName").toString().startsWith("Ed25519 /"));
    EXPECT_TRUE(map.value("warning").toString().isEmpty())
        << map.value("storedName").toString().toStdString();
  }
}

TEST_F(KeyActionsTest, AKeyIsGeneratedWithItsPassphrase) {
  const auto done = Act(
      [](auto* a) {
        a->generate("Carol Phone", "carol@mobile.example.invalid", 0, true);
      },
      "carol's passphrase");
  ASSERT_TRUE(done.succeeded) << done.detail.value("error").toString()
                                     .toStdString();
  EXPECT_EQ(done.action, "generate");
  const auto fpr = done.detail.value("fingerprint").toString();
  ASSERT_FALSE(fpr.isEmpty());
  ASSERT_TRUE(HasKey(fpr));
  // Asked for, so the key really is protected by it.
  EXPECT_GT(answered_, 0);

  const auto key = GpgKeyRepository::GetInstance(UsableDefaultChannelHandle())
                       .GetKeyPtr(fpr.toUpper());
  EXPECT_TRUE(key->IsHasEncrCap());
  EXPECT_TRUE(key->IsHasSignCap());
}

// As the desktop's wizard: a name, an email only if wanted, and a comment.
TEST_F(KeyActionsTest, AKeyIsMadeWithACommentAndNoEmail) {
  const auto done =
      Act([](auto* a) { a->generate("Kim Comment", "", 0, false, "phone"); });
  ASSERT_TRUE(done.succeeded)
      << done.detail.value("error").toString().toStdString();
  RunOnMainThread([&]() {
    KeyActionsController a;
    const auto d = a.describe(done.detail.value("fingerprint").toString());
    EXPECT_EQ(d.value("name").toString(), "Kim Comment");
    EXPECT_EQ(d.value("comment").toString(), "phone");
    EXPECT_TRUE(d.value("email").toString().isEmpty());
  });
}

// Each part of a user ID is judged on its own, as the desktop judges it.
TEST_F(KeyActionsTest, AUserIdIsCheckedPartByPart) {
  RunOnMainThread([]() {
    KeyActionsController a;
    auto c = a.checkIdentity("Lee", "", "");
    EXPECT_TRUE(c.value("ok").toBool());
    c = a.checkIdentity("", "lee@example.org", "");
    EXPECT_FALSE(c.value("ok").toBool());
    EXPECT_FALSE(c.value("name").toString().isEmpty());
    c = a.checkIdentity("Lee", "lee@", "x<y");
    EXPECT_FALSE(c.value("ok").toBool());
    EXPECT_TRUE(c.value("name").toString().isEmpty());
    EXPECT_FALSE(c.value("email").toString().isEmpty());
    EXPECT_FALSE(c.value("comment").toString().isEmpty());
  });
  const auto done = Act(
      [](auto* a) { a->generate("Lee", "lee@example.org", 0, false, "(x)"); });
  EXPECT_FALSE(done.succeeded);
  EXPECT_FALSE(done.detail.value("error").toString().isEmpty());
}

TEST_F(KeyActionsTest, AnUnknownProfileIsRefused) {
  const auto done = Act([](auto* a) {
    a->generate("Nobody", "nobody@mobile.example.invalid", 999, false);
  });
  EXPECT_FALSE(done.succeeded);
  EXPECT_FALSE(done.detail.value("error").toString().isEmpty());
}

// A passphrase saved for biometric unlock goes with its key.
TEST_F(KeyActionsTest, DeletingAKeyForgetsItsSavedPassphrases) {
  const auto made = Act([](auto* a) {
    a->generate("Una Phone", "una@mobile.example.invalid", 0, false);
  });
  ASSERT_TRUE(made.succeeded);
  const auto fpr = made.detail.value("fingerprint").toString();

  QStringList forgotten;
  RunOnMainThread([&forgotten]() {
    auto platform = UnlockPlatform::System();
    platform.forget_secret = [&forgotten](const QString& entry) {
      forgotten << entry;
    };
    SetUnlockPlatformForTest(platform);
  });
  const auto deleted = Act([&fpr](auto* a) { a->remove(fpr); });
  RunOnMainThread([]() { SetUnlockPlatformForTest(std::nullopt); });

  ASSERT_TRUE(deleted.succeeded);
  EXPECT_TRUE(deleted.detail.isEmpty());
  EXPECT_TRUE(forgotten.contains(PassphraseEntryName(fpr)));
}

TEST_F(KeyActionsTest, ExportDeleteAndImportFromAFile) {
  const auto made = Act([](auto* a) {
    a->generate("Dave Phone", "dave@mobile.example.invalid", 0, false);
  });
  ASSERT_TRUE(made.succeeded);
  const auto fpr = made.detail.value("fingerprint").toString();

  // Exported: the public key only.
  const auto exported = Act([&fpr](auto* a) { a->exportPublic(fpr); });
  ASSERT_TRUE(exported.succeeded);
  const auto armored = exported.detail.value("armored").toString();
  EXPECT_TRUE(armored.startsWith("-----BEGIN PGP PUBLIC KEY BLOCK-----"));
  EXPECT_FALSE(armored.contains("PRIVATE KEY"));
  QVariantMap own;
  RunOnMainThread([&]() { own = actions_->describe(fpr); });
  ASSERT_FALSE(own.value("capabilities").toString().isEmpty());

  // Deleted: gone, secret part and all.
  const auto deleted = Act([&fpr](auto* a) { a->remove(fpr); });
  ASSERT_TRUE(deleted.succeeded);
  EXPECT_FALSE(HasKey(fpr));

  // Back from a file, as a picker would hand it over.
  QTemporaryDir dir;
  const auto path = dir.filePath("dave.asc");
  QFile file(path);
  ASSERT_TRUE(file.open(QIODevice::WriteOnly));
  file.write(armored.toUtf8());
  file.close();

  const auto imported = Import(
      [&path](auto* i) { i->importFile(QUrl::fromLocalFile(path)); });
  EXPECT_EQ(imported.value("imported").toInt(), 1);
  EXPECT_EQ(imported.value("secretImported").toInt(), 0);
  EXPECT_TRUE(HasKey(fpr));

  // Someone else's key, as it now is here: it still certifies and signs
  // (what a signature is checked against), not only encrypts.
  QVariantMap theirs;
  RunOnMainThread([&]() { theirs = actions_->describe(fpr); });
  EXPECT_FALSE(theirs.value("hasSecret").toBool());
  EXPECT_EQ(theirs.value("capabilities").toString(),
            own.value("capabilities").toString());
  EXPECT_TRUE(theirs.value("capabilities").toString().contains("S"));
}

// A key already here that an import adds to (here a user ID; a revocation
// alike) is updated, and said to be: "no key was imported" hid it, and the
// key list kept the key as it was.
TEST_F(KeyActionsTest, AnUpdateToAKeyHereIsAnImport) {
  const auto made = Act([](auto* a) {
    a->generate("Uma Phone", "uma@mobile.example.invalid", 0, false);
  });
  ASSERT_TRUE(made.succeeded);
  const auto fpr = made.detail.value("fingerprint").toString();
  const auto exported = Act([&fpr](auto* a) { a->exportPublic(fpr); });
  ASSERT_TRUE(exported.succeeded);
  const auto before = exported.detail.value("armored").toString();

  const auto added = Act([&](auto* a) {
    a->addUid(fpr, "Uma Work", "uma.work@mobile.example.invalid", "");
  });
  ASSERT_TRUE(added.succeeded)
      << added.detail.value("error").toString().toStdString();
  const auto again = Act([&fpr](auto* a) { a->exportPublic(fpr); });
  ASSERT_TRUE(again.succeeded);
  const auto after = again.detail.value("armored").toString();

  // As someone else has it: the key as it was first.
  ASSERT_TRUE(Act([&fpr](auto* a) { a->remove(fpr); }).succeeded);
  const auto first = Import([&before](auto* i) { i->importText(before); });
  EXPECT_EQ(first.value("imported").toInt(), 1);
  EXPECT_EQ(first.value("updated").toInt(), 0);
  // Graded by the shell, as the desktop's import report is.
  EXPECT_EQ(first.value("outcome").toString(), "changed");

  // Then its update.
  bool told = false;
  QMetaObject::Connection connection;
  RunOnMainThread([&]() {
    connection =
        QObject::connect(importer_, &KeyImportController::SignalFinished,
                         [&told](bool imported) { told = imported; });
  });
  const auto update = Import([&after](auto* i) { i->importText(after); });
  RunOnMainThread([&]() { QObject::disconnect(connection); });
  EXPECT_EQ(update.value("imported").toInt(), 0);
  EXPECT_EQ(update.value("updated").toInt(), 1);
  EXPECT_TRUE(told);
}

TEST_F(KeyActionsTest, AFileThatIsNotAKeyImportsNothing) {
  QTemporaryDir dir;
  const auto path = dir.filePath("notes.txt");
  QFile file(path);
  ASSERT_TRUE(file.open(QIODevice::WriteOnly));
  file.write("just some notes");
  file.close();

  const auto result = Import(
      [&path](auto* i) { i->importFile(QUrl::fromLocalFile(path)); });
  EXPECT_EQ(result.value("imported").toInt(), 0);

  EXPECT_FALSE(result.contains("problem"));

  // One that cannot be opened, or is far too large for keys, says so: not
  // the same as one that holds no key.
  const auto missing = Import([&dir](auto* i) {
    i->importFile(QUrl::fromLocalFile(dir.filePath("no-such-file.asc")));
  });
  EXPECT_EQ(missing.value("problem").toString(), "unreadable");
  EXPECT_FALSE(missing.contains("considered"));

  const auto big_path = dir.filePath("big.asc");
  QFile big(big_path);
  ASSERT_TRUE(big.open(QIODevice::WriteOnly));
  ASSERT_TRUE(big.resize(kMaxKeyFileBytes + 1));
  big.close();
  const auto too_large = Import([&big_path](auto* i) {
    i->importFile(QUrl::fromLocalFile(big_path));
  });
  EXPECT_EQ(too_large.value("problem").toString(), "too_large");
}

// The clipboard is read only when asked, and what it says decides: nothing
// to import, text that is no key, or a key.
TEST_F(KeyActionsTest, KeysAreImportedFromTheClipboard) {
  const auto made = Act([](auto* a) {
    a->generate("Clip Board", "clip@mobile.example.invalid", 0, false);
  });
  ASSERT_TRUE(made.succeeded);
  const auto fpr = made.detail.value("fingerprint").toString();
  const auto exported = Act([&fpr](auto* a) { a->exportPublic(fpr); });
  ASSERT_TRUE(exported.succeeded);
  const auto armored = exported.detail.value("armored").toString();
  ASSERT_TRUE(Act([&fpr](auto* a) { a->remove(fpr); }).succeeded);

  // Empty, or only white space: nothing is started.
  bool started = true;
  RunOnMainThread([&]() {
    QGuiApplication::clipboard()->setText(QStringLiteral("  \n "));
    started = importer_->importClipboard();
  });
  EXPECT_FALSE(started);

  // Text that is no key: read, and nothing imported.
  const auto notes = Import([](auto* i) {
    QGuiApplication::clipboard()->setText(QStringLiteral("just some notes"));
    EXPECT_TRUE(i->importClipboard());
  });
  EXPECT_EQ(notes.value("imported").toInt(), 0);

  // A key block: imported.
  const auto imported = Import([&armored](auto* i) {
    QGuiApplication::clipboard()->setText(armored);
    EXPECT_TRUE(i->importClipboard());
  });
  EXPECT_EQ(imported.value("imported").toInt(), 1);
  EXPECT_TRUE(HasKey(fpr));
  RunOnMainThread([]() { QGuiApplication::clipboard()->clear(); });
}

// Quick Generate makes the default profile named in Settings or nothing:
// never another in its place, as on the desktop.
TEST_F(KeyActionsTest, QuickGenerateNeverFallsBackToAnotherProfile) {
  QString fine;
  RunOnMainThread([&]() { fine = actions_->quickProblem(); });
  EXPECT_TRUE(fine.isEmpty()) << fine.toStdString();

  const auto before = LoadKeyGenSettings();
  auto missing = before;
  missing.default_profile = "No Such Profile";
  StoreKeyGenSettings(missing);
  QString refused;
  RunOnMainThread([&]() { refused = actions_->quickProblem(); });
  StoreKeyGenSettings(before);
  EXPECT_FALSE(refused.isEmpty());
}

// An import is key work under way: a key database is not switched under it
// (KeyDatabasesController::WorkUnderWay()), as under a key action.
TEST_F(KeyActionsTest, AnImportIsKeyWorkUnderWay) {
  bool during = false;
  RunOnMainThread([&]() {
    importer_->importText("-----BEGIN PGP PUBLIC KEY BLOCK-----\n");
    during = KeyActionsController::AnyRunning();
  });
  EXPECT_TRUE(during);
  bool busy = true;
  ASSERT_TRUE(PollUntil(
      [&]() {
        RunOnMainThread([&]() { busy = importer_->Busy(); });
        return !busy;
      },
      30000));
  EXPECT_FALSE(KeyActionsController::AnyRunning());
}

// Key work runs as every engine operation runs: admitted on its key
// database and counted, not posted to the engine's thread past the lease
// that keeps the database from being reclaimed under it.
TEST_F(KeyActionsTest, AKeyActionRunsAsAnEngineOperation) {
  const auto runs = []() {
    return Module::RetrieveRTValueTypedOrDefault<qint64>(
        Module::kGRTCoreNamespace,
        Module::GRTOperationStatKey(QStringLiteral("mobile_key_delete"),
                                    QStringLiteral("run")),
        0);
  };
  const auto before = runs();
  const auto done = Act(
      [](auto* a) { a->remove("0000000000000000000000000000000000000000"); });
  EXPECT_FALSE(done.succeeded);
  EXPECT_EQ(runs(), before + 1);
}

#ifdef Q_OS_UNIX
// An import holds its key database from the first byte it reads: a picked
// document that a provider is slow to hand over keeps it held, so a reload
// cannot reclaim it under the import.
TEST_F(KeyActionsTest, AnImportHoldsItsKeyDatabaseWhileItReads) {
  const auto channel = UsableDefaultChannelHandle();
  ASSERT_TRUE(IsLiveChannelHandle(channel));
  const auto running = LookupChannelHandle(channel).operations;

  // A pipe: the import's read waits in open() until something writes.
  QTemporaryDir dir;
  const auto slow = QFile::encodeName(dir.filePath("slow.asc"));
  ASSERT_EQ(mkfifo(slow.constData(), 0600), 0);
  RunOnMainThread([&]() {
    importer_->importFile(QUrl::fromLocalFile(QFile::decodeName(slow)));
  });
  const auto held = PollUntil(
      [&]() { return LookupChannelHandle(channel).operations > running; },
      3000);

  // Nothing written: the read ends with nothing in it.
  int writer = -1;
  ASSERT_TRUE(PollUntil(
      [&]() {
        writer = ::open(slow.constData(), O_WRONLY | O_NONBLOCK);
        return writer >= 0;
      },
      30000));
  ::close(writer);
  bool busy = true;
  ASSERT_TRUE(PollUntil(
      [&]() {
        RunOnMainThread([&]() { busy = importer_->Busy(); });
        return !busy;
      },
      30000));

  EXPECT_TRUE(held);
  EXPECT_EQ(LookupChannelHandle(channel).operations, running);
}
#endif

// A post-quantum key's new encryption subkey is a hybrid, both halves of
// it: ML-KEM alone names no algorithm the engine makes.
TEST_F(KeyActionsTest, APostQuantumKeyGetsAHybridEncryptionSubkey) {
  QVariantList profiles;
  RunOnMainThread([this, &profiles]() { profiles = actions_->Profiles(); });
  int pqc = -1;
  for (int i = 0; i < profiles.size(); ++i) {
    if (profiles.at(i)
            .toMap()
            .value("storedName")
            .toString()
            .startsWith("ML-DSA-65")) {
      pqc = i;
    }
  }
  if (pqc < 0) GTEST_SKIP() << "the engine makes no ML-DSA key";
  const auto made = Act([pqc](auto* a) {
    a->generate("Quantum Safe", "pqc@mobile.example.invalid", pqc, false);
  });
  ASSERT_TRUE(made.succeeded)
      << made.detail.value("error").toString().toStdString();
  const auto fpr = made.detail.value("fingerprint").toString();

  const auto added =
      Act([&](auto* a) { a->addSubkey(fpr, "encrypt", "forever", false); });
  EXPECT_TRUE(added.succeeded)
      << added.detail.value("error").toString().toStdString();
  ASSERT_TRUE(Act([&fpr](auto* a) { a->remove(fpr); }).succeeded);
}

// A secret key's backup imported over its public key, already here: the
// secret part is told and the list read again, not "already have these".
TEST_F(KeyActionsTest, TheSecretPartOfAKeyAlreadyHereIsTold) {
  const auto made = Act([](auto* a) {
    a->generate("Secret Later", "later@mobile.example.invalid", 0, false);
  });
  ASSERT_TRUE(made.succeeded);
  const auto fpr = made.detail.value("fingerprint").toString();

  QTemporaryDir dir;
  QString name;
  RunOnMainThread([&]() { name = actions_->secretKeyFileName(fpr); });
  const auto path = dir.filePath(name);
  ASSERT_TRUE(Act([&](auto* a) {
                a->exportSecret(fpr, QUrl::fromLocalFile(path));
              }).succeeded);
  const auto pub = Act([&fpr](auto* a) { a->exportPublic(fpr); });
  ASSERT_TRUE(pub.succeeded);
  const auto armored = pub.detail.value("armored").toString();

  // Only its public part here.
  ASSERT_TRUE(Act([&fpr](auto* a) { a->remove(fpr); }).succeeded);
  ASSERT_EQ(Import([&armored](auto* i) { i->importText(armored); })
                .value("imported")
                .toInt(),
            1);

  bool told = false;
  QMetaObject::Connection connection;
  RunOnMainThread([&]() {
    connection =
        QObject::connect(importer_, &KeyImportController::SignalFinished,
                         [&told](bool imported) { told = imported; });
  });
  const auto secret =
      Import([&path](auto* i) { i->importFile(QUrl::fromLocalFile(path)); });
  RunOnMainThread([&]() { QObject::disconnect(connection); });
  EXPECT_EQ(secret.value("imported").toInt(), 0);
  EXPECT_EQ(secret.value("secretAdded").toInt(), 1);
  EXPECT_TRUE(told);
  QVariantMap back;
  RunOnMainThread([&]() { back = actions_->describe(fpr); });
  EXPECT_TRUE(back.value("hasSecret").toBool());
  ASSERT_TRUE(Act([&fpr](auto* a) { a->remove(fpr); }).succeeded);
}

// A backup of the secret key goes to a file, never through QML; a key with
// no secret part here has none to back up.
TEST_F(KeyActionsTest, TheSecretKeyIsBackedUpToAFile) {
  const auto made = Act([](auto* a) {
    a->generate("Back Up", "backup@mobile.example.invalid", 0, false);
  });
  ASSERT_TRUE(made.succeeded);
  const auto fpr = made.detail.value("fingerprint").toString();

  QString name;
  RunOnMainThread([&]() { name = actions_->secretKeyFileName(fpr); });
  // Named as the desktop names a full secret export.
  QVariantMap described;
  RunOnMainThread([&]() { described = actions_->describe(fpr); });
  EXPECT_EQ(name, GpgFrontend::Shell::ExportKeyFileName(
                      "Back Up", "backup@mobile.example.invalid",
                      described.value("keyId").toString(), "full_secret"));
  EXPECT_TRUE(name.startsWith("Back_Up")) << name.toStdString();

  QTemporaryDir dir;
  const auto path = dir.filePath(name);
  const auto saved =
      Act([&](auto* a) { a->exportSecret(fpr, QUrl::fromLocalFile(path)); });
  ASSERT_TRUE(saved.succeeded)
      << saved.detail.value("error").toString().toStdString();
  EXPECT_EQ(saved.action, "export_secret");
  EXPECT_TRUE(saved.detail.isEmpty());
  QFile file(path);
  ASSERT_TRUE(file.open(QIODevice::ReadOnly));
  const auto backup = file.readAll();
  file.close();
  EXPECT_TRUE(backup.startsWith("-----BEGIN PGP PRIVATE KEY BLOCK-----"));

  // Deleted, then back from the backup with its secret part.
  ASSERT_TRUE(Act([&fpr](auto* a) { a->remove(fpr); }).succeeded);
  const auto restored =
      Import([&path](auto* i) { i->importFile(QUrl::fromLocalFile(path)); });
  EXPECT_EQ(restored.value("secretImported").toInt(), 1);
  EXPECT_EQ(restored.value("secretAdded").toInt(), 0);
  QVariantMap back;
  RunOnMainThread([&]() { back = actions_->describe(fpr); });
  EXPECT_TRUE(back.value("hasSecret").toBool());

  // Only the public part here: nothing written.
  const auto pub = Act([&fpr](auto* a) { a->exportPublic(fpr); });
  ASSERT_TRUE(pub.succeeded);
  ASSERT_TRUE(Act([&fpr](auto* a) { a->remove(fpr); }).succeeded);
  const auto pub_path = dir.filePath("public.asc");
  QFile pub_file(pub_path);
  ASSERT_TRUE(pub_file.open(QIODevice::WriteOnly));
  pub_file.write(pub.detail.value("armored").toString().toUtf8());
  pub_file.close();
  Import(
      [&pub_path](auto* i) { i->importFile(QUrl::fromLocalFile(pub_path)); });
  ASSERT_TRUE(HasKey(fpr));
  const auto refused = Act([&](auto* a) {
    a->exportSecret(fpr, QUrl::fromLocalFile(dir.filePath("none.asc")));
  });
  EXPECT_FALSE(refused.succeeded);
  EXPECT_FALSE(QFileInfo::exists(dir.filePath("none.asc")));
}

// A certificate kept for later leaves the key as it is; revoking the key
// applies one at once, and a revoked key is changed no more: it is shared,
// backed up or deleted, as the desktop hides the rest.
TEST_F(KeyActionsTest, AKeyIsRevokedAndThenOnlySharedOrDeleted) {
  const auto made = Act([](auto* a) {
    a->generate("Rev Oked", "rev.oked@mobile.example.invalid", 0, false);
  });
  ASSERT_TRUE(made.succeeded);
  const auto fpr = made.detail.value("fingerprint").toString();
  const auto describe = [&]() {
    QVariantMap key;
    RunOnMainThread([&]() { key = actions_->describe(fpr); });
    return key;
  };

  QString name;
  RunOnMainThread([&]() { name = actions_->revocationFileName(fpr); });
  EXPECT_TRUE(name.startsWith("Rev_Oked")) << name.toStdString();
  EXPECT_TRUE(name.endsWith(".rev")) << name.toStdString();

  QTemporaryDir dir;
  const auto path = dir.filePath(name);
  const auto saved = Act([&](auto* a) {
    a->saveRevocation(fpr, QUrl::fromLocalFile(path), 1, "kept for later");
  });
  ASSERT_TRUE(saved.succeeded)
      << saved.detail.value("error").toString().toStdString();
  auto [read, certificate] = ReadFileGFBuffer(path);
  ASSERT_TRUE(read);
  // It names this key, and the key is not revoked by it.
  const auto target = RevocationCertificateTarget(certificate);
  ASSERT_FALSE(target.isEmpty());
  EXPECT_TRUE(fpr.toUpper().endsWith(target.toUpper())) << target.toStdString();
  EXPECT_FALSE(describe().value("revoked").toBool());
  EXPECT_TRUE(describe().value("can").toMap().value("addSubkey").toBool());
  EXPECT_TRUE(describe().value("can").toMap().value("revokeKey").toBool());

  const auto revoked =
      Act([&](auto* a) { a->revokeKey(fpr, 3, "no longer used"); });
  ASSERT_TRUE(revoked.succeeded)
      << revoked.detail.value("error").toString().toStdString();
  EXPECT_EQ(revoked.action, "revoke_key");
  const auto key = describe();
  EXPECT_TRUE(key.value("revoked").toBool());
  EXPECT_EQ(key.value("status").toString(), "revoked");
  const auto can = key.value("can").toMap();
  for (const auto* edit :
       {"addSubkey", "setExpiration", "revokeSubkey", "deleteSubkey",
        "changePassphrase", "addUid", "setPrimaryUid", "revokeUid", "deleteUid",
        "revokeKey", "saveRevocation"}) {
    EXPECT_FALSE(can.value(edit).toBool()) << edit;
  }

  // Once is enough.
  const auto again = Act([&](auto* a) { a->revokeKey(fpr, 0, {}); });
  EXPECT_FALSE(again.succeeded);

  // Still shared and deleted.
  EXPECT_TRUE(Act([&fpr](auto* a) { a->exportPublic(fpr); }).succeeded);
  EXPECT_TRUE(Act([&fpr](auto* a) { a->remove(fpr); }).succeeded);
}

TEST_F(KeyActionsTest, AKeyIsDescribedAsTheDesktopDescribesIt) {
  const auto made = Act([](auto* a) {
    a->generate("Erin Details", "erin.details@mobile.example.invalid", 0,
                false);
  });
  ASSERT_TRUE(made.succeeded);
  const auto fpr = made.detail.value("fingerprint").toString();

  QVariantMap key;
  RunOnMainThread([&]() { key = actions_->describe(fpr); });
  ASSERT_FALSE(key.isEmpty());
  EXPECT_EQ(key.value("name").toString(), "Erin Details");
  EXPECT_EQ(key.value("fingerprint").toString().toUpper(), fpr.toUpper());
  EXPECT_TRUE(key.value("hasSecret").toBool());
  EXPECT_TRUE(key.value("primarySecret").toBool());
  // The mark the key lists show, from the same rule.
  EXPECT_EQ(key.value("secretState").toString(), "full");
  EXPECT_GT(key.value("version").toInt(), 0);
  EXPECT_FALSE(key.value("algorithm").toString().isEmpty());
  EXPECT_TRUE(key.value("usage").toMap().value("sign").toBool());

  const auto uids = key.value("uids").toList();
  ASSERT_EQ(uids.size(), 1);
  EXPECT_TRUE(uids.first().toMap().value("primary").toBool());
  EXPECT_EQ(uids.first().toMap().value("email").toString(),
            "erin.details@mobile.example.invalid");

  // The primary key first, then its subkeys.
  const auto subkeys = key.value("subkeys").toList();
  ASSERT_GE(subkeys.size(), 2);
  EXPECT_TRUE(subkeys.at(0).toMap().value("primary").toBool());
  EXPECT_TRUE(
      subkeys.at(0).toMap().value("usage").toMap().value("certify").toBool());
  EXPECT_FALSE(subkeys.at(1).toMap().value("primary").toBool());

  // What the key can do is what its parts can do together, in GnuPG's
  // order; each part says what it does itself (the primary certifies, the
  // encryption subkey encrypts), never what another part does.
  QString together;
  for (const auto& sub : subkeys)
    together += sub.toMap()["capabilities"].toString();
  QString expected;
  for (const auto letter : QStringLiteral("CESA")) {
    if (together.contains(letter)) expected += letter;
  }
  EXPECT_EQ(key.value("capabilities").toString(), expected);
  EXPECT_TRUE(expected.startsWith("C"));
  EXPECT_TRUE(subkeys.at(0).toMap()["capabilities"].toString().contains("C"));
  EXPECT_FALSE(subkeys.at(1).toMap()["capabilities"].toString().contains("C"));

  QVariantList validities;
  RunOnMainThread([&]() { validities = actions_->Validities(); });
  ASSERT_FALSE(validities.isEmpty());
  EXPECT_EQ(validities.last().toMap().value("id").toString(), "forever");

  const auto can = key.value("can").toMap();
  EXPECT_TRUE(can.value("addSubkey").toBool());
  EXPECT_TRUE(can.value("setExpiration").toBool());

  RunOnMainThread([&]() {
    EXPECT_TRUE(actions_->describe("0000000000000000000000000000000000000000")
                    .isEmpty());
  });
}

TEST_F(KeyActionsTest, SubkeysAreAddedReDatedRevokedAndDeleted) {
  const auto made = Act([](auto* a) {
    a->generate("Fay Subkeys", "fay.subkeys@mobile.example.invalid", 0, false);
  });
  ASSERT_TRUE(made.succeeded);
  const auto fpr = made.detail.value("fingerprint").toString();
  const auto subkeys = [&]() {
    QVariantList list;
    RunOnMainThread(
        [&]() { list = actions_->describe(fpr).value("subkeys").toList(); });
    return list;
  };
  const auto before = subkeys();
  // What the sheet offers is the desktop's rule: anything this key's engine
  // can make for the purpose; nothing for a key not found.
  RunOnMainThread([&]() {
    KeyGenProfilesController profiles;
    const auto purposes = profiles.subkeyPurposesFor(fpr);
    EXPECT_TRUE(purposes.contains("encrypt"));
    EXPECT_TRUE(purposes.contains("sign"));
    EXPECT_TRUE(
        profiles.subkeyPurposesFor("0000000000000000000000000000000000000000")
            .isEmpty());
    // And the algorithm Expert Mode starts from: this key's own curve.
    for (const auto& purpose : purposes) {
      const auto algo = profiles.suggestSubkeyFor(fpr, purpose);
      EXPECT_EQ(algo.value("id"), "nistp384") << purpose.toStdString();
    }
    EXPECT_TRUE(profiles
                    .suggestSubkeyFor(
                        "0000000000000000000000000000000000000000", "encrypt")
                    .isEmpty());
  });
  // The subkey with @p fingerprint, as the key now lists it. The new one is
  // found by its fingerprint: where the engine puts it among the others is
  // its own matter (made in the same second, it went before the key's
  // encryption subkey).
  const auto find = [&](const QString& fingerprint) {
    for (const auto& s : subkeys()) {
      if (s.toMap().value("fingerprint").toString() == fingerprint)
        return s.toMap();
    }
    return QVariantMap{};
  };

  // A signing subkey, of the primary key's own family, for a year.
  const auto added =
      Act([&](auto* a) { a->addSubkey(fpr, "sign", "1y", false); });
  ASSERT_TRUE(added.succeeded)
      << added.detail.value("error").toString().toStdString();
  const auto list = subkeys();
  ASSERT_EQ(list.size(), before.size() + 1);
  // The one whose fingerprint was not there before (the others' indexes may
  // have moved).
  QStringList known;
  for (const auto& s : before)
    known << s.toMap().value("fingerprint").toString();
  QVariantMap newest;
  for (const auto& s : list) {
    if (!known.contains(s.toMap().value("fingerprint").toString()))
      newest = s.toMap();
  }
  ASSERT_FALSE(newest.isEmpty());
  EXPECT_TRUE(newest.value("usage").toMap().value("sign").toBool());
  EXPECT_FALSE(newest.value("usage").toMap().value("encrypt").toBool());
  const auto expires = newest.value("expires").toDateTime();
  EXPECT_TRUE(expires.isValid());
  EXPECT_LT(qAbs(expires.daysTo(QDateTime::currentDateTime().addYears(1))), 2);
  const auto sub = newest.value("fingerprint").toString();

  // Made never to expire.
  const auto dated =
      Act([&](auto* a) { a->setExpiration(fpr, sub, "forever"); });
  ASSERT_TRUE(dated.succeeded)
      << dated.detail.value("error").toString().toStdString();
  EXPECT_FALSE(find(sub).value("expires").toDateTime().isValid());

  // Revoked: still listed, and marked so.
  const auto revoked =
      Act([&](auto* a) { a->revokeSubkey(fpr, sub, 3, "no longer used"); });
  ASSERT_TRUE(revoked.succeeded)
      << revoked.detail.value("error").toString().toStdString();
  EXPECT_TRUE(find(sub).value("revoked").toBool());

  // Deleted: gone.
  const auto deleted = Act([&](auto* a) { a->deleteSubkey(fpr, sub); });
  ASSERT_TRUE(deleted.succeeded);
  EXPECT_EQ(subkeys().size(), before.size());
  EXPECT_TRUE(find(sub).isEmpty());

  // The primary key is no subkey to delete or revoke.
  const auto primary = Act([&](auto* a) { a->deleteSubkey(fpr, fpr); });
  EXPECT_FALSE(primary.succeeded);
  const auto unknown =
      Act([&](auto* a) { a->addSubkey(fpr, "launch", "forever", false); });
  EXPECT_FALSE(unknown.succeeded);
}

TEST_F(KeyActionsTest, ProfilesAreEditedAsTheDesktopEditsThem) {
  // The test profile's own settings, put back at the end.
  const auto before = LoadKeyGenSettings();
  RunOnMainThread([&]() {
    KeyGenProfilesController profiles;
    KeyGenProfilesController other;
    auto list = profiles.Profiles();
    ASSERT_EQ(other.Profiles().size(), list.size());
    ASSERT_FALSE(list.isEmpty());
    const auto first = list.first().toMap();
    EXPECT_TRUE(first.value("available").toBool());
    // Exactly one is what Create a key starts from, chosen or not.
    int defaults = 0;
    for (const auto& p : list)
      defaults += p.toMap().value("isDefault").toBool();
    EXPECT_EQ(defaults, 1);
    EXPECT_FALSE(first.value("algorithms").toString().isEmpty());

    // A copy under a new name: added, and offered for generating.
    auto copy = first;
    copy["storedName"] = "Phone Test Profile";
    copy["description"] = "Made on the phone.";
    EXPECT_EQ(profiles.save(-1, copy), "");
    list = profiles.Profiles();
    EXPECT_EQ(list.last().toMap().value("name").toString(),
              "Phone Test Profile");
    const auto added = list.size() - 1;

    // A name already taken is refused, with the reason.
    EXPECT_FALSE(profiles.save(-1, copy).isEmpty());
    // So is a profile that cannot be made here.
    auto broken = copy;
    broken["storedName"] = "Phone Broken Profile";
    broken["primary"] = QVariantMap{{"id", "nothing"}, {"type", ""}};
    EXPECT_FALSE(profiles.save(-1, broken).isEmpty());

    // The default follows a rename.
    profiles.setDefault(added);
    copy["storedName"] = "Phone Renamed Profile";
    EXPECT_EQ(profiles.save(added, copy), "");
    EXPECT_TRUE(
        profiles.Profiles().at(added).toMap().value("isDefault").toBool());
    EXPECT_EQ(LoadStoredKeyGenProfiles().default_profile,
              "Phone Renamed Profile");

    // Another page's controller hears of a change made here, and Create a
    // key's list too: an index it holds is never an older list's.
    QSignalSpy heard(&other, &KeyGenProfilesController::SignalProfilesChanged);
    KeyActionsController offering;
    QSignalSpy offered(&offering, &KeyActionsController::SignalProfilesChanged);
    profiles.move(0, 0);  // nowhere: nothing to tell
    EXPECT_EQ(heard.count(), 0);
    profiles.move(0, 1);
    EXPECT_EQ(heard.count(), 1);
    EXPECT_EQ(offered.count(), 1);
    profiles.move(1, 0);

    // Another page's controller, which read them before the change, does not
    // write its older copy back over it.
    other.setDefault(0);
    bool kept = false;
    for (const auto& p : LoadStoredKeyGenProfiles().profiles) {
      kept |= p.name == "Phone Renamed Profile";
    }
    EXPECT_TRUE(kept);
    profiles.setDefault(added);

    // Shared with KeyActionsController, which offers it once told.
    KeyActionsController actions;
    bool named = false;
    for (const auto& p : actions.Profiles()) {
      named |= p.toMap().value("name").toString() == "Phone Renamed Profile";
    }
    EXPECT_TRUE(named);

    // Moved: the order Create a key lists them in.
    const auto second = profiles.Profiles().at(1).toMap().value("storedName");
    profiles.move(1, 0);
    EXPECT_EQ(profiles.Profiles().first().toMap().value("storedName"), second);
    profiles.move(0, 99);  // nowhere: nothing happens
    EXPECT_EQ(profiles.Profiles().first().toMap().value("storedName"), second);

    // Expert Mode is remembered, in the desktop's setting.
    const auto expert = profiles.ExpertMode();
    profiles.SetExpertMode(!expert);
    EXPECT_EQ(LoadKeyGenSettings().expert_mode, !expert);
    EXPECT_EQ(KeyGenProfilesController().ExpertMode(), !expert);
    profiles.SetExpertMode(expert);

    // The default can be neither hidden nor removed, as on the desktop:
    // Create a key would start from nothing. The list says why.
    const auto renamed = profiles.Profiles().at(added).toMap();
    EXPECT_FALSE(renamed.value("deleteRefusal").toString().isEmpty());
    EXPECT_FALSE(renamed.value("hideRefusal").toString().isEmpty());
    auto hidden = renamed;
    hidden["hidden"] = true;
    EXPECT_FALSE(profiles.save(added, hidden).isEmpty());
    EXPECT_FALSE(
        profiles.Profiles().at(added).toMap().value("hidden").toBool());
    EXPECT_FALSE(profiles.remove(added).isEmpty());
    // One gone meanwhile (another page) says so, as every edit refused does.
    EXPECT_EQ(profiles.setDefault(9999), "That profile is no longer there.");
    EXPECT_EQ(profiles.remove(-1), "That profile is no longer there.");
    EXPECT_EQ(profiles.Profiles().size(), list.size());

    // A hidden one is not made the default: Quick Generate would pass it
    // over without a word.
    auto shy = copy;
    shy["storedName"] = "Phone Hidden Profile";
    shy["hidden"] = true;
    EXPECT_EQ(profiles.save(-1, shy), "");
    const auto shy_at = profiles.Profiles().size() - 1;
    EXPECT_FALSE(profiles.Profiles()
                     .at(shy_at)
                     .toMap()
                     .value("defaultRefusal")
                     .toString()
                     .isEmpty());
    EXPECT_FALSE(profiles.setDefault(shy_at).isEmpty());
    EXPECT_EQ(LoadStoredKeyGenProfiles().default_profile,
              "Phone Renamed Profile");
    EXPECT_TRUE(profiles.remove(shy_at).isEmpty());

    // By stored name: a built-in may be hidden, and a hidden one is never
    // the default.
    const auto index_of = [&profiles](const QVariant& name) {
      const auto all = profiles.Profiles();
      for (int i = 0; i < all.size(); ++i) {
        if (all.at(i).toMap().value("storedName") == name) return i;
      }
      return -1;
    };

    // Once another is the default, it goes, and the built-ins come back when
    // asked.
    EXPECT_EQ(profiles.setDefault(index_of(first.value("storedName"))), "");
    EXPECT_TRUE(profiles.Profiles()
                    .at(added)
                    .toMap()
                    .value("deleteRefusal")
                    .toString()
                    .isEmpty());
    EXPECT_TRUE(profiles.remove(added).isEmpty());
    EXPECT_EQ(profiles.Profiles().size(), list.size() - 1);
    EXPECT_TRUE(profiles.remove(index_of(second)).isEmpty());
    EXPECT_LT(index_of(second), 0);
    profiles.restoreDefaults();
    EXPECT_GE(index_of(second), 0);
  });
  StoreKeyGenSettings(before);
}

TEST_F(KeyActionsTest, AnAlgorithmDecidesWhatItsKeyMayBeUsedFor) {
  RunOnMainThread([&]() {
    KeyGenProfilesController profiles;
    const QVariantMap ed25519{{"id", "ed25519"}, {"type", ""}};
    const auto usage = profiles.usage(ed25519, false);
    ASSERT_FALSE(usage.isEmpty());
    // A signing algorithm: it never encrypts, and signing may be turned off.
    EXPECT_FALSE(usage.value("encrypt").toBool());
    EXPECT_FALSE(usage.value("changeEncrypt").toBool());
    EXPECT_TRUE(usage.value("sign").toBool());
    EXPECT_TRUE(usage.value("changeSign").toBool());

    EXPECT_EQ(profiles.suggestSubkey(ed25519, "encrypt").value("id"),
              "cv25519");
    // A 256-bit curve says so in the list; a larger one does not.
    for (const auto& a : profiles.SubkeyAlgos()) {
      const auto algo = a.toMap();
      const auto id = algo.value("id").toString();
      if (id == "cv25519" || id == "nistp256") {
        EXPECT_FALSE(algo.value("warning").toString().isEmpty())
            << id.toStdString();
      } else if (id == "nistp384" || id == "rsa3072") {
        EXPECT_TRUE(algo.value("warning").toString().isEmpty())
            << id.toStdString();
      }
    }
    EXPECT_FALSE(profiles.PrimaryAlgos().isEmpty());
    EXPECT_FALSE(profiles.SubkeyAlgos().isEmpty());
    // Not a hybrid: nothing to pair with.
    EXPECT_TRUE(profiles.pairings(ed25519).isEmpty());
  });
}

// The subkey sheet's Expert Mode opens on what the purpose picks for this
// key, for that one job, not on the first algorithm in the list.
TEST_F(KeyActionsTest, AnExpertSubkeyStartsFromThePurpose) {
  const auto before = LoadKeyGenSettings();
  const auto made = Act([](auto* a) {
    a->generate("Ida Sheet", "ida.sheet@mobile.example.invalid", 0, false);
  });
  ASSERT_TRUE(made.succeeded);
  const auto fpr = made.detail.value("fingerprint").toString();

  RunOnMainThread([&]() {
    QQmlEngine engine;
    QQmlComponent type(&engine, "GpgFrontend.Mobile", "AddSubkeySheet");
    std::unique_ptr<QObject> sheet(
        type.createWithInitialProperties({{"fingerprint", fpr}}));
    ASSERT_NE(sheet, nullptr) << type.errorString().toStdString();
    auto* expert = sheet->findChild<QObject*>("addSubkeyExpert");
    auto* chooser = sheet->findChild<QObject*>("addSubkeyChooser");
    ASSERT_NE(expert, nullptr);
    ASSERT_NE(chooser, nullptr);

    sheet->setProperty("purpose", "sign");
    expert->setProperty("checked", true);
    QMetaObject::invokeMethod(expert, "toggled");

    const auto algo = chooser->property("algo").toMap();
    EXPECT_EQ(algo.value("id"), "nistp384");
    EXPECT_EQ(algo.value("type"), "ECDSA");
    const auto usage = chooser->property("usage").toMap();
    EXPECT_FALSE(usage.value("encrypt").toBool());
    EXPECT_TRUE(usage.value("sign").toBool());
    EXPECT_FALSE(usage.value("authenticate").toBool());
    EXPECT_TRUE(chooser->property("complete").toBool());
    EXPECT_TRUE(chooser->property("warning").toString().isEmpty());
  });
  StoreKeyGenSettings(before);
  EXPECT_TRUE(Act([&fpr](auto* a) { a->remove(fpr); }).succeeded);
}

TEST_F(KeyActionsTest, AnExpertKeyIsMadeOfWhatWasChosen) {
  const QVariantMap primary{
      {"algo", QVariantMap{{"id", "ed25519"}, {"type", ""}}},
      {"usage", QVariantMap{{"sign", true}, {"authenticate", false}}},
      {"validity", "1y"}};
  const QVariantMap subkey{
      {"algo", QVariantMap{{"id", "cv25519"}, {"type", ""}}},
      {"validity", "forever"}};
  const auto made = Act([&](auto* a) {
    a->generateCustom("Gil Expert", "gil.expert@mobile.example.invalid",
                      primary, subkey, false);
  });
  ASSERT_TRUE(made.succeeded)
      << made.detail.value("error").toString().toStdString();
  const auto fpr = made.detail.value("fingerprint").toString();

  QVariantMap key;
  RunOnMainThread([&]() { key = actions_->describe(fpr); });
  const auto subkeys = key.value("subkeys").toList();
  ASSERT_EQ(subkeys.size(), 2);
  const auto first = subkeys.at(0).toMap();
  EXPECT_FALSE(first.value("usage").toMap().value("authenticate").toBool());
  EXPECT_TRUE(first.value("expires").toDateTime().isValid());
  const auto second = subkeys.at(1).toMap();
  EXPECT_TRUE(second.value("usage").toMap().value("encrypt").toBool());
  EXPECT_FALSE(second.value("expires").toDateTime().isValid());

  // A subkey for logging in, as chosen.
  const auto added = Act([&](auto* a) {
    a->addCustomSubkey(
        fpr,
        {{"algo", QVariantMap{{"id", "ed25519"}, {"type", ""}}},
         {"usage", QVariantMap{{"sign", false}, {"authenticate", true}}},
         {"validity", "2y"}},
        false);
  });
  ASSERT_TRUE(added.succeeded)
      << added.detail.value("error").toString().toStdString();
  RunOnMainThread([&]() { key = actions_->describe(fpr); });
  // The new one by its fingerprint: where the engine lists it is its own
  // matter (made in the same second, it can go before the others).
  QStringList known;
  for (const auto& s : subkeys)
    known << s.toMap().value("fingerprint").toString();
  QVariantMap newest;
  for (const auto& s : key.value("subkeys").toList()) {
    if (!known.contains(s.toMap().value("fingerprint").toString()))
      newest = s.toMap();
  }
  ASSERT_FALSE(newest.isEmpty());
  EXPECT_TRUE(newest.value("usage").toMap().value("authenticate").toBool());
  EXPECT_FALSE(newest.value("usage").toMap().value("sign").toBool());

  // An algorithm that is not on offer is refused before anything runs.
  const auto refused = Act([&](auto* a) {
    a->generateCustom("Gil Expert", "gil@mobile.example.invalid",
                      {{"algo", QVariantMap{{"id", "nothing"}}}}, {}, false);
  });
  EXPECT_FALSE(refused.succeeded);
}

TEST_F(KeyActionsTest, UserIdsAreAddedMadePrimaryRevokedAndDeleted) {
  const auto made = Act([](auto* a) {
    a->generate("Hal Uids", "hal@mobile.example.invalid", 0, false);
  });
  ASSERT_TRUE(made.succeeded);
  const auto fpr = made.detail.value("fingerprint").toString();
  const auto uids = [&]() {
    QVariantList list;
    RunOnMainThread(
        [&]() { list = actions_->describe(fpr).value("uids").toList(); });
    return list;
  };

  const auto added = Act([&](auto* a) {
    a->addUid(fpr, "Hal Work", "hal.work@mobile.example.invalid", "office");
  });
  ASSERT_TRUE(added.succeeded)
      << added.detail.value("error").toString().toStdString();
  auto list = uids();
  ASSERT_EQ(list.size(), 2);
  QString work;
  for (const auto& u : list) {
    if (u.toMap().value("email") == "hal.work@mobile.example.invalid") {
      work = u.toMap().value("uid").toString();
      EXPECT_EQ(u.toMap().value("comment").toString(), "office");
    }
  }
  ASSERT_FALSE(work.isEmpty());

  // Made primary: listed first.
  const auto primary = Act([&](auto* a) { a->setPrimaryUid(fpr, work); });
  ASSERT_TRUE(primary.succeeded);
  EXPECT_EQ(uids().first().toMap().value("uid").toString(), work);

  // The other one, revoked, then deleted; the primary cannot be.
  const auto home = uids().last().toMap().value("uid").toString();
  EXPECT_FALSE(Act([&](auto* a) { a->deleteUid(fpr, work); }).succeeded);
  EXPECT_FALSE(Act([&](auto* a) { a->revokeUid(fpr, work, 0, {}); }).succeeded);
  // A user ID takes only "no reason" (0) or "no longer valid" (4), as the
  // desktop offers them: a subkey's "no longer used" (3) is refused.
  EXPECT_FALSE(Act([&](auto* a) {
                 a->revokeUid(fpr, home, 3, "moved away");
               }).succeeded);
  const auto revoked =
      Act([&](auto* a) { a->revokeUid(fpr, home, 4, "moved away"); });
  ASSERT_TRUE(revoked.succeeded)
      << revoked.detail.value("error").toString().toStdString();
  EXPECT_TRUE(uids().last().toMap().value("revoked").toBool());
  const auto deleted = Act([&](auto* a) { a->deleteUid(fpr, home); });
  ASSERT_TRUE(deleted.succeeded);
  EXPECT_EQ(uids().size(), 1);

  // A name that would break the address is refused before anything runs.
  EXPECT_FALSE(Act([&](auto* a) {
                 a->addUid(fpr, "Hal <x>", "hal@mobile.example.invalid", "");
               }).succeeded);
}

// A wrong passphrase is said as one -- not as a general error -- and what
// was asked can be asked again; a declined prompt is a cancellation.
TEST_F(KeyActionsTest, AWrongPassphraseIsSaidAndTheUserIdIsAddedOnRetry) {
  const auto made = Act(
      [](auto* a) {
        a->generate("Ivy Secret", "ivy@mobile.example.invalid", 0, true);
      },
      "ivy's passphrase");
  ASSERT_TRUE(made.succeeded);
  const auto fpr = made.detail.value("fingerprint").toString();
  const auto count = [&]() {
    int n = 0;
    RunOnMainThread(
        [&]() { n = actions_->describe(fpr).value("uids").toList().size(); });
    return n;
  };
  ASSERT_EQ(count(), 1);
  const auto add = [&](auto* a) {
    a->addUid(fpr, "Ivy Work", "ivy.work@mobile.example.invalid", "");
  };

  ClearRpgpPasswordCache();
  const auto wrong = Act(add, "not ivy's passphrase");
  EXPECT_FALSE(wrong.succeeded);
  EXPECT_EQ(wrong.detail.value("reason").toString(), "bad_passphrase");
  EXPECT_EQ(wrong.detail.value("error").toString(),
            "The passphrase was wrong. Try again with the right one.");
  EXPECT_EQ(count(), 1);

  // Declined: stopped by the person, not a failure to explain.
  ClearRpgpPasswordCache();
  const int before = finished_;
  RunOnMainThread([&]() { add(actions_); });
  ASSERT_TRUE(PollUntil([]() { return !CurrentRequest().isEmpty(); }, 30000));
  Decline();
  ASSERT_TRUE(PollUntil(
      [&]() {
        int now = 0;
        RunOnMainThread([&]() { now = finished_; });
        return now > before;
      },
      30000));
  Finished declined;
  RunOnMainThread([&]() { declined = last_; });
  EXPECT_FALSE(declined.succeeded);
  EXPECT_EQ(declined.detail.value("reason").toString(), "cancelled")
      << declined.detail.value("error").toString().toStdString();
  EXPECT_EQ(count(), 1);

  // A revocation declined the same: the engine only says it made none,
  // and it is still the person's doing, not a failure to explain.
  ClearRpgpPasswordCache();
  QTemporaryDir revocations;
  const auto rev_path = revocations.filePath("ivy.rev");
  const int before_rev = finished_;
  RunOnMainThread([&]() {
    actions_->saveRevocation(fpr, QUrl::fromLocalFile(rev_path), 0, {});
  });
  ASSERT_TRUE(PollUntil([]() { return !CurrentRequest().isEmpty(); }, 30000));
  Decline();
  ASSERT_TRUE(PollUntil(
      [&]() {
        int now = 0;
        RunOnMainThread([&]() { now = finished_; });
        return now > before_rev;
      },
      30000));
  Finished rev_declined;
  RunOnMainThread([&]() { rev_declined = last_; });
  EXPECT_FALSE(rev_declined.succeeded);
  EXPECT_EQ(rev_declined.detail.value("reason").toString(), "cancelled");
  EXPECT_FALSE(QFileInfo::exists(rev_path));

  ClearRpgpPasswordCache();
  const auto right = Act(add, "ivy's passphrase");
  ASSERT_TRUE(right.succeeded)
      << right.detail.value("error").toString().toStdString();
  EXPECT_EQ(count(), 2);

  // Found by the second user ID's address too, as on the desktop.
  RunOnMainThread([&]() {
    auto* keys =
        GpgFrontend::Mobile::KeyListController::create(nullptr, nullptr);
    ASSERT_NE(keys, nullptr);
    GpgFrontend::Mobile::KeyListController::Reload();
    GpgFrontend::Mobile::KeyFilterModel found;
    found.setSourceModel(keys->Keys());
    found.SetSearchText("ivy.work@mobile");
    QStringList fingerprints;
    for (int row = 0; row < found.rowCount(); ++row) {
      fingerprints
          << found.index(row, 0)
                 .data(GpgFrontend::Mobile::KeyRoleModel::kFingerprintRole)
                 .toString();
    }
    EXPECT_TRUE(fingerprints.contains(fpr, Qt::CaseInsensitive))
        << fingerprints.join(",").toStdString();
  });
}

// Sharing a public key: only public packets, read by the engine's packet
// parser (not by the armor header), in a file named after the key, each
// share in a place of its own so a second one never replaces the first.
TEST_F(KeyActionsTest,
       ASharedPublicKeyHoldsNothingSecretAndIsNeverOverwritten) {
  const auto made = Act([](auto* a) {
    a->generate("Jo Share", "jo@mobile.example.invalid", 0, false);
  });
  ASSERT_TRUE(made.succeeded);
  const auto fpr = made.detail.value("fingerprint").toString();

  const auto exported = Act([&](auto* a) { a->exportPublic(fpr); });
  ASSERT_TRUE(exported.succeeded);
  const auto armored = exported.detail.value("armored").toString();
  const auto name = exported.detail.value("fileName").toString();
  EXPECT_TRUE(name.startsWith("Jo_Share")) << name.toStdString();
  EXPECT_TRUE(name.endsWith("_pub.asc")) << name.toStdString();

  const auto document =
      QJsonDocument::fromJson(InspectOpenPGPData(GFBuffer(armored))).object();
  QList<int> tags;
  for (const auto& block : document.value("blocks").toArray()) {
    for (const auto& packet : block.toObject().value("packets").toArray()) {
      tags << packet.toObject().value("tag").toInt();
    }
  }
  ASSERT_FALSE(tags.isEmpty());
  EXPECT_TRUE(tags.contains(6));   // public key
  EXPECT_FALSE(tags.contains(5));  // secret key
  EXPECT_FALSE(tags.contains(7));  // secret subkey

  QString first;
  QString second;
  RunOnMainThread([&]() {
    first = OutputActions::KeepForSharing(armored.toUtf8(), name);
    second = OutputActions::KeepForSharing(armored.toUtf8(), name);
  });
  ASSERT_FALSE(first.isEmpty());
  ASSERT_FALSE(second.isEmpty());
  EXPECT_NE(first, second);
  EXPECT_TRUE(QFile::exists(first));
  EXPECT_TRUE(QFile::exists(second));
  EXPECT_EQ(QFileInfo(first).fileName(), name);
  QFile kept(first);
  ASSERT_TRUE(kept.open(QIODevice::ReadOnly));
  EXPECT_EQ(kept.readAll(), armored.toUtf8());
}

// "Fill in anonymously" and Quick Generate, as on the desktop: a name and an
// address from the pattern in the key generation settings, under a domain
// that reaches nobody; another each time.
TEST_F(KeyActionsTest, AnAnonymousUserIdReachesNobody) {
  RunOnMainThread([]() {
    KeyGenProfilesController profiles;
    const auto first = profiles.anonymousUid();
    const auto second = profiles.anonymousUid();
    EXPECT_TRUE(first.value("name").toString().startsWith("anon-"));
    const auto email = first.value("email").toString();
    EXPECT_TRUE(email.endsWith(".test") || email.endsWith(".example") ||
                email.endsWith(".invalid"))
        << email.toStdString();
    EXPECT_NE(first.value("name"), second.value("name"));
    // What generate() would accept.
    EXPECT_TRUE(
        CheckKeyGenIdentity(first.value("name").toString(), email, {}).Ok());
  });
}

TEST_F(KeyActionsTest, KeysAreSortedIntoTheDesktopsCategories) {
  RunOnMainThread([&]() {
    KeyCategoriesController categories;
    KeyCategoriesController other;  // another page's
    int heard = 0;
    QObject::connect(&other, &KeyCategoriesController::SignalChanged,
                     [&heard]() { ++heard; });
    const auto before = categories.Categories().size();

    EXPECT_EQ(categories.add("Phone Team A", "#EF4444"), "");
    EXPECT_EQ(categories.add("Phone Team B", categories.suggestColor()), "");
    // A name taken, whatever its case, and an empty one are refused.
    EXPECT_FALSE(categories.add("phone team a", "#22C55E").isEmpty());
    EXPECT_FALSE(categories.add("   ", "#22C55E").isEmpty());
    EXPECT_GT(heard, 0);

    auto list = categories.Categories();
    ASSERT_EQ(list.size(), before + 2);
    const auto a = list.at(before).toMap();
    const auto b = list.at(before + 1).toMap();
    EXPECT_EQ(a.value("name").toString(), "Phone Team A");
    EXPECT_EQ(a.value("color").toString().toUpper(), "#EF4444");
    // Offered a colour unlike the one in use.
    EXPECT_NE(b.value("color").toString().toUpper(), "#EF4444");
    const auto a_id = a.value("id").toString();
    const auto b_id = b.value("id").toString();

    // A key in both, then in one.
    const QString key = "0123456789ABCDEF";
    categories.setMember(a_id, key, true);
    categories.setMember(b_id, key, true);
    EXPECT_EQ(other.categoriesOf(key), (QStringList{a_id, b_id}));
    EXPECT_EQ(other.keyIdsOf(a_id), QStringList{key});
    categories.setMember(b_id, key, false);
    EXPECT_EQ(other.categoriesOf(key), QStringList{a_id});
    // Counted by what is in the keyring, as the category's page lists it:
    // this key ID is only a name here.
    EXPECT_EQ(other.Categories().at(before).toMap().value("count").toInt(), 0);

    // Many at once, as the category page adds them: one change, and a key
    // already in is not counted again.
    const auto changes_before = heard;
    QStringList many{key};
    for (int i = 0; i < 50; ++i) {
      many << QString("FEDCBA98765432%1").arg(i, 2, 10, QLatin1Char('0'));
    }
    EXPECT_EQ(categories.setMembers(a_id, many, true), 50);
    EXPECT_EQ(heard, changes_before + 1);
    EXPECT_EQ(other.keyIdsOf(a_id).size(), 51);
    EXPECT_EQ(categories.setMembers(a_id, many.mid(1), false), 50);
    EXPECT_EQ(other.keyIdsOf(a_id), QStringList{key});

    // Reordered, renamed, recoloured: the same for every page.
    categories.move(b_id, -1);
    EXPECT_EQ(other.Categories().at(before).toMap().value("id"), b_id);
    EXPECT_FALSE(categories.edit(b_id, "Phone Team A", "#000000").isEmpty());
    EXPECT_EQ(categories.edit(b_id, "Phone Team C", "#22C55E"), "");
    EXPECT_EQ(other.Categories().at(before).toMap().value("name"),
              "Phone Team C");

    // The key list narrowed to a category shows its keys only.
    auto* keys =
        GpgFrontend::Mobile::KeyListController::create(nullptr, nullptr);
    GpgFrontend::Mobile::KeyFilterModel all;
    all.setSourceModel(keys->Keys());
    if (all.rowCount() > 0) {
      const auto real = all.index(0, 0)
                            .data(GpgFrontend::Mobile::KeyRoleModel::kKeyIdRole)
                            .toString();
      GpgFrontend::Mobile::KeyFilterModel narrowed;
      narrowed.setSourceModel(keys->Keys());
      narrowed.SetCategory(b_id);
      EXPECT_EQ(narrowed.rowCount(), 0);
      categories.setMember(b_id, real, true);
      narrowed.refreshCategory();
      EXPECT_EQ(narrowed.rowCount(), 1);
      narrowed.SetCategory({});
      EXPECT_EQ(narrowed.rowCount(), all.rowCount());
    }

    // The built-in ones go by what keys are, as the desktop's tabs.
    const auto builtins = categories.Builtins();
    ASSERT_FALSE(builtins.isEmpty());
    EXPECT_EQ(builtins.first().toMap().value("id"), "has_private_key");
    int mine = 0;
    for (int row = 0; row < all.rowCount(); ++row) {
      const auto at = all.index(row, 0);
      mine +=
          at.data(GpgFrontend::Mobile::KeyRoleModel::kHasSecretRole).toBool() &&
          !at.data(GpgFrontend::Mobile::KeyRoleModel::kExpiredRole).toBool() &&
          !at.data(GpgFrontend::Mobile::KeyRoleModel::kRevokedRole).toBool();
    }
    GpgFrontend::Mobile::KeyFilterModel own;
    own.setSourceModel(keys->Keys());
    own.SetCategory("has_private_key");
    EXPECT_EQ(own.rowCount(), mine);
    own.SetCategory("only_public_key");
    EXPECT_LE(own.rowCount(), all.rowCount() - mine);

    categories.remove(a_id);
    categories.remove(b_id);
    EXPECT_EQ(other.Categories().size(), before);
    EXPECT_TRUE(other.categoriesOf(key).isEmpty());
    EXPECT_EQ(categories.PresetColors().size(), 20);
  });
}

TEST_F(KeyActionsTest, KeyGroupsAreMadeFilledAndEncryptedTo) {
  // A key of its own to put in the group.
  const auto own = GenerateKey("Group Member", "pw");
  ASSERT_FALSE(own.isEmpty());
  GpgKeyRepository::GetInstance(UsableDefaultChannelHandle()).FlushKeyCache();
  // A refresh an earlier test began shows what it read when it ends; a
  // group's change is shown at once only outside one.
  ASSERT_TRUE(PollUntil(
      []() {
        bool busy = true;
        RunOnMainThread([&busy]() {
          busy =
              GpgFrontend::Mobile::KeyListController::create(nullptr, nullptr)
                  ->Refreshing();
        });
        return !busy;
      },
      30000));
  RunOnMainThread([&]() {
    GpgFrontend::Mobile::KeyListController::Reload();
    using GpgFrontend::Mobile::KeyFilterModel;
    using GpgFrontend::Mobile::KeyRoleModel;
    GpgFrontend::Mobile::KeyGroupsController groups;
    auto* keys =
        GpgFrontend::Mobile::KeyListController::create(nullptr, nullptr);
    ASSERT_NE(keys, nullptr);

    // The desktop's rule: a name of five characters at least.
    EXPECT_EQ(groups.problemOf("Team", "").value("field"), "name");
    EXPECT_EQ(groups.create("Team"), "");
    const auto id = groups.create("  Phone Group  ");
    ASSERT_TRUE(IsKeyGroupID(id)) << id.toStdString();
    EXPECT_EQ(groups.group(id).value("name"), "Phone Group");
    EXPECT_EQ(groups.group(id).value("memberCount").toInt(), 0);

    // In the list at once: in its own category and where groups are asked
    // for, never among keys or in a key category.
    const auto rows = [&](const QString& category, bool with_groups) {
      KeyFilterModel model;
      model.setSourceModel(keys->Keys());
      model.SetCategory(category);
      model.SetWithGroups(with_groups);
      QStringList found;
      for (int row = 0; row < model.rowCount(); ++row) {
        found << model.index(row, 0)
                     .data(KeyRoleModel::kFingerprintRole)
                     .toString();
      }
      return found;
    };
    EXPECT_TRUE(
        rows(GpgFrontend::Mobile::kKeyGroupCategory, false).contains(id));
    EXPECT_TRUE(rows({}, true).contains(id));
    EXPECT_FALSE(rows({}, false).contains(id));
    EXPECT_FALSE(rows("only_public_key", true).contains(id));

    // Filled with a key of the list, which the picker gives by key ID.
    KeyFilterModel all;
    all.setSourceModel(keys->Keys());
    all.SetSearchText(own);
    ASSERT_EQ(all.rowCount(), 1);
    const auto member_id =
        all.index(0, 0).data(KeyRoleModel::kKeyIdRole).toString();
    const auto member_fpr = own;
    // A group is not put into a group here, and a key goes in once.
    EXPECT_EQ(groups.addMembers(id, {member_id, member_id, id}), 1);
    EXPECT_EQ(groups.memberIds(id), QStringList{member_id});
    const auto members = groups.members(id);
    ASSERT_EQ(members.size(), 1);
    EXPECT_EQ(members.first().toMap().value("fingerprint").toString().toUpper(),
              member_fpr.toUpper());
    EXPECT_FALSE(members.first().toMap().value("missing").toBool());

    // Chosen as a recipient by its id, it stands for the key in it; the
    // same key chosen on its own as well goes in once.
    const auto channel = UsableDefaultChannelHandle();
    const auto chosen =
        GpgFrontend::Mobile::SelectKeys(channel, {id, member_fpr});
    EXPECT_TRUE(chosen.missing.isEmpty());
    ASSERT_EQ(chosen.keys.size(), 1);
    EXPECT_EQ(chosen.keys.first()->Fingerprint().toUpper(),
              member_fpr.toUpper());

    // Put in one of the person's categories, as a key is (by its id): shown
    // there where groups are listed, still never in a ready-made one.
    GpgFrontend::Mobile::KeyCategoriesController categories;
    EXPECT_EQ(categories.add("Group Holder", categories.suggestColor()), "");
    QString holder;
    for (const auto& c : categories.Categories()) {
      if (c.toMap().value("name") == "Group Holder") {
        holder = c.toMap().value("id").toString();
      }
    }
    ASSERT_FALSE(holder.isEmpty());
    categories.setMember(holder, id, true);
    EXPECT_TRUE(rows(holder, true).contains(id));
    EXPECT_FALSE(rows(holder, false).contains(id));
    EXPECT_FALSE(rows("has_private_key", true).contains(id));

    // An email and a comment, as the desktop's dialogs keep them: the
    // email checked when given, the three changed at once.
    EXPECT_EQ(groups.problemOf("Phone Group", "").value("field"), "");
    EXPECT_EQ(groups.problemOf("Phone Group", "not an email").value("field"),
              "email");
    EXPECT_EQ(groups.problemOf("Grp", "a@b.example").value("field"), "name");
    EXPECT_FALSE(groups.edit(id, "Phone Group", "bad@", "").isEmpty());
    EXPECT_EQ(groups.edit(id, "Phone Group", " team@example.org ", " phones "),
              "");
    EXPECT_EQ(groups.group(id).value("email"), "team@example.org");
    EXPECT_EQ(groups.group(id).value("comment"), "phones");
    // Made with them too.
    const auto other = groups.create("Other Group", "other@example.org", "c");
    ASSERT_TRUE(IsKeyGroupID(other));
    EXPECT_EQ(groups.group(other).value("email"), "other@example.org");
    EXPECT_EQ(groups.group(other).value("comment"), "c");
    EXPECT_TRUE(groups.create("Bad Mail Group", "nope").isEmpty());
    // Nested as the desktop may nest it: the group it is in is named, as
    // the one that loses it when it is deleted.
    EXPECT_TRUE(groups.deletionParents(other).isEmpty());
    auto& repository = KeyGroupRepository::GetInstance(channel);
    ASSERT_TRUE(repository.AddKey2KeyGroup(id, repository.KeyGroup(other)));
    EXPECT_EQ(groups.deletionParents(other),
              Shell::DescribeKeyGroupDeletionParents({"Phone Group"}));
    EXPECT_TRUE(groups.deletionParents(other).contains("Phone Group"));
    EXPECT_TRUE(groups.remove(other));
    EXPECT_FALSE(groups.memberIds(id).contains(other));

    // Renamed by the same rule, emptied, deleted; its key stays.
    EXPECT_FALSE(groups.edit(id, "Grp", "", "").isEmpty());
    EXPECT_EQ(groups.edit(id, "Phone Group B", "", ""), "");
    EXPECT_EQ(groups.group(id).value("name"), "Phone Group B");
    // Said at once, while the key list is being read again too; that
    // refresh runs once more, to show it.
    std::vector<std::function<void()>> held;
    GpgFrontend::Mobile::KeyListController::SetRefresherForTesting(
        [&held](QObject*, std::function<void()> done) {
          held.push_back(std::move(done));
        });
    keys->refresh();
    ASSERT_TRUE(keys->Refreshing());
    const auto revision = groups.Revision();
    EXPECT_TRUE(groups.removeMember(id, member_id));
    EXPECT_GT(groups.Revision(), revision);
    ASSERT_EQ(held.size(), 1U);
    held[0]();
    ASSERT_EQ(held.size(), 2U);
    held[1]();
    EXPECT_FALSE(keys->Refreshing());
    GpgFrontend::Mobile::KeyListController::SetRefresherForTesting({});
    EXPECT_TRUE(groups.memberIds(id).isEmpty());
    // Empty, it reaches nobody: as good as gone.
    EXPECT_EQ(GpgFrontend::Mobile::SelectKeys(channel, {id}).missing,
              QStringList{id});
    EXPECT_TRUE(groups.remove(id));
    EXPECT_TRUE(groups.group(id).isEmpty());
    EXPECT_FALSE(rows({}, true).contains(id));
    EXPECT_TRUE(HasKey(member_fpr));
    // Gone from its category with it.
    EXPECT_FALSE(categories.keyIdsOf(holder).contains(id));
    categories.remove(holder);
  });
}

// A group whose member was deleted would be expanded to the members left:
// a message for fewer people than the group names. It goes to the engine
// whole instead, which refuses it and names the member that is gone.
TEST_F(KeyActionsTest, AGroupWithAMemberGoneIsRefusedNotNarrowed) {
  const auto stays = GenerateKey("Group Stays", "pw");
  const auto leaves = GenerateKey("Group Leaves", "pw");
  ASSERT_FALSE(stays.isEmpty());
  ASSERT_FALSE(leaves.isEmpty());
  const auto channel = UsableDefaultChannelHandle();
  auto& repository = GpgKeyRepository::GetInstance(channel);
  repository.FlushKeyCache();
  const auto stays_key = repository.GetKeyPtr(stays.toUpper());
  const auto leaves_key = repository.GetKeyPtr(leaves.toUpper());
  ASSERT_NE(stays_key, nullptr);
  ASSERT_NE(leaves_key, nullptr);
  const auto leaves_id = leaves_key->ID();

  QString id;
  RunOnMainThread([&]() {
    GpgFrontend::Mobile::KeyGroupsController groups;
    id = groups.create("Two Member Group");
    ASSERT_TRUE(IsKeyGroupID(id));
    EXPECT_EQ(groups.addMembers(id, {stays_key->ID(), leaves_id}), 2);

    // Whole, it stands for both keys.
    const auto both = GpgFrontend::Mobile::SelectKeys(channel, {id});
    EXPECT_TRUE(both.missing.isEmpty());
    EXPECT_EQ(both.keys.size(), 2);
  });

  const auto deleted = Act([&](auto* a) { a->remove(leaves); });
  ASSERT_TRUE(deleted.succeeded);
  ASSERT_FALSE(HasKey(leaves));

  RunOnMainThread([&]() {
    const auto chosen = GpgFrontend::Mobile::SelectKeys(channel, {id});
    EXPECT_TRUE(chosen.missing.isEmpty());
    ASSERT_EQ(chosen.keys.size(), 1);
    EXPECT_EQ(chosen.keys.first()->KeyType(),
              GpgAbstractKeyType::kGPG_KEYGROUP);
    // What the engine refuses it with, naming the member that is gone.
    const auto refusal = UnusableRecipientsResult(channel, chosen.keys);
    ASSERT_EQ(refusal.invalid_recipients.size(), 1);
    EXPECT_EQ(refusal.invalid_recipients.first().fpr, leaves_id);

    GpgFrontend::Mobile::KeyGroupsController groups;
    EXPECT_TRUE(groups.remove(id));
  });
}

// A key's page reads its state anew, as the list says it: after a change it
// shows the key as it is, not as it was when the page was opened. Deleted, a
// key no longer counts in the categories it was put in.
TEST_F(KeyActionsTest, AKeysStateIsReadAnewAndCountsWhileItIsHere) {
  const auto made = Act([](auto* a) {
    a->generate("Vera Phone", "vera@mobile.example.invalid", 0, false);
  });
  ASSERT_TRUE(made.succeeded);
  const auto fpr = made.detail.value("fingerprint").toString();
  QVariantMap described;
  RunOnMainThread([&]() { described = actions_->describe(fpr); });
  EXPECT_EQ(described.value("status").toString(), "ok");
  EXPECT_FALSE(described.value("statusText").toString().isNull());
  EXPECT_TRUE(described.value("usable").toBool());

  const auto key_id = described.value("keyId").toString();
  QString holder;
  RunOnMainThread([&]() {
    GpgFrontend::Mobile::KeyCategoriesController categories;
    EXPECT_EQ(categories.add("Vera Holder", categories.suggestColor()), "");
    for (const auto& c : categories.Categories()) {
      if (c.toMap().value("name") == "Vera Holder") {
        holder = c.toMap().value("id").toString();
      }
    }
    ASSERT_FALSE(holder.isEmpty());
    categories.setMember(holder, key_id, true);
  });
  const auto count = [&]() {
    int n = -1;
    RunOnMainThread([&]() {
      GpgFrontend::Mobile::KeyCategoriesController categories;
      for (const auto& c : categories.Categories()) {
        if (c.toMap().value("id") == holder) {
          n = c.toMap().value("count").toInt();
        }
      }
    });
    return n;
  };
  EXPECT_EQ(count(), 1);
  ASSERT_TRUE(Act([&fpr](auto* a) { a->remove(fpr); }).succeeded);
  ASSERT_FALSE(HasKey(fpr));
  EXPECT_EQ(count(), 0);
  RunOnMainThread([&]() {
    GpgFrontend::Mobile::KeyCategoriesController categories;
    categories.remove(holder);
  });
}

// A key change waiting at its passphrase holds the engine's thread: a key
// list refresh behind it waits for the person, not "took too long".
TEST_F(KeyActionsTest, ARefreshWaitsForAKeyChangeAtItsPassphrase) {
  const auto made = Act(
      [](auto* a) {
        a->generate("Wes Wait", "wes@mobile.example.invalid", 0, true);
      },
      "wes's passphrase");
  ASSERT_TRUE(made.succeeded);
  const auto fpr = made.detail.value("fingerprint").toString();

  std::vector<std::function<void()>> held;
  GpgFrontend::Mobile::KeyListController::SetRefresherForTesting(
      [&held](QObject*, std::function<void()> done) {
        held.push_back(std::move(done));
      });
  std::unique_ptr<GpgFrontend::Mobile::KeyListController> keys;
  RunOnMainThread([&]() {
    keys = std::make_unique<GpgFrontend::Mobile::KeyListController>(nullptr);
    keys->SetRefreshTimeoutForTesting(50);
  });

  ClearRpgpPasswordCache();
  const int before = finished_;
  RunOnMainThread([&]() {
    actions_->addUid(fpr, "Wes Work", "wes.work@mobile.example.invalid", "");
  });
  ASSERT_TRUE(PollUntil([]() { return !CurrentRequest().isEmpty(); }, 30000));
  RunOnMainThread([&]() { keys->refresh(); });
  std::this_thread::sleep_for(std::chrono::milliseconds(400));
  RunOnMainThread([&]() {
    EXPECT_TRUE(keys->Refreshing());
    EXPECT_TRUE(keys->Error().isEmpty());
  });

  // Once the change is over, a refresh that never reports is said to.
  Decline();
  ASSERT_TRUE(PollUntil(
      [&]() {
        int now = 0;
        RunOnMainThread([&]() { now = finished_; });
        return now > before;
      },
      30000));
  EXPECT_TRUE(PollUntil(
      [&]() {
        bool refreshing = true;
        RunOnMainThread([&]() { refreshing = keys->Refreshing(); });
        return !refreshing;
      },
      5000));
  RunOnMainThread([&]() {
    EXPECT_FALSE(keys->Error().isEmpty());
    keys.reset();
  });
  GpgFrontend::Mobile::KeyListController::SetRefresherForTesting({});
}

TEST_F(KeyActionsTest, DeletingAnUnknownKeyFails) {
  const auto done = Act([](auto* a) {
    a->remove("0000000000000000000000000000000000000000");
  });
  EXPECT_FALSE(done.succeeded);
}

// A key with two subkeys that could encrypt is asked about, as the desktop
// asks; the subkey chosen reaches the operation alone ("<fingerprint>!"),
// and the engine's own choice leaves the key as it is.
TEST_F(KeyActionsTest, AnAmbiguousSubkeyIsAskedAndPinned) {
  const auto fpr = GenerateKey("Two Subkeys", "");
  ASSERT_FALSE(fpr.isEmpty());
  const auto channel = UsableDefaultChannelHandle();
  {
    GpgFrontend::Mobile::WorkSelection selection(nullptr);
    selection.addRecipient(fpr);
    // One encryption subkey: nothing to ask.
    EXPECT_TRUE(selection.subkeyChoices("encrypt").isEmpty());
  }
  const auto added =
      Act([&](auto* a) { a->addSubkey(fpr, "encrypt", "forever", false); });
  ASSERT_TRUE(added.succeeded)
      << added.detail.value("error").toString().toStdString();
  GpgKeyRepository::GetInstance(channel).FlushKeyCache();

  GpgFrontend::Mobile::WorkSelection selection(nullptr);
  selection.addRecipient(fpr);
  const auto choices = selection.subkeyChoices("encrypt");
  ASSERT_EQ(choices.size(), 1);
  const auto choice = choices.first().toMap();
  EXPECT_EQ(choice.value("role"), "encrypt");
  EXPECT_EQ(choice.value("name"), "Two Subkeys");
  const auto subkeys = choice.value("subkeys").toList();
  ASSERT_EQ(subkeys.size(), 2);
  // One that never expires has no date, never the epoch ("1970-01-01").
  int never = 0;
  for (const auto& s : subkeys) {
    const auto expires = s.toMap().value("expires").toDateTime();
    if (!expires.isValid()) ++never;
    EXPECT_TRUE(!expires.isValid() || expires.date().year() > 1970);
  }
  EXPECT_GE(never, 1);
  // Signing asks nothing of a recipient.
  EXPECT_TRUE(selection.subkeyChoices("sign").isEmpty());

  // The engine's choice: the key as it was chosen.
  selection.pinSubkey(fpr, "");
  EXPECT_EQ(selection.operationRecipients(), QStringList{fpr});

  const auto sub = subkeys.at(1).toMap().value("fingerprint").toString();
  selection.pinSubkey(fpr, sub);
  const auto taken = selection.operationRecipients();
  ASSERT_EQ(taken.size(), 1);
  EXPECT_EQ(taken.first(), sub.toUpper() + "!");
  const auto resolved = GpgFrontend::Mobile::SelectKeys(channel, taken);
  EXPECT_TRUE(resolved.missing.isEmpty());
  ASSERT_EQ(resolved.keys.size(), 1);
  // The key, with the chosen subkey marked for the engine to use alone.
  const auto pinned_key =
      qSharedPointerDynamicCast<GpgKey>(resolved.keys.first());
  ASSERT_NE(pinned_key, nullptr);
  EXPECT_EQ(pinned_key->Fingerprint().toUpper(), fpr.toUpper());
  QStringList marked;
  for (const auto& s_key : pinned_key->SubKeys()) {
    if (s_key.IsMarked()) marked << s_key.Fingerprint().toUpper();
  }
  EXPECT_EQ(marked, QStringList{sub.toUpper()});

  // A new request starts afresh.
  selection.clearPins();
  EXPECT_EQ(selection.operationRecipients(), QStringList{fpr});
  EXPECT_TRUE(Act([&fpr](auto* a) { a->remove(fpr); }).succeeded);
}

// A key's description is a read alone, made apart from the actions: nothing
// for a key that is not there; for one that is, its parts with the primary
// first and what it allows.
TEST_F(KeyActionsTest, AKeyIsDescribedWithoutTheActions) {
  const auto channel = UsableDefaultChannelHandle();
  EXPECT_TRUE(GpgFrontend::Mobile::DescribeKey(channel, QString(40, u'F'))
                  .isEmpty());
  const auto fpr = GenerateKey("Described", "");
  ASSERT_FALSE(fpr.isEmpty());
  const auto described = GpgFrontend::Mobile::DescribeKey(channel, fpr);
  EXPECT_EQ(described.value("name"), "Described");
  const auto subkeys = described.value("subkeys").toList();
  ASSERT_GE(subkeys.size(), 2);
  EXPECT_TRUE(subkeys.first().toMap().value("primary").toBool());
  EXPECT_TRUE(described.value("can").toMap().value("addUid").isValid());
  EXPECT_TRUE(Act([&fpr](auto* a) { a->remove(fpr); }).succeeded);
}

// The phone offers the desktop's default validity and no-passphrase warning,
// both taken from gf_shell.
TEST_F(KeyActionsTest, TheDefaultsComeFromTheShell) {
  QStringList ids;
  for (const auto& entry : actions_->Validities()) {
    ids << entry.toMap().value("id").toString();
  }
  EXPECT_TRUE(ids.contains(KeyActionsController::DefaultValidity()));
  EXPECT_EQ(KeyActionsController::DefaultValidity(),
            QString(GpgFrontend::kDefaultKeyValidity));
  EXPECT_EQ(KeyActionsController::NoPassphraseWarning(),
            GpgFrontend::Shell::NoPassphraseKeyWarning());
  EXPECT_FALSE(KeyActionsController::NoPassphraseWarning().isEmpty());
}

// OpenKeychain's "Backup key" file is imported directly: its code is asked in
// the platform's dialog, again after a wrong one, and never offered to be
// remembered.
TEST_F(KeyActionsTest, AnOpenKeychainBackupIsOpenedWithItsCode) {
  constexpr auto kOkcFpr = "B14CD7B024F3DD7F42CC40ABE0C6ED347454D8AB";
  auto [read, backup] =
      ReadFileGFBuffer(":/test/openkeychain/okc_ecc_backup.sec.pgp");
  ASSERT_TRUE(read);
  QTemporaryDir dir;
  const auto path = dir.filePath("backup_2026-12-03.sec.pgp");
  QFile file(path);
  ASSERT_TRUE(file.open(QIODevice::WriteOnly));
  file.write(backup.ConvertToQByteArray());
  file.close();

  QStringList codes;
  QList<SecretPromptSpec> asked;
  RunOnMainThread([&codes, &asked]() {
    auto platform = UnlockPlatform::System();
    platform.has_native_prompt = []() { return true; };
    platform.show_prompt = [&codes, &asked](const SecretPromptSpec& spec,
                                            const SecretPromptCallback& done) {
      asked << spec;
      SecretPromptAnswer answer;
      if (!codes.isEmpty()) answer.secret = GFBuffer(codes.takeFirst());
      done(answer);
    };
    SetUnlockPlatformForTest(platform);
  });
  const auto import_backup = [this, &path]() {
    return Import(
        [&path](auto* i) { i->importFile(QUrl::fromLocalFile(path)); });
  };

  // Given up at the first prompt.
  const auto cancelled = import_backup();
  EXPECT_EQ(cancelled.value("problem").toString(), "cancelled");
  EXPECT_FALSE(HasKey(kOkcFpr));

  // Three wrong codes.
  RunOnMainThread([&codes, &asked]() {
    asked.clear();
    codes = {"1111-2222-3333-4444-5555-6666-7777-8888-9999",
             "1111-2222-3333-4444-5555-6666-7777-8888-9998",
             "1111-2222-3333-4444-5555-6666-7777-8888-9997"};
  });
  const auto wrong = import_backup();
  EXPECT_EQ(wrong.value("problem").toString(), "wrong_code");
  EXPECT_FALSE(wrong.value("message").toString().isEmpty());
  RunOnMainThread([&asked]() { EXPECT_EQ(asked.size(), 3); });
  EXPECT_FALSE(HasKey(kOkcFpr));

  // A wrong one, then the code typed without its dashes.
  RunOnMainThread([&codes, &asked]() {
    asked.clear();
    codes = {"1111-2222-3333-4444-5555-6666-7777-8888-9999",
             "554172363044339330759707612534347582"};
  });
  const auto opened = import_backup();
  RunOnMainThread([]() { SetUnlockPlatformForTest(std::nullopt); });
  EXPECT_FALSE(opened.contains("problem"));
  EXPECT_EQ(opened.value("imported").toInt(), 1);
  EXPECT_EQ(opened.value("secretImported").toInt(), 1);
  RunOnMainThread([&asked]() {
    ASSERT_EQ(asked.size(), 2);
    EXPECT_TRUE(asked.at(0).purpose.contains("55"));
    EXPECT_TRUE(asked.at(0).error.isEmpty());
    EXPECT_FALSE(asked.at(1).error.isEmpty());
    EXPECT_TRUE(asked.at(0).remember.isEmpty());
  });
  ASSERT_TRUE(HasKey(kOkcFpr));

  ASSERT_TRUE(Act([kOkcFpr](auto* a) { a->remove(kOkcFpr); }).succeeded);
}

}  // namespace GpgFrontend::Test::Mobile
