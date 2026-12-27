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
#include <QTemporaryDir>

#include "MobileCryptoTest.h"
#include "core/function/GlobalSettingStation.h"
#include "core/function/SettingCatalog.h"
#include "core/function/openpgp/ChannelHandle.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/KeyImportExportOperation.h"
#include "core/function/openpgp/KeyManagementOperation.h"
#include "core/function/openpgp/MessageCryptoOperation.h"
#include "core/function/openpgp/PassphraseService.h"
#include "core/function/openpgp/SmartCardOperation.h"
#include "core/function/rpgp/PasswordFetcher.h"
#include "crypto/BiometricUnlock.h"
#include "model/OtherAppsController.h"
#include "openpgpapi/ApiApps.h"
#include "openpgpapi/ApiHandler.h"
#include "openpgpapi/ApiKeys.h"
#include "openpgpapi/ApiUnlock.h"

namespace GpgFrontend::Test::Mobile {

using GpgFrontend::Mobile::AddressOf;
using GpgFrontend::Mobile::ApiAppStatus;
using GpgFrontend::Mobile::ApiKeyId;
using GpgFrontend::Mobile::ApiPassphrases;
using GpgFrontend::Mobile::CanEncryptTo;
using GpgFrontend::Mobile::CanSignWith;
using GpgFrontend::Mobile::KeyIdOfFingerprint;
using GpgFrontend::Mobile::OpenPgpApiHandler;
using GpgFrontend::Mobile::OpenPgpApiUnlock;

namespace {

constexpr auto kCaller = "com.example.mail";
constexpr auto kCallerCert = "AB12";
constexpr auto kAlicePassphrase = "api alice passphrase";
constexpr auto kDomain = "@mobile.example.invalid";

auto Action(const char* name) -> QString {
  return QStringLiteral("org.openintents.openpgp.action.") +
         QLatin1String(name);
}

auto Address(const QString& name) -> QString {
  return name.toLower() + kDomain;
}

auto Call(const char* action) -> OpenPgpApiCall {
  OpenPgpApiCall call;
  call.action = Action(action);
  call.caller = kCaller;
  call.caller_label = QStringLiteral("Mail");
  call.caller_cert = kCallerCert;
  return call;
}

auto KeyOf(const QString& fpr) -> GpgKeyPtr {
  return GpgKeyRepository::GetInstance(UsableDefaultChannelHandle())
      .GetKeyPtr(fpr);
}

}  // namespace

class OpenPgpApiTest : public ::testing::Test {
 protected:
  static inline QString alice_;   ///< with a passphrase
  static inline QString bob_;     ///< without
  static inline QString twin_a_;  ///< two keys of one address
  static inline QString twin_b_;

  static void SetUpTestSuite() {
    alice_ = GenerateKey("ApiAlice", kAlicePassphrase);
    bob_ = GenerateKey("ApiBob", {});
    twin_a_ = GenerateKey("ApiTwin", {});
    twin_b_ = GenerateKey("ApiTwin", {});
  }

  void SetUp() override {
    ASSERT_FALSE(alice_.isEmpty());
    ASSERT_FALSE(bob_.isEmpty());
    ASSERT_FALSE(twin_a_.isEmpty());
    ASSERT_FALSE(twin_b_.isEmpty());
    ClearRpgpPasswordCache();
    handler_ = std::make_unique<OpenPgpApiHandler>(OpenPgpApiHandler::Config{
        .channel = []() { return UsableDefaultChannelHandle(); },
        .enabled = [this]() { return enabled_; },
        .check_app =
            [](const QString& package, const QString& cert) {
              if (package != kCaller) return ApiAppStatus::kUNKNOWN;
              return cert == kCallerCert ? ApiAppStatus::kALLOWED
                                         : ApiAppStatus::kREPLACED;
            },
        .now_ms = [this]() { return now_; },
        .after_operation = [this]() { ++operations_; },
    });
  }

  void TearDown() override { ClearRpgpPasswordCache(); }

  auto Run(const OpenPgpApiCall& call) -> OpenPgpApiReply {
    return handler_->Execute(call);
  }

  /// @p text encrypted to @p recipient's address, armored.
  auto EncryptTo(const QString& name, const QString& text) -> GFBuffer {
    auto call = Call("ENCRYPT");
    call.user_ids = {name + " <" + Address(name) + ">"};
    call.armor = true;
    call.input = GFBuffer(text);
    const auto reply = Run(call);
    EXPECT_EQ(reply.code, OpenPgpApiResultCode::kSUCCESS)
        << reply.error_message.toStdString();
    return reply.output.value_or(GFBuffer());
  }

