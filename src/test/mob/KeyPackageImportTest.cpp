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

#include <QFile>
#include <QTemporaryDir>

#include "MobileCryptoTest.h"
#include "core/function/KeyPackageOperator.h"
#include "core/function/openpgp/KeyManagementOperation.h"
#include "files/ScratchFiles.h"
#include "model/KeyActionsController.h"
#include "model/KeyPackageImportController.h"

namespace GpgFrontend::Test::Mobile {

using GpgFrontend::Mobile::KeyPackageImportController;

namespace {

auto Channel() -> int { return UsableDefaultChannelHandle(); }

auto KeyOf(const QString& fpr) -> GpgKeyPtr {
  GpgKeyRepository::GetInstance(Channel()).FlushKeyCache();
  return GpgKeyRepository::GetInstance(Channel()).GetKeyPtr(fpr.toUpper());
}

void Remove(const QString& fpr) {
  if (auto key = KeyOf(fpr)) {
    KeyManagementOperation::GetInstance(Channel()).DeleteKey(key);
  }
  GpgKeyRepository::GetInstance(Channel()).FlushKeyCache();
}

/// The files of the cache folder the controller copies picks into.
auto ScratchCopies() -> QStringList {
  return QDir(GpgFrontend::Mobile::ScratchDirectory("key-packages"))
      .entryList(QDir::Files);
}

auto Url(const QString& path) -> QUrl { return QUrl::fromLocalFile(path); }

}  // namespace

/// The controller on the interface thread, as the sheet has it, and two
/// keys without passphrases written into a package, then deleted here.
class KeyPackageImportTest : public ::testing::Test {
 protected:
  KeyPackageImportController* importer_ = nullptr;
  QTemporaryDir dir_;
  QString alice_;
  QString bob_;

  struct Failure {
    QString message;
    bool retry_pin = false;
  };
  QList<Failure> failures_;
  QList<QPair<bool, QString>> finished_;

  void SetUp() override {
    ASSERT_TRUE(dir_.isValid());
    alice_ = GenerateKey("Alice Package", {});
    bob_ = GenerateKey("Bob Package", {});
    ASSERT_FALSE(alice_.isEmpty());
    ASSERT_FALSE(bob_.isEmpty());

    RunOnMainThread([this]() {
      importer_ = new KeyPackageImportController();
      QObject::connect(importer_, &KeyPackageImportController::SignalOpenFailed,
                       [this](const QString& message, bool retry_pin) {
                         failures_.append({message, retry_pin});
                       });
      QObject::connect(importer_, &KeyPackageImportController::SignalFinished,
                       [this](bool imported, const QString& error) {
                         finished_.append({imported, error});
                       });
    });
  }

  void TearDown() override {
    RunOnMainThread([this]() { delete importer_; });
    Remove(alice_);
    Remove(bob_);
  }

  /// Write both keys, secret parts too (but for a package of public keys
  /// only), into a package in the temporary folder; then delete them here,
  /// as a phone that never had them.
  void Write(KeyPackageProtection protection, const QString& key_name) {
    KeyPackageV3Request request;
    request.package_path = dir_.filePath("pkg.gfpack");
    request.key_path = dir_.filePath(key_name);
    request.keys = {KeyOf(alice_), KeyOf(bob_)};
    request.secret = protection != KeyPackageProtection::kPUBLIC_ONLY;
    request.protection = protection;
    if (protection == KeyPackageProtection::kPIN_FILE) {
      request.pin = GFBuffer(QString("2468"));
    }
    const auto written =
        KeyPackageOperator::GetInstance(Channel()).GenerateKeyPackageV3Sync(
            request);
    ASSERT_TRUE(written.error.isEmpty()) << written.error.toStdString();
    Remove(alice_);
    Remove(bob_);
    ASSERT_TRUE(KeyOf(alice_) == nullptr);
  }

  /// Run @p op on the controller and wait until it is no longer busy.
  void Do(const std::function<void(KeyPackageImportController*)>& op) {
    RunOnMainThread([this, &op]() { op(importer_); });
    ASSERT_TRUE(PollUntil(
        [this]() {
          bool busy = true;
          RunOnMainThread([this, &busy]() { busy = importer_->Busy(); });
          return !busy;
        },
        60000));
  }

