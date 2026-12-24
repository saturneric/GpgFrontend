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

#include <QSignalSpy>
#include <map>

#include "MobileCryptoTest.h"
#include "core/function/CoreSignalStation.h"
#include "core/function/rpgp/PasswordFetcher.h"
#include "core/model/GpgPassphraseContext.h"
#include "crypto/BiometricUnlock.h"
#include "crypto/TextCryptoController.h"
#include "lifecycle/AppLifecycle.h"
#include "model/KeyActionsController.h"
#include "model/KeyNotesController.h"

namespace GpgFrontend::Test::Mobile {

using GpgFrontend::Mobile::AppLifecycle;
using GpgFrontend::Mobile::PassphraseEntryName;
using GpgFrontend::Mobile::SetUnlockPlatformForTest;
using GpgFrontend::Mobile::TextCryptoController;
using GpgFrontend::Mobile::UnlockPlatform;

namespace {

constexpr auto kPassphrase = "unlock correct horse";
constexpr auto kMessage = "Asked by the system, opened by a finger.";

/// The platform's dialog and vault, played by the test. Interface thread
/// only, as the broker uses them.
struct FakeUnlock {
  bool native = true;
  bool biometric = true;
  std::map<QString, QString> vault;  ///< entry -> passphrase
  QStringList forgotten;
  QStringList sealed;
  QString sealed_for;  ///< the key the last save named
  QStringList opened;
  std::vector<SecretPromptSpec> prompts;
  SecretPromptCallback prompt;  ///< the dialog on screen's answer
  BiometricCallback check;      ///< the check on screen's answer
  int cleared = 0;
  int dismissed = 0;
  int checks_cancelled = 0;

  auto Platform() -> UnlockPlatform {
    UnlockPlatform p;
    p.has_native_prompt = [this]() { return native; };
    p.show_prompt = [this](const SecretPromptSpec& spec,
                           SecretPromptCallback done) {
      prompts.push_back(spec);
      prompt = std::move(done);
    };
    p.clear_prompt = [this]() { ++cleared; };
    p.dismiss_prompt = [this]() {
      ++dismissed;
      prompt = {};
    };
    p.biometric_available = [this]() { return biometric; };
    p.has_secret = [this](const QString& entry) {
      return vault.count(entry) > 0;
    };
    p.forget_secret = [this](const QString& entry) {
      vault.erase(entry);
      forgotten << entry;
    };
    p.seal = [this](const QString& entry, const GFBuffer& secret,
                    const BiometricTexts& texts, BiometricCallback done) {
      sealed << entry;
      sealed_for = texts.subtitle;
      vault[entry] = secret.ConvertToQString();
      if (done) done({BiometricStatus::kOK, {}});
    };
    p.open = [this](const QString& entry, const BiometricTexts&,
                    BiometricCallback done) {
      opened << entry;
      check = std::move(done);
    };
    p.cancel_check = [this]() {
      ++checks_cancelled;
      check = {};
    };
    return p;
  }
};

}  // namespace

class PassphraseUnlockTest : public ::testing::Test {
 protected:
  static inline QString key_;
  static inline QString encrypted_;

  static void SetUpTestSuite() { key_ = GenerateKey("Unlock", kPassphrase); }

  void SetUp() override {
    ASSERT_FALSE(key_.isEmpty());
    ClearRpgpPasswordCache();
    RunOnMainThread([this]() {
      fake_ = new FakeUnlock();
      SetUnlockPlatformForTest(fake_->Platform());
      crypto_ = new TextCryptoController();
    });
    if (encrypted_.isEmpty()) {
      Start([](auto* c) { c->encrypt(kMessage, {key_}); });
      encrypted_ = Finish().value("output").toString();
    }
    ASSERT_FALSE(encrypted_.isEmpty());
  }