  std::unique_ptr<OpenPgpApiHandler> handler_;
  bool enabled_ = true;
  qint64 now_ = 1000000;
  int operations_ = 0;
};

TEST_F(OpenPgpApiTest, AnUnknownCallerIsAskedToBeAllowed) {
  auto call = Call("CHECK_PERMISSION");
  EXPECT_EQ(Run(call).code, OpenPgpApiResultCode::kSUCCESS);

  call.caller = QStringLiteral("com.example.other");
  auto reply = Run(call);
  EXPECT_EQ(reply.code, OpenPgpApiResultCode::kINTERACTION);
  EXPECT_EQ(reply.interaction, OpenPgpApiInteraction::kALLOW);
  ASSERT_EQ(reply.texts.size(), 4);
  // Named by the label it chose and by the package that is allowed: any app
  // can call itself "Mail".
  EXPECT_TRUE(reply.texts.value(0).contains(QStringLiteral("Mail")));
  EXPECT_TRUE(
      reply.texts.value(1).contains(QStringLiteral("com.example.other")));

  // Signed with another certificate: asked again, in other words.
  call.caller = kCaller;
  call.caller_cert = QStringLiteral("CD34");
  const auto replaced = Run(call);
  EXPECT_EQ(replaced.interaction, OpenPgpApiInteraction::kALLOW);
  EXPECT_NE(replaced.texts.value(1), reply.texts.value(1));
  EXPECT_TRUE(replaced.texts.value(1).contains(QString(kCaller)));
}

TEST_F(OpenPgpApiTest, TurnedOffRefusesEveryCall) {
  enabled_ = false;
  const auto reply = Run(Call("CHECK_PERMISSION"));
  EXPECT_EQ(reply.code, OpenPgpApiResultCode::kERROR);
  EXPECT_FALSE(reply.error_message.isEmpty());
}

TEST_F(OpenPgpApiTest, AnActionNotOfferedIsAnError) {
  const auto reply = Run(Call("BACKUP"));
  EXPECT_EQ(reply.code, OpenPgpApiResultCode::kERROR);
  EXPECT_EQ(reply.error, OpenPgpApiError::kGENERIC);
}

TEST_F(OpenPgpApiTest, SigningKeyIsChosenThenReturned) {
  auto call = Call("GET_SIGN_KEY_ID");
  call.user_id = Address("ApiAlice");
  const auto asked = Run(call);
  ASSERT_EQ(asked.code, OpenPgpApiResultCode::kINTERACTION);
  ASSERT_EQ(asked.interaction, OpenPgpApiInteraction::kCHOOSE_SIGN_KEY);
  ASSERT_EQ(asked.choice_ids.size(), asked.choice_labels.size());
  ASSERT_EQ(asked.choice_ids.size(), asked.choice_checked.size());
  const auto alice = ApiKeyId(*KeyOf(alice_));
  const auto at = asked.choice_ids.indexOf(alice);
  ASSERT_GE(at, 0);
  EXPECT_TRUE(asked.choice_checked.at(at)) << "the account's key comes chosen";
  EXPECT_EQ(asked.choice_checked.count(true), 1);

  call.sign_key_id = alice;
  const auto chosen = Run(call);
  ASSERT_EQ(chosen.code, OpenPgpApiResultCode::kSUCCESS);
  EXPECT_EQ(chosen.sign_key_id, alice);
  EXPECT_TRUE(chosen.primary_user_id.contains("ApiAlice"));
  EXPECT_GT(chosen.key_creation_ms, 0);
}

TEST_F(OpenPgpApiTest, DecryptingAsksToUnlockThenUsesWhatWasGiven) {
  const auto cipher = EncryptTo("ApiAlice", "for alice");
  ASSERT_FALSE(cipher.Empty());

  auto call = Call("DECRYPT_VERIFY");
  call.input = cipher;
  call.has_output = true;
  const auto asked = Run(call);
  ASSERT_EQ(asked.code, OpenPgpApiResultCode::kINTERACTION);
  ASSERT_EQ(asked.interaction, OpenPgpApiInteraction::kUNLOCK);
  ASSERT_FALSE(asked.unlock_fpr.isEmpty());

  // A wrong one: asked again, and the prompt is told so.
  handler_->Passphrases().Hold(asked.unlock_fpr, GFBuffer(QString("wrong")),
                               now_);
  ClearRpgpPasswordCache();
  const auto again = Run(call);
  ASSERT_EQ(again.interaction, OpenPgpApiInteraction::kUNLOCK);
  EXPECT_TRUE(handler_->Passphrases().WasWrong(asked.unlock_fpr));

  handler_->Passphrases().Hold(asked.unlock_fpr,
                               GFBuffer(QString(kAlicePassphrase)), now_);
  ClearRpgpPasswordCache();
  const auto done = Run(call);
  ASSERT_EQ(done.code, OpenPgpApiResultCode::kSUCCESS)
      << done.error_message.toStdString();
  EXPECT_EQ(done.output.value_or(GFBuffer()).ConvertToQString(), "for alice");
  EXPECT_EQ(done.decryption, OpenPgpApiDecryption::kENCRYPTED);
  ASSERT_TRUE(done.signature.has_value());
  EXPECT_EQ(done.signature->result, OpenPgpApiSignature::kNO_SIGNATURE);
  ASSERT_TRUE(done.metadata.has_value());
  EXPECT_GT(operations_, 0);

  // Held for the key, not the subkey that decrypted: signing with it is
  // not asked for again.
  EXPECT_EQ(asked.unlock_fpr, KeyOf(alice_)->Fingerprint().toUpper());
  ClearRpgpPasswordCache();
  auto sign = Call("DETACHED_SIGN");
  sign.sign_key_id = ApiKeyId(*KeyOf(alice_));
  sign.input = GFBuffer(QString("signed after decrypting"));
  EXPECT_EQ(Run(sign).code, OpenPgpApiResultCode::kSUCCESS);

  // Held no longer than its life.
  ClearRpgpPasswordCache();
  now_ += ApiPassphrases::kLifeMs;
  EXPECT_EQ(Run(call).interaction, OpenPgpApiInteraction::kUNLOCK);
}

// A message to a key whose passphrase is not held and to one that needs
// none is opened with the second: the first does not stop the decryption,
// and nobody is asked to unlock it.
TEST_F(OpenPgpApiTest, ALockedKeyDoesNotHideAnotherThatOpensTheMessage) {
  auto encrypt = Call("ENCRYPT");
  // The locked key first, as its packet then comes first.
  encrypt.user_ids = {"ApiAlice <" + Address("ApiAlice") + ">",
                      "ApiBob <" + Address("ApiBob") + ">"};
  encrypt.armor = true;
  encrypt.input = GFBuffer(QString("for alice and bob"));
  const auto encrypted = Run(encrypt);
  ASSERT_EQ(encrypted.code, OpenPgpApiResultCode::kSUCCESS)
      << encrypted.error_message.toStdString();

  ClearRpgpPasswordCache();
  auto call = Call("DECRYPT_VERIFY");
  call.input = encrypted.output.value_or(GFBuffer());
  call.has_output = true;
  const auto done = Run(call);
  ASSERT_EQ(done.code, OpenPgpApiResultCode::kSUCCESS)
      << done.error_message.toStdString();
  EXPECT_EQ(done.output.value_or(GFBuffer()).ConvertToQString(),
            "for alice and bob");
  EXPECT_FALSE(
      handler_->Passphrases().WasWrong(KeyOf(alice_)->Fingerprint().toUpper()));
}

TEST_F(OpenPgpApiTest, APassphraseTheCallerGivesIsUsedAndNeverAsked) {
  const auto cipher = EncryptTo("ApiAlice", "given");
  auto call = Call("DECRYPT_VERIFY");
  call.input = cipher;
  call.passphrase = GFBuffer(QString("not it"));
  const auto wrong = Run(call);
  EXPECT_EQ(wrong.code, OpenPgpApiResultCode::kERROR);
  EXPECT_EQ(wrong.error, OpenPgpApiError::kNO_OR_WRONG_PASSPHRASE);

  ClearRpgpPasswordCache();
  call.passphrase = GFBuffer(QString(kAlicePassphrase));
  const auto right = Run(call);
  ASSERT_EQ(right.code, OpenPgpApiResultCode::kSUCCESS)
      << right.error_message.toStdString();
  EXPECT_EQ(right.output.value_or(GFBuffer()).ConvertToQString(), "given");
}

TEST_F(OpenPgpApiTest, SignedAndEncryptedNamesItsSender) {
  auto call = Call("SIGN_AND_ENCRYPT");
  call.user_ids = {Address("ApiBob")};
  call.sign_key_id = ApiKeyId(*KeyOf(bob_));
  call.armor = true;
  call.input = GFBuffer(QString("from bob"));
  const auto sealed = Run(call);
  ASSERT_EQ(sealed.code, OpenPgpApiResultCode::kSUCCESS)
      << sealed.error_message.toStdString();

  auto open = Call("DECRYPT_VERIFY");
  open.input = sealed.output;
  open.has_output = true;
  open.sender_address = Address("ApiBob");
  const auto opened = Run(open);
  ASSERT_EQ(opened.code, OpenPgpApiResultCode::kSUCCESS)
      << opened.error_message.toStdString();
  ASSERT_TRUE(opened.signature.has_value());
  // One's own key: confirmed.
  EXPECT_EQ(opened.signature->result,
            OpenPgpApiSignature::kVALID_KEY_CONFIRMED);
  EXPECT_EQ(opened.signature->key_id, ApiKeyId(*KeyOf(bob_)));
  EXPECT_EQ(opened.signature->sender_status,
            OpenPgpApiSenderStatus::kUSER_ID_CONFIRMED);
  EXPECT_GT(opened.signature->time_ms, 0);

  open.sender_address = QStringLiteral("someone@else.invalid");
  EXPECT_EQ(Run(open).signature->sender_status,
            OpenPgpApiSenderStatus::kUSER_ID_MISSING);

  // Without a signing key it is refused.
  call.sign_key_id.reset();
  EXPECT_EQ(Run(call).code, OpenPgpApiResultCode::kERROR);
}

TEST_F(OpenPgpApiTest, DetachedSignatureCarriesItsMicalgAndVerifies) {
  auto call = Call("DETACHED_SIGN");
  call.sign_key_id = ApiKeyId(*KeyOf(bob_));
  call.armor = true;
  call.input = GFBuffer(QString("Content-Type: text/plain\r\n\r\nsigned\r\n"));
  const auto signed_ = Run(call);
  ASSERT_EQ(signed_.code, OpenPgpApiResultCode::kSUCCESS)
      << signed_.error_message.toStdString();
  ASSERT_TRUE(signed_.detached_signature.has_value());
  EXPECT_TRUE(signed_.detached_signature->ConvertToQByteArray().contains(
      "BEGIN PGP SIGNATURE"));
  EXPECT_TRUE(signed_.micalg.startsWith("pgp-sha"))
      << signed_.micalg.toStdString();
  EXPECT_FALSE(signed_.output.has_value());

  auto check = Call("DECRYPT_VERIFY");
  check.input = call.input;
  check.detached_signature = signed_.detached_signature;
  const auto good = Run(check);
  ASSERT_EQ(good.code, OpenPgpApiResultCode::kSUCCESS)
      << good.error_message.toStdString();
  EXPECT_EQ(good.decryption, OpenPgpApiDecryption::kNOT_ENCRYPTED);
  EXPECT_EQ(good.signature->result, OpenPgpApiSignature::kVALID_KEY_CONFIRMED);
  EXPECT_FALSE(good.output.has_value());

  check.input =
      GFBuffer(QString("Content-Type: text/plain\r\n\r\nchanged\r\n"));
  const auto bad = Run(check);
  ASSERT_EQ(bad.code, OpenPgpApiResultCode::kSUCCESS)
      << bad.error_message.toStdString();
  EXPECT_EQ(bad.signature->result, OpenPgpApiSignature::kINVALID_SIGNATURE);
}

TEST_F(OpenPgpApiTest, CleartextAndInlineSignedMessagesGiveTheirText) {
  auto call = Call("CLEARTEXT_SIGN");
  call.sign_key_id = ApiKeyId(*KeyOf(bob_));
  call.input = GFBuffer(QString("clear words"));
  const auto clear = Run(call);
  ASSERT_EQ(clear.code, OpenPgpApiResultCode::kSUCCESS)
      << clear.error_message.toStdString();
  ASSERT_TRUE(clear.output.has_value());
  EXPECT_TRUE(clear.output->ConvertToQByteArray().startsWith(
      "-----BEGIN PGP SIGNED MESSAGE-----"));

  auto [err, data] =
      MessageCryptoOperation::GetInstance(UsableDefaultChannelHandle())
          .SignSync({KeyOf(bob_)}, GFBuffer(QString("inline words")),
                    GpgSignMode::kNORMAL, true);
  ASSERT_TRUE(err.Ok());

  const QList<QPair<GFBuffer, QString>> messages = {
      {*clear.output, "clear words"},
      {ExtractParams<GFBuffer>(data, 1), "inline words"},
  };
  for (const auto& [message, text] : messages) {
    auto check = Call("DECRYPT_VERIFY");
    check.input = message;
    check.has_output = true;
    const auto reply = Run(check);
    ASSERT_EQ(reply.code, OpenPgpApiResultCode::kSUCCESS)
        << reply.error_message.toStdString();
    EXPECT_EQ(reply.decryption, OpenPgpApiDecryption::kNOT_ENCRYPTED);
    EXPECT_EQ(reply.signature->result,
              OpenPgpApiSignature::kVALID_KEY_CONFIRMED);
    EXPECT_EQ(reply.output.value_or(GFBuffer()).ConvertToQByteArray().trimmed(),
              text.toUtf8());
  }
}

TEST_F(OpenPgpApiTest, MissingAndAmbiguousRecipients) {
  auto call = Call("ENCRYPT");
  call.user_ids = {QStringLiteral("nobody@nowhere.invalid")};
  call.input = GFBuffer(QString("x"));
  call.opportunistic = true;
  EXPECT_EQ(Run(call).error, OpenPgpApiError::kOPPORTUNISTIC_MISSING_KEYS);
  call.opportunistic = false;
  const auto missing = Run(call);
  EXPECT_EQ(missing.code, OpenPgpApiResultCode::kERROR);
  EXPECT_TRUE(missing.error_message.contains("nobody@nowhere.invalid"));

  call.user_ids = {};
  EXPECT_EQ(Run(call).error, OpenPgpApiError::kNO_USER_IDS);

  // Two keys of one address: the person chooses, newest first.
  call.user_ids = {Address("ApiTwin")};
  const auto asked = Run(call);
  ASSERT_EQ(asked.interaction, OpenPgpApiInteraction::kCHOOSE_KEYS);
  ASSERT_EQ(asked.choice_ids.size(), 2);
  EXPECT_EQ(asked.choice_checked.count(true), 1);

  call.key_ids_selected = QList<qint64>{asked.choice_ids.at(1)};
  EXPECT_EQ(Run(call).code, OpenPgpApiResultCode::kSUCCESS);
}

TEST_F(OpenPgpApiTest, AutocryptStatusAndKeyIdsFromTheKeyring) {
  auto call = Call("QUERY_AUTOCRYPT_STATUS");
  call.user_ids = {Address("ApiBob")};
  auto reply = Run(call);
  ASSERT_EQ(reply.code, OpenPgpApiResultCode::kSUCCESS);
  EXPECT_EQ(reply.autocrypt_status, 2);
  EXPECT_TRUE(reply.keys_confirmed);

  call.user_ids.append(QStringLiteral("nobody@nowhere.invalid"));
  reply = Run(call);
  EXPECT_EQ(reply.autocrypt_status, 0);
  EXPECT_FALSE(reply.keys_confirmed);

  // A peer's key is never taken in.
  EXPECT_EQ(Run(Call("UPDATE_AUTOCRYPT_PEER")).code,
            OpenPgpApiResultCode::kSUCCESS);

  auto ids = Call("GET_KEY_IDS");
  ids.user_ids = {Address("ApiBob")};
  const auto found = Run(ids);
  ASSERT_EQ(found.code, OpenPgpApiResultCode::kSUCCESS);
  EXPECT_EQ(found.key_ids, QList<qint64>{ApiKeyId(*KeyOf(bob_))});
}

TEST_F(OpenPgpApiTest, AddressLookupForTheRecipientField) {
  auto call = Call("CHECK_PERMISSION");
  call.action = QLatin1String(kOpenPgpApiAddressLookup);
  call.user_ids = {Address("ApiBob"), QStringLiteral("nobody@nowhere.invalid")};
  auto reply = Run(call);
  ASSERT_EQ(reply.code, OpenPgpApiResultCode::kSUCCESS);
  ASSERT_EQ(reply.addresses.size(), 2);
  EXPECT_EQ(reply.addresses[0].address, Address("ApiBob"));
  EXPECT_EQ(reply.addresses[0].user_id.toStdString(),
            QString("ApiBob <" + Address("ApiBob") + ">").toStdString());
  EXPECT_EQ(reply.addresses[0].status, 2);  // a key of one's own
  EXPECT_TRUE(reply.addresses[1].user_id.isEmpty());
  EXPECT_EQ(reply.addresses[1].status, 0);

  // A pattern, as typed into the field: each address once, two keys or not.
  call.user_ids = {QStringLiteral("%apitw%")};
  reply = Run(call);
  ASSERT_EQ(reply.code, OpenPgpApiResultCode::kSUCCESS);
  ASSERT_EQ(reply.addresses.size(), 1);
  EXPECT_EQ(reply.addresses[0].address, Address("ApiTwin"));
  EXPECT_EQ(reply.addresses[0].status, 2);

  // Never asks anything: an application not allowed is refused, and so is
  // every one while the API is off.
  call.caller = QStringLiteral("com.example.other");
  reply = Run(call);
  EXPECT_EQ(reply.code, OpenPgpApiResultCode::kERROR);
  EXPECT_TRUE(reply.addresses.isEmpty());
  call.caller = kCaller;
  enabled_ = false;
  EXPECT_EQ(Run(call).code, OpenPgpApiResultCode::kERROR);
}

TEST_F(OpenPgpApiTest, GetKeyWritesThePublicKey) {
  auto call = Call("GET_KEY");
  call.key_id = ApiKeyId(*KeyOf(alice_));
  call.armor = true;
  call.has_output = true;
  const auto reply = Run(call);
  ASSERT_EQ(reply.code, OpenPgpApiResultCode::kSUCCESS)
      << reply.error_message.toStdString();
  const auto key = reply.output.value_or(GFBuffer()).ConvertToQByteArray();
  EXPECT_TRUE(key.contains("BEGIN PGP PUBLIC KEY BLOCK"));
  EXPECT_FALSE(key.contains("PRIVATE"));

  call.key_id = 0x1234;
  EXPECT_EQ(Run(call).code, OpenPgpApiResultCode::kERROR);
}

TEST_F(OpenPgpApiTest, UnlockingTypesThePassphraseOverTheApiActivity) {
  // The platform's dialog, played here; answered at once.
  QString held_fpr;
  RunOnMainThread([&held_fpr, this]() {
    GpgFrontend::Mobile::UnlockPlatform platform;
    platform.has_native_prompt = []() { return true; };
    platform.biometric_available = []() { return false; };
    platform.has_secret = [](const QString&) { return false; };
    platform.show_prompt = [](const SecretPromptSpec& spec,
                              SecretPromptCallback done) {
      EXPECT_FALSE(spec.title.isEmpty());
      EXPECT_FALSE(spec.key_name.isEmpty());
      EXPECT_FALSE(spec.key_id.isEmpty());
      // Who asks, and for what.
      EXPECT_TRUE(spec.purpose.contains(QStringLiteral("K-9 Mail")));
      done({GFBuffer(QString(kAlicePassphrase)), false});
    };
    GpgFrontend::Mobile::SetUnlockPlatformForTest(platform);

    bool unlocked = false;
    OpenPgpApiUnlock::Ask(
        UsableDefaultChannelHandle(), alice_,
        OpenPgpApiUnlock::Purpose(QStringLiteral("K-9 Mail"),
                                  QStringLiteral("org.openintents.openpgp."
                                                 "action.DECRYPT_VERIFY")),
        handler_->Passphrases(), [this]() { return now_; },
        [&unlocked](bool ok) { unlocked = ok; });
    EXPECT_TRUE(unlocked);
    GpgFrontend::Mobile::SetUnlockPlatformForTest(std::nullopt);
  });
  EXPECT_TRUE(handler_->Passphrases().Find(alice_, now_).has_value());
}

TEST_F(OpenPgpApiTest, TheBiometricCheckSaysWhoAsksAndWhatFor) {
  // The platform's sensor sheet, played here; it opens at once.
  RunOnMainThread([this]() {
    GpgFrontend::Mobile::UnlockPlatform platform;
    platform.has_native_prompt = []() { return true; };
    platform.biometric_available = []() { return true; };
    platform.has_secret = [](const QString&) { return true; };
    platform.show_prompt = [](const SecretPromptSpec&, SecretPromptCallback) {
      ADD_FAILURE() << "typed, though the sensor could open it";
    };
    platform.open = [](const QString&, const BiometricTexts& texts,
                       BiometricCallback done) {
      EXPECT_TRUE(texts.title.contains(QStringLiteral("K-9 Mail")));
      EXPECT_TRUE(texts.title.contains(QStringLiteral("sign")));
      EXPECT_FALSE(texts.subtitle.isEmpty());
      done({BiometricStatus::kOK, GFBuffer(QString(kAlicePassphrase))});
    };
    GpgFrontend::Mobile::SetUnlockPlatformForTest(platform);

    bool unlocked = false;
    OpenPgpApiUnlock::Ask(
        UsableDefaultChannelHandle(), alice_,
        OpenPgpApiUnlock::Purpose(QStringLiteral("K-9 Mail"),
                                  QStringLiteral("org.openintents.openpgp."
                                                 "action.DETACHED_SIGN")),
        handler_->Passphrases(), [this]() { return now_; },
        [&unlocked](bool ok) { unlocked = ok; });
    EXPECT_TRUE(unlocked);
    GpgFrontend::Mobile::SetUnlockPlatformForTest(std::nullopt);
  });
  EXPECT_TRUE(handler_->Passphrases().Find(alice_, now_).has_value());
}

// A saved passphrase the engine turned down is forgotten, as the passphrase
// sheet forgets one: the next call types it and says why, and once that has
// expired the sensor is not asked for the old one again.
TEST_F(OpenPgpApiTest, ASavedPassphraseThatNoLongerWorksIsForgotten) {
  RunOnMainThread([this]() {
    bool saved = true;
    QStringList asked;
    GpgFrontend::Mobile::UnlockPlatform platform;
    platform.has_native_prompt = []() { return true; };
    platform.biometric_available = []() { return true; };
    platform.has_secret = [&saved](const QString&) { return saved; };
    platform.forget_secret = [&saved](const QString&) { saved = false; };
    platform.open = [&asked](const QString&, const BiometricTexts&,
                             BiometricCallback done) {
      asked << QStringLiteral("sensor");
      // Changed on the desktop since it was saved.
      done({BiometricStatus::kOK, GFBuffer(QStringLiteral("the old one"))});
    };
    platform.show_prompt = [&asked](const SecretPromptSpec& spec,
                                    SecretPromptCallback done) {
      asked << QStringLiteral("typed:") + spec.error;
      done({GFBuffer(QString(kAlicePassphrase)), false});
    };
    GpgFrontend::Mobile::SetUnlockPlatformForTest(platform);
    const auto ask = [this]() {
      bool unlocked = false;
      OpenPgpApiUnlock::Ask(
          UsableDefaultChannelHandle(), alice_,
          OpenPgpApiUnlock::Purpose(QStringLiteral("K-9 Mail"),
                                    Action("DECRYPT_VERIFY")),
          handler_->Passphrases(), [this]() { return now_; },
          [&unlocked](bool ok) { unlocked = ok; });
      return unlocked;
    };

    EXPECT_TRUE(ask());
    // The call it unlocked failed on it (CallPassphrases::Rejected).
    handler_->Passphrases().MarkWrong(alice_);
    EXPECT_TRUE(ask());
    EXPECT_FALSE(saved);
    // The typed one expires; the next call types it again.
    now_ += ApiPassphrases::kLifeMs + 1;
    EXPECT_TRUE(ask());
    ASSERT_EQ(asked.size(), 3);
    EXPECT_EQ(asked.at(0), "sensor");
    EXPECT_TRUE(asked.at(1).contains("no longer works"))
        << asked.at(1).toStdString();
    EXPECT_EQ(asked.at(2), "typed:");
    GpgFrontend::Mobile::SetUnlockPlatformForTest(std::nullopt);
  });
}

// ------------------------------------------------------------ passphrases

TEST(OpenPgpApiPassphrasesTest, AnExpiredHoldIsLetGoWithoutBeingAskedFor) {
  ApiPassphrases held;
  const auto a = QStringLiteral("AAAA");
  const auto b = QStringLiteral("BBBB");
  held.Hold(a, GFBuffer(QStringLiteral("a")), 0);
  held.Hold(b, GFBuffer(QStringLiteral("b")), ApiPassphrases::kLifeMs / 2);
  EXPECT_EQ(held.Count(), 2);

  // Only the expired one goes; the other is still found.
  held.DropExpired(ApiPassphrases::kLifeMs);
  EXPECT_EQ(held.Count(), 1);
  EXPECT_TRUE(held.Find(b, ApiPassphrases::kLifeMs).has_value());

  // Holding another for a different key lets go of the expired ones too.
  held.Hold(a, GFBuffer(QStringLiteral("a")), ApiPassphrases::kLifeMs * 2);
  EXPECT_EQ(held.Count(), 1);
  EXPECT_FALSE(held.Find(b, ApiPassphrases::kLifeMs * 2).has_value());
}

TEST(OpenPgpApiPassphrasesTest, ForgettingThePassphrasesForgetsTheHolds) {
  ApiPassphrases held;
  held.Hold(QStringLiteral("AAAA"), GFBuffer(QStringLiteral("a")), 0);
  const auto name = QStringLiteral("test-openpgp-api");
  SetPassphraseHolder(name, [&held]() { held.Clear(); });
  ForgetCachedPassphrases();
  SetPassphraseHolder(name, {});
  EXPECT_EQ(held.Count(), 0);
}

// ----------------------------------------------------------------- helpers

TEST(OpenPgpApiUnlockTest, ThePromptSaysWhoAsksAndWhatFor) {
  const auto purpose = [](const char* caller, const char* verb) {
    return OpenPgpApiUnlock::Purpose(
        QString::fromLatin1(caller),
        QStringLiteral("org.openintents.openpgp.action.") +
            QString::fromLatin1(verb));
  };
  const auto decrypt = purpose("K-9 Mail", "DECRYPT_VERIFY");
  const auto sign = purpose("K-9 Mail", "DETACHED_SIGN");
  EXPECT_TRUE(decrypt.contains(QStringLiteral("K-9 Mail")));
  EXPECT_TRUE(decrypt.contains(QStringLiteral("decrypt")));
  EXPECT_TRUE(sign.contains(QStringLiteral("sign")));
  EXPECT_EQ(purpose("K-9 Mail", "SIGN_AND_ENCRYPT"), sign);
  EXPECT_EQ(purpose("K-9 Mail", "CLEARTEXT_SIGN"), sign);
  // An action not known here, and no name: still said, never empty.
  EXPECT_FALSE(purpose("", "GET_KEY").isEmpty());
  EXPECT_NE(purpose("", "GET_KEY"), purpose("K-9 Mail", "GET_KEY"));
}

TEST(OpenPgpApiKeysTest, AddressesAndKeyIds) {
  EXPECT_EQ(AddressOf("Alice <Alice@Example.org>"), "alice@example.org");
  EXPECT_EQ(AddressOf(" bob@example.org "), "bob@example.org");
  EXPECT_EQ(AddressOf("No Address"), QString());

  const auto v4 = QStringLiteral("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  EXPECT_EQ(KeyIdOfFingerprint(v4), "BDB8BB6BDDFA8497");
  const auto v6 = QStringLiteral(
      "CB186C4F0609A697E4D52DFA6C722B0C1F1E27C18A56708F6525EC27BAD9ACC9");
  EXPECT_EQ(KeyIdOfFingerprint(v6), "CB186C4F0609A697");
  EXPECT_EQ(KeyIdOfFingerprint("bdb8bb6bddfa8497"), "BDB8BB6BDDFA8497");
  EXPECT_EQ(KeyIdOfFingerprint("not hex"), QString());
  // The API's longs are signed: a high bit set is a negative id.
  EXPECT_LT(GpgFrontend::Mobile::ApiKeyIdOf("BDB8BB6BDDFA8497"), 0);
}

// A mail application is told what the phone's result sheet says: a
// signature the analysis rejects is invalid, one whose key may be any of
// several key pairs' is never confirmed, not even for one's own key.
TEST(OpenPgpApiSignatureTest, AGoodSignatureIsGradedAsTheResultSheetGradesIt) {
  using GpgFrontend::Mobile::GoodSignatureResult;
  const auto read = [](GpgSigValidity validity, bool trust_model,
                       bool rejected = false) {
    GpgVerifySigInfo info;
    info.validity = validity;
    info.trustModel = trust_model;
    info.rejected = rejected;
    return info;
  };
  // rPGP: no trust model, so only one's own key is confirmed.
  EXPECT_EQ(
      GoodSignatureResult(read(GpgSigValidity::kFULLY_VALID, false), true),
      OpenPgpApiSignature::kVALID_KEY_CONFIRMED);
  EXPECT_EQ(
      GoodSignatureResult(read(GpgSigValidity::kFULLY_VALID, false), false),
      OpenPgpApiSignature::kVALID_KEY_UNCONFIRMED);
  // GnuPG vouches for a fully valid key; not for one not fully trusted.
  EXPECT_EQ(
      GoodSignatureResult(read(GpgSigValidity::kFULLY_VALID, true), false),
      OpenPgpApiSignature::kVALID_KEY_CONFIRMED);
  EXPECT_EQ(GoodSignatureResult(
                read(GpgSigValidity::kVALID_NOT_FULLY_TRUSTED, true), false),
            OpenPgpApiSignature::kVALID_KEY_UNCONFIRMED);
  EXPECT_EQ(GoodSignatureResult(
                read(GpgSigValidity::kVALID_NOT_FULLY_TRUSTED, true), true),
            OpenPgpApiSignature::kVALID_KEY_CONFIRMED);
  // A signing key several key pairs carry: valid, never confirmed.
  EXPECT_EQ(GoodSignatureResult(read(GpgSigValidity::kVALID_WITH_ISSUES, false),
                                true),
            OpenPgpApiSignature::kVALID_KEY_UNCONFIRMED);
  // A key GnuPG rates never valid: the sheet calls it bad, so is it here.
  EXPECT_EQ(GoodSignatureResult(
                read(GpgSigValidity::kVALID_WITH_ISSUES, true, true), true),
            OpenPgpApiSignature::kINVALID_SIGNATURE);
}

TEST(OpenPgpApiAppsTest, AllowedByPackageAndCertificate) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  QSettings settings(dir.filePath("settings.ini"), QSettings::IniFormat);
  using GpgFrontend::Mobile::AllowApiApp;
  using GpgFrontend::Mobile::CheckApiApp;
  using GpgFrontend::Mobile::ForgetApiApp;
  using GpgFrontend::Mobile::ReadApiApps;

  EXPECT_EQ(CheckApiApp(settings, kCaller, "ab12"), ApiAppStatus::kUNKNOWN);
  const auto now = QDateTime::currentDateTimeUtc();
  AllowApiApp(settings, kCaller, "ab12", "Mail", now);
  EXPECT_EQ(CheckApiApp(settings, kCaller, "AB12"), ApiAppStatus::kALLOWED);
  EXPECT_EQ(CheckApiApp(settings, kCaller, "CD34"), ApiAppStatus::kREPLACED);

  // Allowed again as the new one: in place of the old.
  AllowApiApp(settings, kCaller, "CD34", "Mail", now);
  ASSERT_EQ(ReadApiApps(settings).size(), 1);
  EXPECT_EQ(CheckApiApp(settings, kCaller, "CD34"), ApiAppStatus::kALLOWED);

  ForgetApiApp(settings, kCaller);
  EXPECT_TRUE(ReadApiApps(settings).isEmpty());
  EXPECT_EQ(CheckApiApp(settings, kCaller, "CD34"), ApiAppStatus::kUNKNOWN);
}

TEST(OpenPgpApiAppsTest, TheSettingsPageShowsAndTakesThemBack) {
  RunOnMainThread([]() {
    using GpgFrontend::Mobile::AllowApiApp;
    using GpgFrontend::Mobile::OtherAppsController;
    OtherAppsController page;
    OtherAppsController other;
    QSignalSpy heard(&other, &OtherAppsController::SignalChanged);

    {
      auto settings = GetSettings();
      AllowApiApp(settings, "com.example.listed", "EF56", "Listed",
                  QDateTime::currentDateTimeUtc());
    }
    OtherAppsController::NotifyChanged();
    EXPECT_GE(heard.count(), 1);
    const auto apps = page.Apps();
    const auto it = std::find_if(apps.begin(), apps.end(), [](const auto& a) {
      return a.toMap().value("package") == "com.example.listed";
    });
    ASSERT_NE(it, apps.end());
    EXPECT_EQ(it->toMap().value("label"), "Listed");
    EXPECT_FALSE(it->toMap().value("allowed").toString().isEmpty());

    page.remove("com.example.listed");
    for (const auto& app : other.Apps()) {
      EXPECT_NE(app.toMap().value("package"), "com.example.listed");
    }

    ASSERT_TRUE(page.Enabled());
    heard.clear();
    page.SetEnabled(false);
    EXPECT_FALSE(SettingItems::kOpenPgpApi.Read(GetSettings()));
    EXPECT_FALSE(other.Enabled());
    EXPECT_EQ(heard.count(), 1);
    page.SetEnabled(true);
    EXPECT_TRUE(other.Enabled());
  });
}

// The mail application waits for an answer, and nobody is asked to fetch a
// card for it: a key that only signs with one is not offered to sign.
TEST_F(OpenPgpApiTest, AKeyOnASmartCardIsNotOfferedToSign) {
  constexpr auto kHolder = "50407FC934913D5A7AF50CED177B9C8327AF33E3";
  constexpr auto kHolderSubkey = "C6352DDEEED77B24BEF95D09FC32FBE0C4209257";
  constexpr auto kHolderKey = R"(-----BEGIN PGP PUBLIC KEY BLOCK-----

mDMEay/CYRYJKwYBBAHaRw8BAQdA0GQ4SKlp0Le5DqfKpdYj6BvmbSnS9mR/96YP
YkJ8PSq0H0NhcmQgSG9sZGVyIDxjYXJkQGV4YW1wbGUudGVzdD6IkAQTFgoAOBYh
BFBAf8k0kT1aevUM7Rd7nIMnrzPjBQJrL8JhAhsDBQsJCAcCBhUKCQgLAgQWAgMB
Ah4BAheAAAoJEBd7nIMnrzPjLMEBALZGQjl6cAo7WuXWdrDhCtnaOff7xBNpro+g
uYGsmgMNAP48xIBxbR+WVN1JQS3czpC54rwvp0ZI00HCXD20U3awCLg4BGsvwmES
CisGAQQBl1UBBQEBB0AyMS7E1xClMki3qbExiW0mcIqNM87LVgOvs+11x3wqawMB
CAeIeAQYFgoAIBYhBFBAf8k0kT1aevUM7Rd7nIMnrzPjBQJrL8JhAhsMAAoJEBd7
nIMnrzPjxTQA/j7vfeic+8WG6Wrihfup9kc+KaxunXo/+3aWyg61JdumAP4lGLsm
w4ukAyJCX2HBoAVJlxlB7nQFOjzzDpvu9RytBQ==
=FBxN
-----END PGP PUBLIC KEY BLOCK-----
)";
  const auto channel = UsableDefaultChannelHandle();
  ASSERT_NE(KeyImportExportOperation::GetInstance(channel).ImportKey(
                GFBuffer(kHolderKey)),
            nullptr);

  GpgOpenPGPCard card;
  card.serial_number = QStringLiteral("D2760001240103040006123456780000");
  card.card_keys_info[1].fingerprint = kHolder;
  card.card_keys_info[2].fingerprint = kHolderSubkey;
  const auto [err, linked] =
      SmartCardOperation::GetInstance(channel).Link(card, KeyOf(kHolder));
  EXPECT_TRUE(err.Ok());
  EXPECT_EQ(linked.linked, 2);

  const auto key = KeyOf(kHolder);
  ASSERT_NE(key, nullptr);
  EXPECT_TRUE(key->IsPrivateKey());
  EXPECT_TRUE(CanEncryptTo(*key));
  EXPECT_FALSE(CanSignWith(*key));
  EXPECT_TRUE(CanSignWith(*KeyOf(bob_)));

  KeyManagementOperation::GetInstance(channel).DeleteKeys({key});
}

}  // namespace GpgFrontend::Test::Mobile
