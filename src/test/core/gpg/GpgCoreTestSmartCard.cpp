/*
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

#include <QScopeGuard>

#include "GpgCoreTest.h"
#include "GpgFrontendTest.h"
#include "SmartCardEngineScope.h"
#include "core/function/gpg/GpgAgentProcess.h"
#include "core/function/gpg/GpgAssuanHelper.h"
#include "core/function/gpg/MessageCryptoOperation.h"
#include "core/function/openpgp/ChannelHandle.h"
#include "core/function/openpgp/FileCryptoOperation.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/KeyImportExportOperation.h"
#include "core/function/openpgp/KeyManagementOperation.h"
#include "core/function/openpgp/MessageCryptoOperation.h"
#include "core/function/openpgp/OpenPGPContext.h"
#include "core/model/DataObject.h"
#include "core/model/GpgKey.h"
#include "core/model/GpgSubKey.h"
#include "core/utils/IOUtils.h"

// What GnuPG may do with smart cards while the user leaves them to the rPGP
// engine. Using a card with GnuPG needs a real one, so that is not tested here.

namespace GpgFrontend::Test {

namespace {

constexpr auto kHolder = "50407FC934913D5A7AF50CED177B9C8327AF33E3";

/// An Ed25519 key with an encryption subkey, made for this test. Its secrets
/// are gone: all there is of them is GnuPG's note of the card, below.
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

/// A message only that card opens.
constexpr auto kHolderMessage = R"(-----BEGIN PGP MESSAGE-----

hF4D/DL74MQgklcSAQdAmcFIuU7/a0DZgfOaTmgdSG3hlqmCn8j7x7lP/0nDVXMw
4tSJYmwDnmgqzi1xdsry57RQsoXfhOmimpCCQq9bAEWS3NSVgV7KBW42bVqCx4VH
0kYB74ckbfHVF1xdCj46jkxBFZLOuon+JfST7qvsKjL701UcI0qSsYIQfM69x42C
wDEseZmLpmaukFx4fb5WQyQRrNE98Taj
=qURq
-----END PGP MESSAGE-----
)";

/// The same, without a word about whose it is.
constexpr auto kHiddenMessage = R"(-----BEGIN PGP MESSAGE-----

hF4DAAAAAAAAAAASAQdAr7TBKnZwVYh8FhXkZX51j0EvEyPNxLcu8zqdC5aoYDgw
qL95rrSQFTSyOpThCxCg1KE/PI6dEQc5XIKwmpx4dTK5q2vWdKA00oJfutqgMJ9v
0kABjAm1WHf2cPeUbjP/umcPwFSXTGGgXuUd4v8ntwUlp9D8zW9Y8iN8+ucxVq3/
wAxbSZDDLBbJc5EEvOg2sVl1
=lCSX
-----END PGP MESSAGE-----
)";

/// What GnuPG keeps for the two parts on the card, by keygrip.
constexpr std::array<std::pair<const char*, const char*>, 2> kCardStubs = {{
    {"0F591C349152FB763F372B68B447DCF0FA7B8F66.key",
     R"(Key: (shadowed-private-key (ecc (curve Curve25519)(flags djb-tweak)(q #4032312EC4D710A53248B7A9B131896D26708A8D33CECB5603AFB3ED75C77C2A6B#)(shadowed t1-v1 (#D2760001240103040006123456780000# OPENPGP.2))))
)"},
    {"AC49CE662993F2A7CAE942B832F2223C19F72534.key",
     R"(Key: (shadowed-private-key (ecc (curve Ed25519)(flags eddsa)(q #40D0643848A969D0B7B90EA7CAA5D623E81BE66D29D2F6647FF7A60F62427C3D2A#)(shadowed t1-v1 (#D2760001240103040006123456780000# OPENPGP.1))))
)"},
}};

/// Puts the card holder's key into the test's GnuPG home, and takes it out.
class CardHolder {
 public:
  CardHolder() {
    const QDir home(
        OpenPGPContext::GetInstance(kGpgChannelForUnitTest).EngineHomePath());
    for (const auto& [name, stub] : kCardStubs) {
      const auto path = home.filePath(u"private-keys-v1.d/"_s + name);
      EXPECT_TRUE(WriteFile(path, stub));
      stubs_.append(path);
    }
    EXPECT_NE(KeyImportExportOperation::GetInstance(kGpgChannelForUnitTest)
                  .ImportKey(GFBuffer(kHolderKey)),
              nullptr);
    GpgKeyRepository::GetInstance(kGpgChannelForUnitTest).FlushKeyCache();
  }

  ~CardHolder() {
    for (const auto& path : stubs_) QFile::remove(path);
    KeyManagementOperation::GetInstance(kGpgChannelForUnitTest)
        .DeleteKeys({Key()});
    GpgKeyRepository::GetInstance(kGpgChannelForUnitTest).FlushKeyCache();
  }

  CardHolder(const CardHolder&) = delete;
  auto operator=(const CardHolder&) -> CardHolder& = delete;
  CardHolder(CardHolder&&) = delete;
  auto operator=(CardHolder&&) -> CardHolder& = delete;

  [[nodiscard]] static auto Key() -> GpgKeyPtr {
    return GpgKeyRepository::GetInstance(kGpgChannelForUnitTest)
        .GetPubkeyPtr(kHolder);
  }

 private:
  QStringList stubs_;
};

auto AgentPid() -> QString {
  auto& helper = GpgAssuanHelper::GetInstance(kGpgChannelForUnitTest);
  const auto [err, lines] =
      helper.SendDataCommand(GpgComponentType::kGPG_AGENT, u"GETINFO pid"_s);
  EXPECT_EQ(err, GPG_ERR_NO_ERROR);
  return lines.join(QString());
}

using OpResult = std::tuple<GFError, DataObjectPtr>;

auto Refused(const OpResult& result) -> bool {
  return std::get<0>(result).code == GFErrorCode::kCARD_DISABLED;
}

auto Succeeded(const OpResult& result) -> bool {
  return std::get<0>(result).Ok();
}

}  // namespace

TEST_F(GpgCoreTest, SmartCardsBelongToTheAgentOfTheDefaultDatabase) {
  if (!CanChooseSmartCardEngine()) GTEST_SKIP() << "only one engine here";

  const GpgAgentProcess of_default(DefaultChannelHandle(), {}, {});
  const GpgAgentProcess of_other(DefaultChannelHandle() + 1, {}, {});
  GpgAgentProcess told(DefaultChannelHandle() + 1, {}, {});
  told.SetSmartCards(true);
  {
    const SmartCardEngineScope engine(OpenPGPEngine::kGNUPG);
    EXPECT_TRUE(of_default.TalksToSmartCards());
    EXPECT_FALSE(of_other.TalksToSmartCards());
    EXPECT_TRUE(told.TalksToSmartCards());
  }
  const SmartCardEngineScope engine(OpenPGPEngine::kRPGP);
  EXPECT_FALSE(of_default.TalksToSmartCards());
  EXPECT_FALSE(of_other.TalksToSmartCards());
  EXPECT_FALSE(told.TalksToSmartCards());
}

// An agent does for its life what it was started with, so a change needs
// another one. Nothing else does.
TEST_F(GpgCoreTest, SmartCardsChangeHandsWithANewAgent) {
  if (!CanChooseSmartCardEngine()) GTEST_SKIP() << "only one engine here";

  const SmartCardEngineScope engine(OpenPGPEngine::kGNUPG);
  ASSERT_TRUE(ApplySmartCardEngine());
  const auto first = AgentPid();
  ASSERT_FALSE(first.isEmpty());
  ASSERT_TRUE(ApplySmartCardEngine());
  EXPECT_EQ(AgentPid(), first);

  SetSmartCardEngine(OpenPGPEngine::kRPGP);
  ASSERT_TRUE(ApplySmartCardEngine());
  const auto second = AgentPid();
  EXPECT_FALSE(second.isEmpty());
  EXPECT_NE(second, first);

  SetSmartCardEngine(OpenPGPEngine::kGNUPG);
  ASSERT_TRUE(ApplySmartCardEngine());
  EXPECT_NE(AgentPid(), second);
}

// gpg would ask for the card to be inserted, and wait for one it never sees.
TEST_F(GpgCoreTest, ACardKeyIsRefusedWhileCardsAreTheOtherEngines) {
  if (!CanChooseSmartCardEngine()) GTEST_SKIP() << "only one engine here";

  const SmartCardEngineScope engine(OpenPGPEngine::kRPGP);
  const CardHolder holder;
  const auto key = CardHolder::Key();
  ASSERT_NE(key, nullptr);
  ASSERT_TRUE(key->IsPrivateKey());
  for (const auto& part : key->SubKeys()) ASSERT_TRUE(part.IsCardKey());

  auto& messages = MessageCryptoOperation::GetInstance(kGpgChannelForUnitTest);
  const GFBuffer text(u"hello"_s);
  const GFBuffer message(kHolderMessage);
  EXPECT_TRUE(
      Refused(messages.SignSync({key}, text, GpgSignMode::kDETACH, true)));
  EXPECT_TRUE(Refused(messages.EncryptSignSync({key}, {key}, text, true)));
  EXPECT_TRUE(Refused(messages.DecryptSync(message)));
  EXPECT_TRUE(Refused(messages.DecryptVerifySync(message)));

  // Longer than what is read to find the recipients.
  auto& files = FileCryptoOperation::GetInstance(kGpgChannelForUnitTest);
  const auto plain = GetTempFilePath();
  ASSERT_TRUE(WriteFile(plain, GenerateRandomString(200 * 1024).toUtf8()));
  EXPECT_TRUE(
      Refused(files.SignFileSync({key}, plain, true, GetTempFilePath())));
  for (const bool ascii : {true, false}) {
    const auto locked = GetTempFilePath();
    ASSERT_TRUE(Succeeded(files.EncryptFileSync({key}, plain, ascii, locked)));
    EXPECT_TRUE(Refused(files.DecryptFileSync(locked, GetTempFilePath())))
        << "armored: " << ascii;
    EXPECT_TRUE(Refused(files.DecryptVerifyFileSync(locked, GetTempFilePath())))
        << "armored: " << ascii;
  }
}

// gpg tries every secret key on a message that names nobody. It is refused only
// where all of them are on cards.
TEST_F(GpgCoreTest, AHiddenRecipientIsRefusedOnlyIfAllKeysAreOnCards) {
  if (!CanChooseSmartCardEngine()) GTEST_SKIP() << "only one engine here";

  const SmartCardEngineScope engine(OpenPGPEngine::kRPGP);
  const CardHolder holder;
  auto& ctx = OpenPGPContext::GetInstance(kGpgChannelForUnitTest);
  // The test's own keys may open it, for all that is known.
  EXPECT_EQ(RefuseCardRecipientsGnuPG(ctx, GFBuffer(kHiddenMessage)),
            GPG_ERR_NO_ERROR);

  GpgAbstractKeyPtrList others;
  for (const auto& key :
       GpgKeyRepository::GetInstance(kGpgChannelForUnitTest).Fetch()) {
    if (key->IsPrivateKey() && key->Fingerprint() != kHolder) {
      others.append(key);
    }
  }
  auto& transfer =
      KeyImportExportOperation::GetInstance(kGpgChannelForUnitTest);
  QList<GFBuffer> kept;
  for (const auto& key : others) {
    const auto [err, block] = transfer.ExportKey(key, true, true, false);
    ASSERT_TRUE(err.Ok());
    kept.append(block);
  }
  const auto put_back = qScopeGuard([&]() {
    for (const auto& block : kept) transfer.ImportKey(block);
    GpgKeyRepository::GetInstance(kGpgChannelForUnitTest).FlushKeyCache();
  });
  ASSERT_TRUE(KeyManagementOperation::GetInstance(kGpgChannelForUnitTest)
                  .DeleteKeys(others));
  GpgKeyRepository::GetInstance(kGpgChannelForUnitTest).FlushKeyCache();
  EXPECT_TRUE(
      Refused(MessageCryptoOperation::GetInstance(kGpgChannelForUnitTest)
                  .DecryptSync(GFBuffer(kHiddenMessage))));
}

// A password opens it as well, and only gpg can ask for that.
TEST_F(GpgCoreTest, AMessageWithAPasswordIsNotRefusedForItsCard) {
  if (!CanChooseSmartCardEngine()) GTEST_SKIP() << "only one engine here";

  const SmartCardEngineScope engine(OpenPGPEngine::kRPGP);
  const CardHolder holder;
  auto& ctx = OpenPGPContext::GetInstance(kGpgChannelForUnitTest);

  QByteArray for_card;
  for (const auto& line : QByteArray(kHolderMessage).split('\n')) {
    if (!line.isEmpty() && line[0] != '-' && line[0] != '=') for_card += line;
  }
  for_card = QByteArray::fromBase64(for_card);
  // A version 4 SKESK packet: AES-256, and an iterated and salted SHA-256.
  const auto for_password = QByteArray::fromHex(
      "8c0d04090308"
      "0102030405060708"
      "ff");
  EXPECT_EQ(RefuseCardRecipientsGnuPG(ctx, GFBuffer(for_card)),
            GPG_ERR_NO_SCDAEMON);
  EXPECT_EQ(RefuseCardRecipientsGnuPG(ctx, GFBuffer(for_password + for_card)),
            GPG_ERR_NO_ERROR);
}

// The same where a card would certify.
TEST_F(GpgCoreTest, ACardCertifiesNothingWhileCardsAreTheOtherEngines) {
  if (!CanChooseSmartCardEngine()) GTEST_SKIP() << "only one engine here";

  const SmartCardEngineScope engine(OpenPGPEngine::kRPGP);
  const CardHolder holder;
  const auto key = CardHolder::Key();
  ASSERT_NE(key, nullptr);
  const auto other =
      GpgKeyRepository::GetInstance(kGpgChannelForUnitTest)
          .GetPubkeyPtr(u"467F14220CE8DCF780CF4BAD8465C55B25C9B7D1"_s);
  ASSERT_NE(other, nullptr);

  auto& keys = KeyManagementOperation::GetInstance(kGpgChannelForUnitTest);
  const auto uid = other->UIDs().front().GetUID();
  EXPECT_TRUE(Refused(keys.SignKeySync(other, {key}, uid, std::nullopt)));
  EXPECT_TRUE(
      Refused(keys.RevKeySignatureSync(other, {{key->Fingerprint(), uid}})));
}

// Only what needs a card is refused, and a file whose recipients were looked
// up is then decrypted from its start.
TEST_F(GpgCoreTest, OtherKeysWorkWhileCardsAreTheOtherEngines) {
  if (!CanChooseSmartCardEngine()) GTEST_SKIP() << "only one engine here";

  const SmartCardEngineScope engine(OpenPGPEngine::kRPGP);
  const auto key =
      GpgKeyRepository::GetInstance(kGpgChannelForUnitTest)
          .GetPubkeyPtr(u"467F14220CE8DCF780CF4BAD8465C55B25C9B7D1"_s);
  ASSERT_NE(key, nullptr);

  auto& messages = MessageCryptoOperation::GetInstance(kGpgChannelForUnitTest);
  const GFBuffer text(u"hello"_s);
  EXPECT_TRUE(
      Succeeded(messages.SignSync({key}, text, GpgSignMode::kDETACH, true)));
  const auto encrypted = messages.EncryptSync({key}, text, true);
  ASSERT_TRUE(Succeeded(encrypted));
  EXPECT_TRUE(Succeeded(messages.DecryptSync(
      ExtractParams<GFBuffer>(std::get<1>(encrypted), 1))));

  auto& files = FileCryptoOperation::GetInstance(kGpgChannelForUnitTest);
  const auto plain = GetTempFilePath();
  const auto locked = GetTempFilePath();
  const auto opened = GetTempFilePath();
  const auto bytes = GenerateRandomString(200 * 1024).toUtf8();
  ASSERT_TRUE(WriteFile(plain, bytes));
  ASSERT_TRUE(Succeeded(files.EncryptFileSync({key}, plain, false, locked)));
  EXPECT_TRUE(Succeeded(files.DecryptFileSync(locked, opened)));
  QByteArray result;
  EXPECT_TRUE(ReadFile(opened, result));
  EXPECT_EQ(result, bytes);
}

}  // namespace GpgFrontend::Test