  void TearDown() override {
    RunOnMainThread([]() { Broker()->CancelAll(); });
    RunOnMainThread([this]() {
      SetUnlockPlatformForTest(std::nullopt);
      delete crypto_;
      delete fake_;
    });
  }

  void Start(const std::function<void(TextCryptoController*)>& op) {
    RunOnMainThread([this, &op]() { op(crypto_); });
  }

  void Decrypt() {
    ClearRpgpPasswordCache();
    Start([](auto* c) { c->decrypt(encrypted_); });
  }

  auto Finish() -> QVariantMap {
    EXPECT_TRUE(PollUntil(
        [this]() {
          bool busy = true;
          RunOnMainThread([this, &busy]() { busy = crypto_->Busy(); });
          return !busy;
        },
        20000));
    QVariantMap result;
    RunOnMainThread([this, &result]() {
      result = crypto_->Result();
      result.insert("output", crypto_->Output());
    });
    return result;
  }

  /// Wait for the fake to hold @p what.
  auto WaitForFake(const std::function<bool(FakeUnlock&)>& what) -> bool {
    return PollUntil(
        [this, &what]() {
          bool there = false;
          RunOnMainThread([this, &what, &there]() { there = what(*fake_); });
          return there;
        },
        20000);
  }

  void AnswerDialog(const QString& passphrase, bool remember) {
    RunOnMainThread([this, &passphrase, remember]() {
      auto done = std::exchange(fake_->prompt, {});
      ASSERT_TRUE(done);
      done({GFBuffer(passphrase), remember});
    });
  }

  void AnswerCheck(BiometricStatus status, const QString& secret = {}) {
    RunOnMainThread([this, status, &secret]() {
      auto done = std::exchange(fake_->check, {});
      ASSERT_TRUE(done);
      done({status, GFBuffer(secret)});
    });
  }

  /// Read the fake on its thread.
  template <typename T>
  auto Read(const std::function<T(FakeUnlock&)>& what) -> T {
    T value{};
    RunOnMainThread([this, &what, &value]() { value = what(*fake_); });
    return value;
  }

  /// Save the key's passphrase for biometric unlock, as the person would;
  /// the vault entry's name.
  auto Save() -> QString {
    Decrypt();
    EXPECT_TRUE(WaitForFake([](auto& f) { return bool(f.prompt); }));
    AnswerDialog(kPassphrase, true);
    EXPECT_EQ(Finish().value("output").toString(), QString(kMessage));
    const auto sealed =
        Read<QStringList>([](FakeUnlock& f) { return f.sealed; });
    return sealed.isEmpty() ? QString() : sealed.last();
  }