  template <typename T>
  auto Read(const std::function<T(KeyPackageImportController*)>& get) -> T {
    T value{};
    RunOnMainThread([this, &get, &value]() { value = get(importer_); });
    return value;
  }
};

TEST_F(KeyPackageImportTest, PickedTogetherOpenedWithThePinAndImportedInPart) {
  Write(KeyPackageProtection::kPIN_FILE, "pkg.key");

  // Picked together, the key file first: told apart all the same.
  Do([this](auto* i) {
    i->choose(
        {Url(dir_.filePath("pkg.key")), Url(dir_.filePath("pkg.gfpack"))});
  });
  EXPECT_EQ(Read<QString>([](auto* i) { return i->PackageName(); }),
            "pkg.gfpack");
  EXPECT_EQ(Read<QString>([](auto* i) { return i->KeyFileName(); }), "pkg.key");
  EXPECT_TRUE(Read<bool>([](auto* i) { return i->NeedsKeyFile(); }));
  EXPECT_TRUE(Read<bool>([](auto* i) { return i->FilesReady(); }));
  EXPECT_EQ(ScratchCopies().size(), 2);

  // A wrong PIN is asked again; nothing is opened.
  Do([](auto* i) { i->open("1357"); });
  ASSERT_EQ(failures_.size(), 1);
  EXPECT_TRUE(failures_.front().retry_pin);
  EXPECT_FALSE(Read<bool>([](auto* i) { return i->Opened(); }));

  Do([](auto* i) { i->open("2468"); });
  ASSERT_TRUE(Read<bool>([](auto* i) { return i->Opened(); }));
  const auto keys = Read<QVariantList>([](auto* i) { return i->Keys(); });
  ASSERT_EQ(keys.size(), 2);
  // Both keys the header counts were read: nothing to say about the rest.
  EXPECT_TRUE(
      Read<QString>([](auto* i) { return i->UnreadableText(); }).isEmpty());
  for (const auto& key : keys) {
    const auto row = key.toMap();
    EXPECT_TRUE(row.value("selected").toBool());
    EXPECT_FALSE(row.value("alreadyPresent").toBool());
    EXPECT_FALSE(row.value("status").toString().isEmpty());
  }

  // Bob is left out: only Alice comes in, with her secret key.
  Do([this](auto* i) { i->setSelected(bob_.toUpper(), false); });
  EXPECT_EQ(Read<int>([](auto* i) { return i->SelectedCount(); }), 1);
  Do([](auto* i) { i->importSelected(); });
  ASSERT_EQ(finished_.size(), 1);
  EXPECT_TRUE(finished_.front().first);
  const auto result = Read<QVariantMap>([](auto* i) { return i->Result(); });
  EXPECT_EQ(result.value("imported").toInt(), 1);
  EXPECT_EQ(result.value("secretImported").toInt(), 1);
  auto alice = KeyOf(alice_);
  ASSERT_TRUE(alice != nullptr);
  EXPECT_TRUE(alice->IsPrivateKey());
  EXPECT_TRUE(KeyOf(bob_) == nullptr);

  // The opened package is not kept past its import; the copies go with
  // reset().
  EXPECT_FALSE(Read<bool>([](auto* i) { return i->Opened(); }));
  Do([](auto* i) { i->reset(); });
  EXPECT_TRUE(ScratchCopies().isEmpty());
}

TEST_F(KeyPackageImportTest, APackageAloneWaitsForItsKeyFile) {
  Write(KeyPackageProtection::kPIN_FILE, "pkg.key");

  Do([this](auto* i) { i->choose({Url(dir_.filePath("pkg.gfpack"))}); });
  EXPECT_FALSE(Read<bool>([](auto* i) { return i->FilesReady(); }));
  // Not chosen yet is not a problem to name.
  EXPECT_TRUE(Read<QString>([](auto* i) { return i->Problem(); }).isEmpty());

  // The key file picked on its own goes with the package already chosen.
  Do([this](auto* i) { i->choose({Url(dir_.filePath("pkg.key"))}); });
  EXPECT_EQ(Read<QString>([](auto* i) { return i->PackageName(); }),
            "pkg.gfpack");
  EXPECT_TRUE(Read<bool>([](auto* i) { return i->FilesReady(); }));

  Do([](auto* i) { i->open("2468"); });
  EXPECT_TRUE(Read<bool>([](auto* i) { return i->Opened(); }));

  // Back to the PIN: the opened package is let go of, the files kept.
  Do([](auto* i) { i->closePackage(); });
  EXPECT_FALSE(Read<bool>([](auto* i) { return i->Opened(); }));
  EXPECT_TRUE(Read<QVariantList>([](auto* i) { return i->Keys(); }).isEmpty());
  EXPECT_TRUE(Read<bool>([](auto* i) { return i->FilesReady(); }));
}

TEST_F(KeyPackageImportTest, APlainPackageOpensWithItsPickedKeyFile) {
  Write(KeyPackageProtection::kPLAIN, "pkg.gfkey");

  Do([this](auto* i) {
    i->choose(
        {Url(dir_.filePath("pkg.gfpack")), Url(dir_.filePath("pkg.gfkey"))});
  });
  EXPECT_FALSE(Read<bool>([](auto* i) { return i->NeedsKeyFile(); }));
  EXPECT_TRUE(Read<bool>([](auto* i) { return i->PlainKeyPicked(); }));
  EXPECT_TRUE(Read<bool>([](auto* i) { return i->FilesReady(); }));

  // A key typed wins over the file, and a wrong one is asked again: one
  // mistyped, said before anything is opened, and another key.
  Do([](auto* i) { i->open("gfkp3:wrong"); });
  ASSERT_EQ(failures_.size(), 1);
  EXPECT_TRUE(failures_.at(0).retry_pin);
  Do([](auto* i) { i->open("gfkp3:" + QString(64, '0')); });
  ASSERT_EQ(failures_.size(), 2);
  EXPECT_TRUE(failures_.at(1).retry_pin);
  EXPECT_NE(failures_.at(1).message, failures_.at(0).message);
  EXPECT_FALSE(Read<bool>([](auto* i) { return i->Opened(); }));

  // Nothing typed: the picked key file opens it.
  Do([](auto* i) { i->open({}); });
  ASSERT_TRUE(Read<bool>([](auto* i) { return i->Opened(); }));
  EXPECT_EQ(Read<QVariantList>([](auto* i) { return i->Keys(); }).size(), 2);
  // Their passphrases were never set: said before they are imported.
  EXPECT_TRUE(Read<bool>([](auto* i) { return i->Unprotected(); }));
}

TEST_F(KeyPackageImportTest, APublicOnlyPackageOpensWithNothing) {
  Write(KeyPackageProtection::kPUBLIC_ONLY, "pkg.key");
  EXPECT_FALSE(QFileInfo::exists(dir_.filePath("pkg.key")));

  Do([this](auto* i) { i->choose({Url(dir_.filePath("pkg.gfpack"))}); });
  EXPECT_FALSE(Read<bool>([](auto* i) { return i->NeedsUnlock(); }));
  EXPECT_FALSE(Read<bool>([](auto* i) { return i->NeedsKeyFile(); }));
  EXPECT_TRUE(Read<bool>([](auto* i) { return i->FilesReady(); }));

  // Whatever is passed, nothing is needed.
  Do([](auto* i) { i->open({}); });
  EXPECT_TRUE(failures_.isEmpty());
  ASSERT_TRUE(Read<bool>([](auto* i) { return i->Opened(); }));
  EXPECT_EQ(Read<QVariantList>([](auto* i) { return i->Keys(); }).size(), 2);
  EXPECT_FALSE(Read<bool>([](auto* i) { return i->Unprotected(); }));

  Do([](auto* i) { i->importSelected(); });
  ASSERT_EQ(finished_.size(), 1);
  EXPECT_TRUE(finished_.front().first);
  auto alice = KeyOf(alice_);
  ASSERT_TRUE(alice != nullptr);
  EXPECT_FALSE(alice->IsPrivateKey());
}

// The sheet closed under an import: the import still counts itself out, or
// no key database could be switched again in this session.
TEST_F(KeyPackageImportTest, AnImportLeftByItsPageStillEnds) {
  Write(KeyPackageProtection::kPUBLIC_ONLY, "pkg.key");
  Do([this](auto* i) { i->choose({Url(dir_.filePath("pkg.gfpack"))}); });
  Do([](auto* i) { i->open({}); });
  ASSERT_TRUE(Read<bool>([](auto* i) { return i->Opened(); }));

  RunOnMainThread([this]() {
    importer_->importSelected();
    delete importer_;
    importer_ = nullptr;
  });
  EXPECT_TRUE(PollUntil(
      []() {
        bool running = true;
        RunOnMainThread([&running]() {
          running = GpgFrontend::Mobile::KeyActionsController::AnyRunning();
        });
        return !running;
      },
      60000));
  EXPECT_TRUE(finished_.isEmpty());
}

TEST_F(KeyPackageImportTest, PicksThatCannotBeToldApartChangeNothing) {
  Write(KeyPackageProtection::kPIN_FILE, "pkg.key");
  QFile::copy(dir_.filePath("pkg.gfpack"), dir_.filePath("other.gfpack"));

  Do([this](auto* i) {
    i->choose(
        {Url(dir_.filePath("pkg.gfpack")), Url(dir_.filePath("other.gfpack"))});
  });
  EXPECT_TRUE(
      Read<QString>([](auto* i) { return i->PackageName(); }).isEmpty());
  EXPECT_FALSE(Read<QString>([](auto* i) { return i->Problem(); }).isEmpty());

  // A file that is no package, picked alone, is not taken for one.
  const auto text = dir_.filePath("notes.txt");
  QFile file(text);
  ASSERT_TRUE(file.open(QIODevice::WriteOnly));
  file.write("hello");
  file.close();
  Do([&text](auto* i) { i->choose({Url(text)}); });
  EXPECT_TRUE(
      Read<QString>([](auto* i) { return i->PackageName(); }).isEmpty());
  EXPECT_FALSE(Read<QString>([](auto* i) { return i->Problem(); }).isEmpty());
}

TEST_F(KeyPackageImportTest, ADocumentThatCannotBeReadIsNamed) {
  Do([this](auto* i) {
    i->choose({Url(dir_.filePath("gone.gfpack")), Url(dir_.filePath("x.key"))});
  });
  EXPECT_EQ(Read<QString>([](auto* i) { return i->PackageName(); }),
            "gone.gfpack");
  EXPECT_FALSE(Read<bool>([](auto* i) { return i->FilesReady(); }));
  EXPECT_FALSE(Read<QString>([](auto* i) { return i->Problem(); }).isEmpty());
}

}  // namespace GpgFrontend::Test::Mobile