  FakeUnlock* fake_ = nullptr;
  TextCryptoController* crypto_ = nullptr;
};

TEST_F(PassphraseUnlockTest, ThePlatformsDialogAsksAndTheSheetStaysShut) {
  Decrypt();
  ASSERT_TRUE(WaitForFake([](auto& f) { return bool(f.prompt); }));
  EXPECT_TRUE(CurrentRequest().value("native").toBool());
  const auto spec =
      Read<SecretPromptSpec>([](FakeUnlock& f) { return f.prompts.back(); });
  // What it is for, and the key, shown apart: the message has nothing left
  // to say.
  EXPECT_FALSE(spec.purpose.isEmpty());
  EXPECT_FALSE(spec.key_name.isEmpty());
  EXPECT_FALSE(spec.key_id.isEmpty());
  EXPECT_TRUE(spec.message.isEmpty());
  EXPECT_TRUE(spec.error.isEmpty());
  EXPECT_FALSE(spec.remember.isEmpty());

  AnswerDialog(kPassphrase, false);
  EXPECT_EQ(Finish().value("output").toString(), QString(kMessage));
  EXPECT_TRUE(
      Read<QStringList>([](FakeUnlock& f) { return f.sealed; }).isEmpty());
}

// The user's nickname leads, and the key's own name stays beside it.
TEST_F(PassphraseUnlockTest, ThePromptNamesTheKeyByItsNicknameToo) {
  GpgFrontend::Mobile::KeyNotesController names;
  ASSERT_TRUE(names.setNickname(key_, "Zebra Bob"));
  const auto cleanup = qScopeGuard([&] { names.setNickname(key_, {}); });

  Decrypt();
  ASSERT_TRUE(WaitForFake([](auto& f) { return bool(f.prompt); }));
  EXPECT_TRUE(CurrentRequest().value("key").toString().startsWith("Zebra Bob"));
  const auto spec =
      Read<SecretPromptSpec>([](FakeUnlock& f) { return f.prompts.back(); });
  EXPECT_TRUE(spec.key_name.startsWith("Zebra Bob ("))
      << spec.key_name.toStdString();
  EXPECT_TRUE(spec.key_name.contains("Unlock"));

  // Saved for next time, the question for the finger names it the same way.
  AnswerDialog(kPassphrase, true);
  EXPECT_EQ(Finish().value("output").toString(), QString(kMessage));
  const auto saved_for =
      Read<QString>([](FakeUnlock& f) { return f.sealed_for; });
  EXPECT_TRUE(saved_for.startsWith("Zebra Bob")) << saved_for.toStdString();
  EXPECT_TRUE(saved_for.contains("Unlock")) << saved_for.toStdString();
}

TEST_F(PassphraseUnlockTest, ANewKeysPassphraseIsChosenInThePlatformsDialog) {
  // As the engine asks when it makes a key: a new passphrase, typed twice.
  const auto context = QSharedPointer<GpgPassphraseContext>::create();
  context->SetPassphraseInfo(QStringLiteral("Generate Primary Key"));
  context->SetAskForNew(true);
  context->SetShouldConfirm(true);
  RunOnMainThread([&context]() {
    emit GpgFrontend::CoreSignalStation::GetInstance()
        -> SignalNeedUserInputPassphrase(context);
  });
  ASSERT_TRUE(WaitForFake([](auto& f) { return bool(f.prompt); }));
  EXPECT_TRUE(CurrentRequest().value("native").toBool());
  const auto spec =
      Read<SecretPromptSpec>([](FakeUnlock& f) { return f.prompts.back(); });
  EXPECT_FALSE(spec.repeat.isEmpty());
  EXPECT_FALSE(spec.mismatch.isEmpty());
  EXPECT_TRUE(spec.purpose.contains(QStringLiteral("new key")));
  // No key yet, and nothing to save: it has opened nothing.
  EXPECT_TRUE(spec.key_name.isEmpty());
  EXPECT_TRUE(spec.key_id.isEmpty());
  EXPECT_TRUE(spec.remember.isEmpty());

  AnswerDialog(kPassphrase, false);
  EXPECT_TRUE(PollUntil(
      [&context]() { return !context->GetPassphrase().Empty(); }, 5000));
  EXPECT_EQ(context->GetPassphrase().ConvertToQString(), QString(kPassphrase));
}

TEST_F(PassphraseUnlockTest, WithoutBiometricsNothingIsOfferedToSave) {
  RunOnMainThread([this]() { fake_->biometric = false; });
  Decrypt();
  ASSERT_TRUE(WaitForFake([](auto& f) { return bool(f.prompt); }));
  EXPECT_TRUE(Read<SecretPromptSpec>([](FakeUnlock& f) {
                return f.prompts.back();
              }).remember.isEmpty());
  AnswerDialog(kPassphrase, false);
  EXPECT_EQ(Finish().value("output").toString(), QString(kMessage));
}

TEST_F(PassphraseUnlockTest, WithoutThePlatformsDialogTheSheetAsks) {
  RunOnMainThread([this]() { fake_->native = false; });
  Decrypt();
  const auto request = WaitForRequest();
  ASSERT_FALSE(request.isEmpty());
  EXPECT_FALSE(request.value("native").toBool());
  Answer(kPassphrase);
  EXPECT_EQ(Finish().value("output").toString(), QString(kMessage));
}

TEST_F(PassphraseUnlockTest, OnlyAPassphraseThatWorkedIsSaved) {
  Decrypt();
  ASSERT_TRUE(WaitForFake([](auto& f) { return bool(f.prompt); }));
  AnswerDialog("not the passphrase", true);
  const auto failed = Finish();
  EXPECT_EQ(failed.value("reason").toString(), "bad_passphrase");
  EXPECT_TRUE(
      Read<QStringList>([](FakeUnlock& f) { return f.sealed; }).isEmpty());

  const auto entry = Save();
  ASSERT_FALSE(entry.isEmpty());
  EXPECT_TRUE(entry.startsWith(PassphraseEntryName({})));
  EXPECT_EQ(Read<QString>([&entry](FakeUnlock& f) { return f.vault[entry]; }),
            QString(kPassphrase));
}

// A decryption tries the next key only after one failed: a passphrase
// typed for a key that did not open the message is not saved, though the
// message was opened with another.
TEST_F(PassphraseUnlockTest, APassphraseThatOpenedNothingIsNotSaved) {
  RunOnMainThread([this]() { fake_->native = false; });
  const auto other = GenerateKey("Unlock Other", kPassphrase);
  ASSERT_FALSE(other.isEmpty());
  RunOnMainThread([this]() { fake_->native = true; });
  Start([&other](auto* c) { c->encrypt(kMessage, {key_, other}); });
  const auto to_both = Finish().value("output").toString();
  ASSERT_FALSE(to_both.isEmpty());

  ClearRpgpPasswordCache();
  Start([&to_both](auto* c) { c->decrypt(to_both); });
  ASSERT_TRUE(WaitForFake([](auto& f) { return bool(f.prompt); }));
  AnswerDialog("not the passphrase", true);
  // The other key is asked for next, and opens it.
  ASSERT_TRUE(WaitForFake(
      [](auto& f) { return f.prompts.size() >= 2 && bool(f.prompt); }));
  AnswerDialog(kPassphrase, false);
  EXPECT_EQ(Finish().value("output").toString(), QString(kMessage));
  EXPECT_TRUE(
      Read<QStringList>([](FakeUnlock& f) { return f.sealed; }).isEmpty());
}

// Key work beside an operation (a key change) asks for passphrases too, and
// its prompts cannot be told from the operation's: saving is not offered
// then, so an answer is never saved by an operation it did not open.
TEST_F(PassphraseUnlockTest, NothingIsOfferedToSaveWhileKeyWorkRuns) {
  RunOnMainThread(
      []() { GpgFrontend::Mobile::KeyActionsController::CountRunning(+1); });
  Decrypt();
  ASSERT_TRUE(WaitForFake([](auto& f) { return bool(f.prompt); }));
  const auto remember =
      Read<QString>([](FakeUnlock& f) { return f.prompts.back().remember; });
  AnswerDialog(kPassphrase, false);
  EXPECT_EQ(Finish().value("output").toString(), QString(kMessage));
  RunOnMainThread(
      []() { GpgFrontend::Mobile::KeyActionsController::CountRunning(-1); });
  EXPECT_TRUE(remember.isEmpty());
}

TEST_F(PassphraseUnlockTest, ASavedPassphraseOpensWithoutTyping) {
  const auto entry = Save();
  ASSERT_FALSE(entry.isEmpty());
  const auto dialogs =
      Read<size_t>([](FakeUnlock& f) { return f.prompts.size(); });

  Decrypt();
  ASSERT_TRUE(WaitForFake([](auto& f) { return bool(f.check); }));
  EXPECT_TRUE(CurrentRequest().value("native").toBool());
  AnswerCheck(BiometricStatus::kOK, kPassphrase);
  EXPECT_EQ(Finish().value("output").toString(), QString(kMessage));
  EXPECT_EQ(Read<size_t>([](FakeUnlock& f) { return f.prompts.size(); }),
            dialogs);
}

TEST_F(PassphraseUnlockTest, ASavedPassphraseThatNoLongerWorksIsForgotten) {
  const auto entry = Save();
  ASSERT_FALSE(entry.isEmpty());
  RunOnMainThread([this, &entry]() { fake_->vault[entry] = "changed since"; });

  QSignalSpy* notices = nullptr;
  RunOnMainThread([&notices]() {
    notices = new QSignalSpy(Broker(), &PassphraseBroker::SignalNotice);
  });
  Decrypt();
  ASSERT_TRUE(WaitForFake([](auto& f) { return bool(f.check); }));
  AnswerCheck(BiometricStatus::kOK, "changed since");
  EXPECT_EQ(Finish().value("reason").toString(), "bad_passphrase");
  EXPECT_TRUE(Read<QStringList>([](FakeUnlock& f) {
                return f.forgotten;
              }).contains(entry));
  RunOnMainThread([&notices]() {
    EXPECT_EQ(notices->count(), 1);
    delete notices;
  });
}

TEST_F(PassphraseUnlockTest, TurningTheCheckDownAsksForTheTypedPassphrase) {
  const auto entry = Save();
  ASSERT_FALSE(entry.isEmpty());

  Decrypt();
  ASSERT_TRUE(WaitForFake([](auto& f) { return bool(f.check); }));
  AnswerCheck(BiometricStatus::kUSE_FALLBACK);
  ASSERT_TRUE(WaitForFake([](auto& f) { return bool(f.prompt); }));
  EXPECT_TRUE(Read<SecretPromptSpec>([](FakeUnlock& f) {
                return f.prompts.back();
              }).error.isEmpty());
  AnswerDialog(kPassphrase, false);
  EXPECT_EQ(Finish().value("output").toString(), QString(kMessage));

  // Biometrics changed: the dialog says why it asks.
  Decrypt();
  ASSERT_TRUE(WaitForFake([](auto& f) { return bool(f.check); }));
  AnswerCheck(BiometricStatus::kINVALIDATED);
  ASSERT_TRUE(WaitForFake([](auto& f) { return bool(f.prompt); }));
  EXPECT_FALSE(Read<SecretPromptSpec>([](FakeUnlock& f) {
                 return f.prompts.back();
               }).error.isEmpty());
  AnswerDialog(kPassphrase, false);
  EXPECT_EQ(Finish().value("output").toString(), QString(kMessage));
}

TEST_F(PassphraseUnlockTest, CancellingTheCheckCancelsTheOperation) {
  const auto entry = Save();
  ASSERT_FALSE(entry.isEmpty());

  Decrypt();
  ASSERT_TRUE(WaitForFake([](auto& f) { return bool(f.check); }));
  AnswerCheck(BiometricStatus::kCANCELLED);
  EXPECT_TRUE(Finish().value("cancelled").toBool());
}

TEST_F(PassphraseUnlockTest, TheBackgroundEmptiesTheDialogButKeepsIt) {
  auto* lifecycle = AppLifecycle::create(nullptr, nullptr);
  ASSERT_NE(lifecycle, nullptr);
  Decrypt();
  ASSERT_TRUE(WaitForFake([](auto& f) { return bool(f.prompt); }));
  RunOnMainThread([lifecycle]() {
    lifecycle->OnApplicationStateChanged(Qt::ApplicationSuspended);
    lifecycle->OnApplicationStateChanged(Qt::ApplicationActive);
  });
  EXPECT_EQ(Read<int>([](FakeUnlock& f) { return f.cleared; }), 1);
  EXPECT_EQ(Read<int>([](FakeUnlock& f) { return f.dismissed; }), 0);
  AnswerDialog(kPassphrase, false);
  EXPECT_EQ(Finish().value("output").toString(), QString(kMessage));
}

}  // namespace GpgFrontend::Test::Mobile
