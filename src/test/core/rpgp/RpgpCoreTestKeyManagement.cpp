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

#include <QScopeGuard>
#include <atomic>
#include <chrono>
#include <thread>

#include "RpgpCoreTest.h"
#include "core/function/SecureMemoryAllocator.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/KeyGenerationOperation.h"
#include "core/function/openpgp/KeyImportExportOperation.h"
#include "core/function/openpgp/KeyManagementOperation.h"
#include "core/function/openpgp/MessageCryptoOperation.h"
#include "core/function/rpgp/KeyManagement.h"
#include "core/function/rpgp/KeyStorage.h"
#include "core/function/rpgp/PasswordFetcher.h"
#include "core/function/rpgp/RpgpContext.h"
#include "core/model/GpgEncryptResult.h"
#include "core/model/GpgGenerateKeyResult.h"
#include "core/model/GpgKey.h"
#include "core/model/GpgKeyGenerateInfo.h"
#include "core/model/GpgKeySignature.h"
#include "core/model/GpgSubKey.h"
#include "core/model/GpgVerifyResult.h"
#include "core/utils/GpgUtils.h"

static const char* test_private_key_data = R"(
-----BEGIN PGP PRIVATE KEY BLOCK-----

xXcEaj7/Ixtw0qN+5MU1s1AT3HDU+vP59qvJUM8Jj8/P+pjWiroNLv4JAwiHqf8U
jWKFc+DV5TPb9X4nfplg1oaCyYfR2RwwxtZc8MdyfkOHTKCOYc0RuybtlkGUXPwZ
55uvq3M/eUFZWqNmMiZzqGJTlj9r/0Ea9c0bdGVzdDEodGVzdCk8dGVzdEBia3R1
cy5jb20+woIEExsIAC4FAmo+/yMWIQQFwGOJ9A1PbV5jbWSS/aV+HbQu2QIbIwIe
AQELARUBFgEnAhkBAAoJEJL9pX4dtC7ZK1NAJKzSJbn5THOcAZwKCEwXm7eAeKjZ
F5IDatBOCV4Q9YjQ+kQ7aey+1AsSFfGO0XJidaclMMM7Bp0gPc4hbl0Fx4sEaj7/
IxIKKwYBBAGXVQEFAQEHQOcvbbuSlvPDNslNP+cOKyXjDpe9dwQ2qg6rIg7kQ3Md
AwEIB/4JAwjv+r8NTKcT5eBjHB7w7HkXJRIZVmqqB0iD3VF4GtTI7taf1qzCOpaL
Y1rgaQ6Pohh4s6VbO0qsarc0OA8iQZKqqD8ZB9aHkzlUCXU76kqCwnQEGBsIACAF
Amo+/yMCGwwWIQQFwGOJ9A1PbV5jbWSS/aV+HbQu2QAKCRCS/aV+HbQu2dj6Rl+F
AJLHVzrwZyfUbvA2C/nNk+bX9fAC7VcHsiPgIY3xA6HwlwYX2ANOoifRsakDy66o
iB2D3/qQT0Ehl8eBCMfBKARqPv89EQQA54KlfgiyNPbU10hLIMgg6qHXqkSN6Z+f
/QyLsNnoySeuXP65Bz0pZkRPJ9UM7rY/1wvEDk7rMB39RWgaYHTGiS6H90Yq/Kl8
B8Iyppp8qLaB/5IOqmEvo7lhQDHoZ1hoFUdoPuPLUZw4lmSQSd0femAQ44dlNTBX
GZMIbh72qR8AoMM/Ui4JAwY+y787ao6v1oAz2kZJA/YznHgLM/RlIqlFsVqTSl4Q
lPHqTLcEhvEvM2p/luYOjQdlS7ZuM6BHlTWY0ErT/CqsYboqI3IsE/hgbYQbBtMR
QBIPpPwTcy3qf1rvCtqXfzfu5b7kb4rIpiuGDRVdMv5p9Elq1qY/aqdZz5JNf69+
8RY8JkIQ/nTX2Hj/BXZvA/4w1EHOnypq641bIElOsKaPBgs/7c5wh+b743rMQyZ4
F/5oOAnTuKUuw8NoMmYya2CV6BUh/gtbY+gylzmsLdu6LOC9JMncBHPdtRe2Kbg1
1EVFot+tzN24UzxpdJruEaCKhWGtt4gaFA/CLF5aat7oMRqCNizNr6hj/GNehro/
t/4JAwhLRh4OrG5RaOBVJczSYbnFK5FXPw4yDg7eki1pju9kABPMlTgao8Lw7/Ev
O6eW3tuk0zqgju6KioM/ApKLW2ym7Jl6wsATBBgbCAB/BQJqPv89AhsiFiEEBcBj
ifQNT21eY21kkv2lfh20LtleIAQZEQgAHQUCaj7/PRYhBHAaR54krB0D/iSU5JSR
ZLhKpGsTAAoJEJSRZLhKpGsTe8sAnjJ9EtiVdMTu7FWmmmgjSPFGy6v7AKCFpWqC
+wNH3aUBHRpIzJbU1Z2lKwAKCRCS/aV+HbQu2e2a9YAOTGCA6tDRO7wayP6impc+
Nwg49pGykfwtc6dVi4sSugmAm3bWVr4prhjApGUcJ7UuZujI46d+d7ixM7iYAcel
BGo+/04TCCqGSM49AwEHAgME3WoZ3+J0gSpBl5DkMeSv2IDTL5R/+XOGCml356jn
Wr7Qm/6jqAj2tPaVEOEL861gFJPpqpbuTJ76Ixy2BRRUaf4JAwhKwohKsOVcDOBk
WYSzgSJsquTZypYPqK+YdGr7qroCrXUmQqYMB2jZFheqswgM+63zHQYYhPSfieJj
ehlZQSJO9xMH+/3sRcvHnSrh4TJXwsArBBgbCACXBQJqPv9OAhsiFiEEBcBjifQN
T21eY21kkv2lfh20Ltl2IAQZEwgAHQUCaj7/ThYhBI0jsi+sHYYS05G7UhuSzE9k
C4vhAAoJEBuSzE9kC4vhuLgBAKl9rcKuR0nIJHlcez6JKlMlv8jHmit8eVWf7zMa
KoYSAQCGg8iq34oObnO/hw4vqfCQf5+vTcvM1u8Jrj2eHB8FjgAKCRCS/aV+HbQu
2cnxMTRLo3Kg6MXAYdKi90CIPBHIOGInQ/TjOfdz0jMBIh3VoeKCWtN9wOLKBUqu
isHU/+NyBXhh5nWX17JEz8t3CsepBGo+/2kcGVOLMj+opdXUBJUKddCLXa/a7xUx
s9yrUTImxEzjZH0u1NKrHEo8kD21plNWgoigkiZ//tfVBGoA/gkDCN0OWsxwv5Bj
4J9LHcXlSReIwuXSetGX6lJIvljemrOt0WoPtwGdtt2w6m65fY7U7aH/93tY1Jt/
A2F122wAdG6DAHMAOCu+z6aVLTXrMoYkkp7w8vB2+yfQkWU0XmB+rpQ/qr62OsLA
WQQYGwgAxQUCaj7/aQIbIhYhBAXAY4n0DU9tXmNtZJL9pX4dtC7ZpCAEGRwOAB0F
Amo+/2kWIQQbqfrkuTtiIqUlOdmbrIQ2aGQKdQAKCRCbrIQ2aGQKdWljd6tRfwdH
0OsgPT5vbCRRwvTAXF+0ZJdDwVAUH/rRw+mK3MFdDGqC6s0H/8wV7aclCwyCBlbj
qQuA+vKOONO2HpzeIztbAbfQQTRMQLHW/XamSTB07GadsCy2s0RPZ80vA/NaGBKx
ieA2vrJCM06VIDUAAAoJEJL9pX4dtC7Z/kt1nZtzZn7h3fkBZQkehvHyD9qShWEr
2HIBz9z8D/j654swTvqk1KxW8vn784Yt4koighLXCzI4e9swpnJCi1kOx6cEaj7/
fRrYnSOJmwqqMAm9sPtte+CS3QRwo26qVZGpzICPXGPx7GK+OZ0ua5lMokpLgRIR
OIfLjyKPo+8b4f4JAwiplX/D6s/G+uDFcAzvZZnTn9T3tAuLk3R4czfyNhOHVWUf
+l9xcOJQWQwIEybssEskibg3mF2xr2NCe0dxPSllk/LBfod9llXIvNVVbRLK/vMN
LTO2mD0ixzISjt6dLchFTSHLkcJ0BBgbCAAgBQJqPv99AhsMFiEEBcBjifQNT21e
Y21kkv2lfh20LtkACgkQkv2lfh20LtnthGAtJ1I3NmV2IKLqqBZozFckOtjqIyx0
bb01vuifu3YZOZYHyprI6yhMDRtYvHMawPbvE6q0Mn9yfcTpVc4t8Qc=
=7+Wn
-----END PGP PRIVATE KEY BLOCK-----
)";

namespace GpgFrontend::Test {

// A key edit is computed from the blocks it read. If another operation saved
// the key in between, writing the edit would silently undo that change; the
// replace must refuse instead and leave the newer key in place.
// The key database belongs to the rPGP context. A placeholder context reports
// rPGP as its engine but was never built as one: it has no database to hand
// out, and asking for it is not a bug.
TEST_F(RpgpCoreTest, CoreOnlyAnRpgpContextHasAKeyDatabaseTest) {
  EXPECT_TRUE(RpgpKeyDatabase(OpenPGPContext::GetInstance(
                  kRpgpChannelForUnitTest)) != nullptr);

  constexpr int kNeverBuiltChannel = 4098;
  auto& placeholder = OpenPGPContext::GetInstance(kNeverBuiltChannel);
  EXPECT_EQ(placeholder.Engine(), OpenPGPEngine::kRPGP);
  EXPECT_TRUE(RpgpKeyDatabase(placeholder) == nullptr);
}

TEST_F(RpgpCoreTest, CoreReplaceRefusesAKeyChangedSinceItWasReadTest) {
  constexpr auto kFpr = "3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497";
  auto info =
      KeyImportExportOperation::GetInstance(kRpgpChannelForUnitTest)
          .ImportKey(GFBuffer(QString::fromLatin1(test_private_key_data)));
  ASSERT_TRUE(info != nullptr);

  auto key_db =
      RpgpKeyDatabase(OpenPGPContext::GetInstance(kRpgpChannelForUnitTest));
  ASSERT_TRUE(key_db != nullptr);
  const auto before = key_db->GetKeyBlocks(kFpr);
  ASSERT_TRUE(before.has_value());
  ASSERT_FALSE(before->secret_key.Empty());

  // Another operation stores the public-only form first.
  ASSERT_TRUE(ReplaceKeyInDatabaseRpgp(kRpgpChannelForUnitTest,
                                       before->public_key, *before));
  const auto changed = key_db->GetKeyBlocks(kFpr);
  ASSERT_TRUE(changed.has_value());
  ASSERT_TRUE(changed->secret_key.Empty());

  // An edit that read the key before that change must not overwrite it.
  EXPECT_FALSE(ReplaceKeyInDatabaseRpgp(kRpgpChannelForUnitTest,
                                        before->secret_key, *before));
  const auto after = key_db->GetKeyBlocks(kFpr);
  ASSERT_TRUE(after.has_value());
  EXPECT_TRUE(after->secret_key.Empty());

  // Computed from what is stored now, it goes through.
  EXPECT_TRUE(ReplaceKeyInDatabaseRpgp(kRpgpChannelForUnitTest,
                                       before->secret_key, *after));
}

TEST_F(RpgpCoreTest, CoreDeleteSubkeyTest) {
  auto info =
      KeyImportExportOperation::GetInstance(kRpgpChannelForUnitTest)
          .ImportKey(GFBuffer(QString::fromLatin1(test_private_key_data)));

  ASSERT_TRUE(info != nullptr);
  ASSERT_EQ(info->not_imported, 0);
  ASSERT_EQ(info->imported, 1);

  auto key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                 .GetKeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(key != nullptr);

  auto s_keys = key->SubKeys();
  auto original_size = s_keys.size();
  ASSERT_GE(original_size, 2);

  ASSERT_TRUE(KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest)
                  .DeleteSubkey(key, original_size - 1));

  GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest).FlushKeyCache();
  key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
            .GetKeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(key != nullptr);

  s_keys = key->SubKeys();
  ASSERT_EQ(s_keys.size(), static_cast<size_t>(original_size - 1));
}

TEST_F(RpgpCoreTest, CoreRevokeSubkeyTest) {
  auto info =
      KeyImportExportOperation::GetInstance(kRpgpChannelForUnitTest)
          .ImportKey(GFBuffer(QString::fromLatin1(test_private_key_data)));

  ASSERT_TRUE(info != nullptr);
  ASSERT_EQ(info->not_imported, 0);
  ASSERT_EQ(info->imported, 1);

  auto key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                 .GetKeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(key != nullptr);

  auto s_keys = key->SubKeys();
  ASSERT_GE(s_keys.size(), 2);

  ASSERT_TRUE(KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest)
                  .RevokeSubkey(key, 1, 0, QString("Test revocation")));

  GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest).FlushKeyCache();
  key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
            .GetKeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(key != nullptr);

  s_keys = key->SubKeys();
  ASSERT_GE(s_keys.size(), 2);
  ASSERT_TRUE(s_keys[1].IsRevoked());
}

// With no recipient left that may be encrypted to, the failure names each
// refused recipient and why, instead of reading as bad input.
TEST_F(RpgpCoreTest, CoreEncryptToNoUsableRecipientNamesEachOneTest) {
  constexpr auto kFpr = "3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497";
  auto info =
      KeyImportExportOperation::GetInstance(kRpgpChannelForUnitTest)
          .ImportKey(GFBuffer(QString::fromLatin1(test_private_key_data)));
  ASSERT_TRUE(info != nullptr);

  auto key =
      GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest).GetKeyPtr(kFpr);
  ASSERT_TRUE(key != nullptr);
  const auto s_keys = key->SubKeys();
  for (int i = 1; i < static_cast<int>(s_keys.size()); ++i) {
    if (!s_keys[i].IsHasEncrCap()) continue;
    ASSERT_TRUE(KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest)
                    .RevokeSubkey(key, i, 0, QString("retired")));
  }
  GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest).FlushKeyCache();
  key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest).GetKeyPtr(kFpr);
  ASSERT_TRUE(key != nullptr);

  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptSync({key}, GFBuffer(QString("hello")), true);
  EXPECT_EQ(err.code, GFErrorCode::kUNUSABLE_PUBLIC_KEY);
  ASSERT_TRUE((data_object->Check<GpgEncryptResult, GFBuffer>()));
  auto result = ExtractParams<GpgEncryptResult>(data_object, 0);
  const auto invalid = result.InvalidRecipients();
  ASSERT_EQ(invalid.size(), 1);
  EXPECT_EQ(std::get<0>(invalid.front()).toUpper(), kFpr);
  EXPECT_FALSE(std::get<1>(invalid.front()).Ok());
}

namespace {

// The subkey the engine encrypts to on its own: the newest usable encryption
// subkey, the later one on a tie.
auto EncryptionSubkeyInUse(const GpgKey& key) -> QString {
  QString fpr;
  QDateTime newest;
  for (const auto& s_key : key.SubKeys()) {
    if (s_key.IsHasCertCap() || !s_key.IsHasEncrCap() || s_key.IsRevoked() ||
        s_key.IsExpired()) {
      continue;
    }
    if (fpr.isEmpty() || s_key.CreationTime() >= newest) {
      fpr = s_key.Fingerprint();
      newest = s_key.CreationTime();
    }
  }
  return fpr;
}

// Fingerprint of a fixture key whose passphrase is kDefaultPassphrase.
const char* const kFixtureKeyFpr = "3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497";
const char* const kDefaultPassphrase = "123456";
const char* const kNewPassphrase = "654321";

// Answers unlock prompts from `unlock` (by fingerprint, falling back to
// `unlock_default`) and new-passphrase prompts with `fresh`. Lets a test assert
// which key is actually protected by which passphrase.
struct ScriptedPassphrases {
  QMap<QString, QString> unlock;
  QString unlock_default;
  QString fresh;
};

void InstallPassphraseScript(const ScriptedPassphrases& script) {
  SetChannelPasswordFetcher(
      kRpgpChannelForUnitTest, [script](const PassphraseState& s) -> GFBuffer {
        if (s.ask_for_new) return GFBuffer(script.fresh);
        auto it = script.unlock.find(s.fpr.toUpper());
        return GFBuffer(it != script.unlock.end() ? it.value()
                                                  : script.unlock_default);
      });
}

// Restore what RpgpCoreTest::SetUpTestSuite installs, so a test that reshuffles
// passphrases doesn't leak its script into the rest of the suite.
void RestoreDefaultPassphraseFetcher() {
  SetChannelPasswordFetcher(kRpgpChannelForUnitTest,
                            [](const PassphraseState&) -> GFBuffer {
                              return GFBuffer(QString(kDefaultPassphrase));
                            });
}

// Encrypt to the fixture key, then decrypt again. Decryption unlocks the
// *encryption subkey*, so this is what proves a passphrase change reached the
// subkeys and not just the primary key packet.
auto EncryptThenDecryptRoundTrip() -> GFError {
  auto encrypt_key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                         .GetPubkeyPtr(kFixtureKeyFpr);
  if (encrypt_key == nullptr) {
    return GFError::Application(GFErrorCode::kNO_PUBLIC_KEY);
  }

  auto buffer = GFBuffer(QString("Hello RPGP!"));

  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptSync({encrypt_key}, buffer, true);
  if (!err.Ok()) return err;

  auto encr_out_buffer = ExtractParams<GFBuffer>(data_object, 1);

  auto [err_0, data_object_0] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .DecryptSync(encr_out_buffer);
  if (!err_0.Ok()) return err_0;

  auto decr_out_buffer = ExtractParams<GFBuffer>(data_object_0, 1);
  return decr_out_buffer == buffer
             ? GFError{}
             : GFError::Application(GFErrorCode::kGENERAL);
}

}  // namespace

// A thread's ScopedPassphraseSource answers in place of the channel's fetcher
// and never prompts: declined, the decryption fails as cancelled and the
// source has seen which key it was for; with an empty answer it fails as
// having no passphrase; given the passphrase, it succeeds.
TEST_F(RpgpCoreTest, CoreScopedPassphraseSourceAnswersWithoutPromptTest) {
  auto key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                 .GetPubkeyPtr(kFixtureKeyFpr);
  ASSERT_TRUE(key != nullptr);

  const auto plain = GFBuffer(QString("for another application"));
  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptSync({key}, plain, true);
  ASSERT_TRUE(err.Ok());
  const auto cipher = ExtractParams<GFBuffer>(data_object, 1);

  // The channel's fetcher would answer "123456"; the scope must win over it.
  QStringList asked;
  {
    ClearRpgpPasswordCache();
    const ScopedPassphraseSource none(
        [&asked](const PassphraseState& state) -> std::optional<GFBuffer> {
          asked.append(state.fpr);
          return std::nullopt;
        });
    auto [err_0, _] =
        MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
            .DecryptSync(cipher);
    EXPECT_FALSE(err_0.Ok());
    EXPECT_EQ(err_0.code, GFErrorCode::kCANCELED);
  }
  ASSERT_FALSE(asked.isEmpty());
  EXPECT_FALSE(asked.front().isEmpty());

  // An empty answer: none for this key, not declined. Nothing else opens
  // the message, so it is not decrypted, but nobody turned it down.
  {
    ClearRpgpPasswordCache();
    const ScopedPassphraseSource unavailable(
        [](const PassphraseState&) -> std::optional<GFBuffer> {
          return GFBuffer();
        });
    auto [err_2, _] =
        MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
            .DecryptSync(cipher);
    EXPECT_FALSE(err_2.Ok());
    EXPECT_NE(err_2.code, GFErrorCode::kCANCELED);
  }

  {
    ClearRpgpPasswordCache();
    const ScopedPassphraseSource given(
        [](const PassphraseState&) -> std::optional<GFBuffer> {
          return GFBuffer(QString(kDefaultPassphrase));
        });
    auto [err_1, data_object_1] =
        MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
            .DecryptSync(cipher);
    ASSERT_TRUE(err_1.Ok());
    EXPECT_EQ(ExtractParams<GFBuffer>(data_object_1, 1), plain);
  }
  ClearRpgpPasswordCache();
}

// The passphrase and the secret key handed to the engine come from the
// secure tier, guarded at level 2, at every level, and the engine gives them
// back through the matching free: a mismatch is an invalid free, fatal in a
// debug build.
TEST_F(RpgpCoreTest, CoreEngineHandOffsUseTheSecureTierTest) {
  const auto applied = qApp->property("GFSecureLevel").toInt();
  const auto restore = qScopeGuard([applied]() { SMASetSecureLevel(applied); });

  auto key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                 .GetPubkeyPtr(kFixtureKeyFpr);
  ASSERT_TRUE(key != nullptr);
  const auto plain = GFBuffer(QString("handed over securely"));
  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptSync({key}, plain, true);
  ASSERT_TRUE(err.Ok());
  const auto cipher = ExtractParams<GFBuffer>(data_object, 1);

  for (const int level : {2, 0}) {
    SMASetSecureLevel(level);
    ClearRpgpPasswordCache();
    const ScopedPassphraseSource given(
        [](const PassphraseState&) -> std::optional<GFBuffer> {
          return GFBuffer(QString(kDefaultPassphrase));
        });
    auto [err_1, data_object_1] =
        MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
            .DecryptSync(cipher);
    ASSERT_TRUE(err_1.Ok()) << "at secure level " << level;
    EXPECT_EQ(ExtractParams<GFBuffer>(data_object_1, 1), plain);
  }
  ClearRpgpPasswordCache();
}

// A whole-key change must re-protect the subkeys too, matching what
// `gpg --passwd` does. Decrypting afterwards with only the new passphrase
// available is the assertion: it unlocks the encryption subkey.
TEST_F(RpgpCoreTest, CoreModifyKeyPassphraseCoversSubkeysTest) {
  auto key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                 .GetKeyPtr(kFixtureKeyFpr);
  ASSERT_TRUE(key != nullptr);
  ASSERT_GE(key->SubKeys().size(), 2);

  InstallPassphraseScript(
      {.unlock_default = kDefaultPassphrase, .fresh = kNewPassphrase});

  auto [err, _] = KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest)
                      .ModifyPasswordSync(key);
  ASSERT_TRUE(err.Ok());

  // Only the new passphrase is on offer from here on.
  InstallPassphraseScript({.unlock_default = kNewPassphrase});
  GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest).FlushKeyCache();

  EXPECT_TRUE(EncryptThenDecryptRoundTrip().Ok());

  RestoreDefaultPassphraseFetcher();
}

// The imported copy used to be the base of the merge, so re-importing an older
// export of one's own secret key replaced the stored secret key and the
// passphrase protecting it.
TEST_F(RpgpCoreTest, ReimportingAnOldExportKeepsTheStoredProtection) {
  auto key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                 .GetKeyPtr(kFixtureKeyFpr);
  ASSERT_TRUE(key != nullptr);

  // An export still under the old passphrase.
  auto [exp_err, old_export] =
      KeyImportExportOperation::GetInstance(kRpgpChannelForUnitTest)
          .ExportKey(key, true, true, false);
  ASSERT_TRUE(exp_err.Ok());
  ASSERT_FALSE(old_export.Empty());

  InstallPassphraseScript(
      {.unlock_default = kDefaultPassphrase, .fresh = kNewPassphrase});
  auto [err, _] = KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest)
                      .ModifyPasswordSync(key);
  ASSERT_TRUE(err.Ok());

  ASSERT_TRUE(KeyImportExportOperation::GetInstance(kRpgpChannelForUnitTest)
                  .ImportKey(old_export) != nullptr);
  GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest).FlushKeyCache();

  // Still the new passphrase, and only it.
  InstallPassphraseScript({.unlock_default = kDefaultPassphrase});
  EXPECT_EQ(EncryptThenDecryptRoundTrip().code, GFErrorCode::kBAD_PASSPHRASE);
  InstallPassphraseScript({.unlock_default = kNewPassphrase});
  EXPECT_TRUE(EncryptThenDecryptRoundTrip().Ok());

  RestoreDefaultPassphraseFetcher();
}

// A per-subkey change must touch only the named subkey. The encryption subkey
// moves to the new passphrase while the primary stays on the old one.
TEST_F(RpgpCoreTest, CoreModifySubkeyPassphraseTest) {
  auto key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                 .GetKeyPtr(kFixtureKeyFpr);
  ASSERT_TRUE(key != nullptr);

  // The primary key is certify-only here; encryption runs on a subkey.
  const auto encr_subkey_fpr = EncryptionSubkeyInUse(*key);
  ASSERT_FALSE(encr_subkey_fpr.isEmpty());

  InstallPassphraseScript(
      {.unlock_default = kDefaultPassphrase, .fresh = kNewPassphrase});

  auto [err, _] = KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest)
                      .ModifySubkeyPasswordSync(key, encr_subkey_fpr);
  ASSERT_TRUE(err.Ok());

  GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest).FlushKeyCache();

  // The encryption subkey now needs the new passphrase; offering only the old
  // one must fail.
  InstallPassphraseScript({.unlock_default = kDefaultPassphrase});
  EXPECT_EQ(EncryptThenDecryptRoundTrip().code, GFErrorCode::kBAD_PASSPHRASE);

  InstallPassphraseScript({.unlock_default = kNewPassphrase});
  EXPECT_TRUE(EncryptThenDecryptRoundTrip().Ok());

  // ...while the primary key was left alone: it still unlocks with the old
  // passphrase. A wrong one here would fail the unlock.
  InstallPassphraseScript(
      {.unlock_default = kDefaultPassphrase, .fresh = kDefaultPassphrase});
  auto [err_p, _p] =
      KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest)
          .ModifySubkeyPasswordSync(key, key->Fingerprint());
  EXPECT_TRUE(err_p.Ok());

  RestoreDefaultPassphraseFetcher();
}

// A mistyped current passphrase must cost a re-prompt, not the whole operation.
TEST_F(RpgpCoreTest, CoreModifySubkeyPassphraseRetriesBadUnlockTest) {
  auto key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                 .GetKeyPtr(kFixtureKeyFpr);
  ASSERT_TRUE(key != nullptr);

  const auto encr_subkey_fpr = EncryptionSubkeyInUse(*key);
  ASSERT_FALSE(encr_subkey_fpr.isEmpty());

  // Get the unlock wrong once, then right -- as a user fixing a typo would.
  int unlock_attempts = 0;
  bool first_prompt_flagged_retry = true;
  bool second_prompt_flagged_retry = false;
  SetChannelPasswordFetcher(kRpgpChannelForUnitTest,
                            [&](const PassphraseState& s) -> GFBuffer {
                              if (s.ask_for_new)
                                return GFBuffer(QString(kNewPassphrase));

                              // PassphraseDialog renders this flag as "the
                              // passphrase you entered was incorrect", so the
                              // re-prompt must carry it and the first must not.
                              if (++unlock_attempts == 1) {
                                first_prompt_flagged_retry = s.retry;
                                return GFBuffer(QString("wrong-passphrase"));
                              }
                              if (unlock_attempts == 2)
                                second_prompt_flagged_retry = s.retry;
                              return GFBuffer(QString(kDefaultPassphrase));
                            });

  auto [err, _] = KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest)
                      .ModifySubkeyPasswordSync(key, encr_subkey_fpr);
  EXPECT_TRUE(err.Ok());
  EXPECT_FALSE(first_prompt_flagged_retry)
      << "the initial prompt must not claim a previous attempt was wrong";
  EXPECT_TRUE(second_prompt_flagged_retry)
      << "the re-prompt must be flagged as a retry so the dialog can say so";
  EXPECT_GE(unlock_attempts, 2)
      << "the rejected passphrase was not re-prompted";

  GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest).FlushKeyCache();
  InstallPassphraseScript({.unlock_default = kNewPassphrase});
  EXPECT_TRUE(EncryptThenDecryptRoundTrip().Ok());

  RestoreDefaultPassphraseFetcher();
}

// Once the retries are spent, the user must be told the passphrase was wrong --
// not handed a bare "General error".
TEST_F(RpgpCoreTest, CoreModifySubkeyPassphraseReportsBadPassphraseTest) {
  auto key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                 .GetKeyPtr(kFixtureKeyFpr);
  ASSERT_TRUE(key != nullptr);

  const auto encr_subkey_fpr = EncryptionSubkeyInUse(*key);
  ASSERT_FALSE(encr_subkey_fpr.isEmpty());

  InstallPassphraseScript(
      {.unlock_default = "always-wrong", .fresh = kNewPassphrase});

  auto [err, _] = KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest)
                      .ModifySubkeyPasswordSync(key, encr_subkey_fpr);
  EXPECT_EQ(err.code, GFErrorCode::kBAD_PASSPHRASE);

  RestoreDefaultPassphraseFetcher();
}

// An empty subkey fingerprint is a caller error, not a silent whole-key change.
TEST_F(RpgpCoreTest, CoreModifySubkeyPassphraseRejectsEmptyFprTest) {
  auto key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                 .GetKeyPtr(kFixtureKeyFpr);
  ASSERT_TRUE(key != nullptr);

  auto [err, _] = KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest)
                      .ModifySubkeyPasswordSync(key, {});
  EXPECT_EQ(err.code, GFErrorCode::kINVALID_ARGUMENT);
}

namespace {
// secp256k1 is an ECDSA curve (RFC 9580 §9.2 lists the ECC curves by the
// algorithms they serve); labelling it EdDSA misdescribes the key.
TEST_F(RpgpCoreTest, Secp256k1IsOfferedAsEcdsa) {
  auto [found, algo] = KeyGenerateInfo::SearchPrimaryKeyAlgo("secp256k1");
  ASSERT_TRUE(found);
  EXPECT_EQ(algo.Type(), "ECDSA");
}

// GF generation policy: RFC 9580 §9.2 does not register secp256k1, so rPGP
// never offers it for a new key or subkey (GnuPG still does).
TEST_F(RpgpCoreTest, RpgpOffersNoSecp256k1ForGeneration) {
  for (const auto& algo :
       KeyGenerateInfo::GetSupportedKeyAlgo(kRpgpChannelForUnitTest)) {
    EXPECT_NE(algo.Id(), "secp256k1");
  }
  for (const auto& algo :
       KeyGenerateInfo::GetSupportedSubkeyAlgo(kRpgpChannelForUnitTest)) {
    EXPECT_NE(algo.Id(), "secp256k1");
  }
}

// rPGP makes ECDSA and ECDH keys on Brainpool P-256 and P-384, but not on
// P-512, which it can neither generate nor encrypt to.
TEST_F(RpgpCoreTest, RpgpOffersBrainpoolP256AndP384ForGeneration) {
  for (const auto& algos :
       {KeyGenerateInfo::GetSupportedKeyAlgo(kRpgpChannelForUnitTest),
        KeyGenerateInfo::GetSupportedSubkeyAlgo(kRpgpChannelForUnitTest)}) {
    QStringList brainpool;
    for (const auto& algo : algos) {
      if (algo.Id().startsWith(u"brainpool"_s)) brainpool.append(algo.Id());
    }
    EXPECT_TRUE(brainpool.contains(u"brainpoolp256r1"_s))
        << brainpool.join(',').toStdString();
    EXPECT_TRUE(brainpool.contains(u"brainpoolp384r1"_s))
        << brainpool.join(',').toStdString();
    EXPECT_FALSE(brainpool.contains(u"brainpoolp512r1"_s))
        << brainpool.join(',').toStdString();
  }
}

// RFC 9580 §12.4: "MUST NOT generate RSA keys of a size less than 3072 bits."
// The rPGP channel must not offer smaller RSA sizes for generation.
TEST_F(RpgpCoreTest, RpgpOffersNoRsaBelow3072ForGeneration) {
  bool offers_rsa3072 = false;
  for (const auto& algo :
       KeyGenerateInfo::GetSupportedKeyAlgo(kRpgpChannelForUnitTest)) {
    if (algo.Type() != "RSA") continue;
    EXPECT_GE(algo.KeyLength(), 3072) << algo.Id().toStdString();
    offers_rsa3072 = offers_rsa3072 || algo.KeyLength() == 3072;
  }
  for (const auto& algo :
       KeyGenerateInfo::GetSupportedSubkeyAlgo(kRpgpChannelForUnitTest)) {
    if (algo.Type() != "RSA") continue;
    EXPECT_GE(algo.KeyLength(), 3072) << algo.Id().toStdString();
  }
  EXPECT_TRUE(offers_rsa3072);
}

// Generate an Ed25519 primary key on the rPGP channel with the requested key
// format version and return the imported key, or nullptr on failure.
auto GenerateRpgpKeyWithVersion(int version, const QString& email)
    -> GpgKeyPtr {
  auto info = QSharedPointer<KeyGenerateInfo>::create();
  info->SetName("version_probe");
  info->SetEmail(email);

  auto [found, algo] = KeyGenerateInfo::SearchPrimaryKeyAlgo("ed25519");
  if (!found) return nullptr;
  info->SetAlgo(algo);

  info->SetNonExpired(true);
  info->SetNonPassPhrase(true);
  info->SetKeyVersion(version);

  auto [err, data_object] =
      KeyGenerationOperation::GetInstance(kRpgpChannelForUnitTest)
          .GenerateKeySync(info);

  if (!err.Ok()) return nullptr;
  if (data_object->GetObjectSize() < 1) return nullptr;

  auto result = ExtractParams<GpgGenerateKeyResult>(data_object, 0);
  if (!result.IsGood() || result.GetFingerprint().isEmpty()) return nullptr;

  GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest).FlushKeyCache();
  return GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
      .GetKeyPtr(result.GetFingerprint());
}
}  // namespace

TEST_F(RpgpCoreTest, GenerateV4KeyTest) {
  auto key = GenerateRpgpKeyWithVersion(4, "v4@gpgfrontend.bktus.com");
  ASSERT_TRUE(key != nullptr);
  EXPECT_EQ(key->KeyVersion(), 4);

  KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest).DeleteKey(key);
}

TEST_F(RpgpCoreTest, GenerateV6KeyTest) {
  auto key = GenerateRpgpKeyWithVersion(6, "v6@gpgfrontend.bktus.com");
  ASSERT_TRUE(key != nullptr);
  EXPECT_EQ(key->KeyVersion(), 6);

  KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest).DeleteKey(key);
}

namespace {
// Re-fetch a key from the repository after an operation that rewrote it. The
// fingerprint is stable across a re-signing, so it round-trips by fpr.
auto ReloadKey(const QString& fpr) -> GpgKeyPtr {
  GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest).FlushKeyCache();
  return GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest).GetKeyPtr(fpr);
}
}  // namespace

// Setting an expiration on a V4 primary key must be reflected back through the
// metadata pipeline, and clearing it must return the key to "never expires".
TEST_F(RpgpCoreTest, CoreSetPrimaryKeyExpirationV4Test) {
  auto key = GenerateRpgpKeyWithVersion(4, "v4-expire@gpgfrontend.bktus.com");
  ASSERT_TRUE(key != nullptr);
  const auto fpr = key->Fingerprint();
  EXPECT_FALSE(key->IsExpired());
  EXPECT_FALSE(key->ExpirationTime().isValid());

  const auto expires = QDateTime::currentDateTimeUtc().addYears(1);
  ASSERT_TRUE(KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest)
                  .SetExpire(key, {}, expires)
                  .Ok());

  key = ReloadKey(fpr);
  ASSERT_TRUE(key != nullptr);
  EXPECT_EQ(key->ExpirationTime().toSecsSinceEpoch(),
            expires.toSecsSinceEpoch());
  EXPECT_FALSE(key->IsExpired());

  // Clearing (a null expiry) returns it to never-expires.
  ASSERT_TRUE(KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest)
                  .SetExpire(key, {}, std::nullopt)
                  .Ok());

  key = ReloadKey(fpr);
  ASSERT_TRUE(key != nullptr);
  EXPECT_FALSE(key->ExpirationTime().isValid());
  EXPECT_FALSE(key->IsExpired());

  KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest).DeleteKey(key);
}

// The engine stores an edit and leaves the key cache alone; the operation
// marks the cache stale, so the next lookup lists the keyring once and sees the
// edit, without anyone flushing by hand.
TEST_F(RpgpCoreTest, CoreAnEditMarksTheKeyCacheStaleTest) {
  auto key = GenerateRpgpKeyWithVersion(4, "stale-mark@gpgfrontend.bktus.com");
  ASSERT_TRUE(key != nullptr);
  const auto fpr = key->Fingerprint();
  auto& repo = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest);
  repo.FlushKeyCache();

  std::atomic<int> listings{0};
  SetKeyListingReadHookForTesting([&](int channel) {
    if (channel == kRpgpChannelForUnitTest) listings++;
  });
  const auto unhook =
      qScopeGuard([] { SetKeyListingReadHookForTesting(nullptr); });

  const auto expires = QDateTime::currentDateTimeUtc().addYears(1);
  ASSERT_TRUE(KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest)
                  .SetExpire(key, {}, expires)
                  .Ok());
  EXPECT_EQ(listings.load(), 0);

  auto edited = repo.GetKeyPtr(fpr);
  ASSERT_TRUE(edited != nullptr);
  EXPECT_EQ(edited->ExpirationTime().toSecsSinceEpoch(),
            expires.toSecsSinceEpoch());
  EXPECT_EQ(listings.load(), 1);

  // Read once, the cache serves until the next change.
  EXPECT_TRUE(repo.GetKeyPtr(fpr) != nullptr);
  EXPECT_EQ(repo.Fetch().isEmpty(), false);
  EXPECT_EQ(listings.load(), 1);

  KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest).DeleteKey(key);
}

// A V6 primary key carries expiration in its direct-key signature; the pipeline
// must read it back the same way as for V4.
TEST_F(RpgpCoreTest, CoreSetPrimaryKeyExpirationV6Test) {
  auto key = GenerateRpgpKeyWithVersion(6, "v6-expire@gpgfrontend.bktus.com");
  ASSERT_TRUE(key != nullptr);
  const auto fpr = key->Fingerprint();

  const auto expires = QDateTime::currentDateTimeUtc().addYears(2);
  ASSERT_TRUE(KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest)
                  .SetExpire(key, {}, expires)
                  .Ok());

  key = ReloadKey(fpr);
  ASSERT_TRUE(key != nullptr);
  EXPECT_EQ(key->ExpirationTime().toSecsSinceEpoch(),
            expires.toSecsSinceEpoch());
  EXPECT_FALSE(key->IsExpired());

  KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest).DeleteKey(key);
}

// Setting an expiration on a subkey rebuilds its binding signature. The binding
// must stay valid afterwards -- encrypt/decrypt through the encryption subkey
// is the proof -- and the new expiry must be visible on that subkey.
TEST_F(RpgpCoreTest, CoreSetSubkeyExpirationPreservesBindingTest) {
  auto info =
      KeyImportExportOperation::GetInstance(kRpgpChannelForUnitTest)
          .ImportKey(GFBuffer(QString::fromLatin1(test_private_key_data)));
  ASSERT_TRUE(info != nullptr);

  auto key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                 .GetKeyPtr(kFixtureKeyFpr);
  ASSERT_TRUE(key != nullptr);

  const auto encr_subkey_fpr = EncryptionSubkeyInUse(*key);
  ASSERT_FALSE(encr_subkey_fpr.isEmpty());

  const auto expires = QDateTime::currentDateTimeUtc().addYears(1);
  ASSERT_TRUE(KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest)
                  .SetExpire(key, encr_subkey_fpr, expires)
                  .Ok());

  key = ReloadKey(kFixtureKeyFpr);
  ASSERT_TRUE(key != nullptr);

  bool found = false;
  for (const auto& s_key : key->SubKeys()) {
    if (s_key.Fingerprint() == encr_subkey_fpr) {
      found = true;
      EXPECT_EQ(s_key.ExpirationTime().toSecsSinceEpoch(),
                expires.toSecsSinceEpoch());
      EXPECT_FALSE(s_key.IsExpired());
      break;
    }
  }
  EXPECT_TRUE(found) << "the encryption subkey vanished after re-signing";

  // The rebuilt binding must still validate: encrypting to the key and
  // decrypting through the encryption subkey has to keep working.
  EXPECT_TRUE(EncryptThenDecryptRoundTrip().Ok());
}

namespace {
// Build an Ed25519 primary key generation request for `email` on `version`
// that expires at `expires`.
auto MakeExpiringKeyInfo(int version, const QString& email,
                         const QDateTime& expires)
    -> QSharedPointer<KeyGenerateInfo> {
  auto info = QSharedPointer<KeyGenerateInfo>::create();
  info->SetName("expire_probe");
  info->SetEmail(email);

  auto [found, algo] = KeyGenerateInfo::SearchPrimaryKeyAlgo("ed25519");
  if (!found) return nullptr;
  info->SetAlgo(algo);

  // SetNonExpired(false) only fills in a default when the stored expiry is not
  // ahead; the explicit time set afterwards is the one that counts.
  info->SetNonExpired(false);
  info->SetExpireTime(expires);
  info->SetNonPassPhrase(true);
  info->SetKeyVersion(version);
  return info;
}
}  // namespace

// A generated key must honor the requested expiration -- the rPGP builder has
// no expiration setter, so the engine stamps it after generation. V4 carries it
// in the User ID self-certification.
TEST_F(RpgpCoreTest, GenerateV4KeyWithExpirationTest) {
  const auto expires = QDateTime::currentDateTimeUtc().addYears(1);
  auto info =
      MakeExpiringKeyInfo(4, "v4-gen-expire@gpgfrontend.bktus.com", expires);
  ASSERT_TRUE(info != nullptr);

  auto [err, data_object] =
      KeyGenerationOperation::GetInstance(kRpgpChannelForUnitTest)
          .GenerateKeySync(info);
  ASSERT_TRUE(err.Ok());

  auto result = ExtractParams<GpgGenerateKeyResult>(data_object, 0);
  ASSERT_TRUE(result.IsGood());
  auto key = ReloadKey(result.GetFingerprint());
  ASSERT_TRUE(key != nullptr);
  EXPECT_EQ(key->KeyVersion(), 4);
  EXPECT_FALSE(key->IsExpired());
  EXPECT_EQ(key->ExpirationTime().toSecsSinceEpoch(),
            expires.toSecsSinceEpoch());

  KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest).DeleteKey(key);
}

// The V6 counterpart: expiration lives in the direct-key signature but must
// round-trip identically.
TEST_F(RpgpCoreTest, GenerateV6KeyWithExpirationTest) {
  const auto expires = QDateTime::currentDateTimeUtc().addYears(2);
  auto info =
      MakeExpiringKeyInfo(6, "v6-gen-expire@gpgfrontend.bktus.com", expires);
  ASSERT_TRUE(info != nullptr);

  auto [err, data_object] =
      KeyGenerationOperation::GetInstance(kRpgpChannelForUnitTest)
          .GenerateKeySync(info);
  ASSERT_TRUE(err.Ok());

  auto result = ExtractParams<GpgGenerateKeyResult>(data_object, 0);
  ASSERT_TRUE(result.IsGood());
  auto key = ReloadKey(result.GetFingerprint());
  ASSERT_TRUE(key != nullptr);
  EXPECT_EQ(key->KeyVersion(), 6);
  EXPECT_FALSE(key->IsExpired());
  EXPECT_EQ(key->ExpirationTime().toSecsSinceEpoch(),
            expires.toSecsSinceEpoch());

  KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest).DeleteKey(key);
}

// A primary+subkey generation must stamp the expiration onto both components,
// each from its own config, and the subkey binding must stay valid.
TEST_F(RpgpCoreTest, GenerateKeyWithSubkeyExpirationTest) {
  const auto p_expires = QDateTime::currentDateTimeUtc().addYears(1);
  const auto s_expires = QDateTime::currentDateTimeUtc().addYears(2);

  auto p_params =
      MakeExpiringKeyInfo(4, "gen-sub-expire@gpgfrontend.bktus.com", p_expires);
  ASSERT_TRUE(p_params != nullptr);

  auto s_params = QSharedPointer<KeyGenerateInfo>::create();
  s_params->SetIsSubKey(true);
  auto [found, s_algo] = KeyGenerationOperation::SearchSubKeyAlgo(
      "cv25519", kRpgpChannelForUnitTest);
  ASSERT_TRUE(found);
  s_params->SetAlgo(s_algo);
  s_params->SetNonExpired(false);
  s_params->SetExpireTime(s_expires);
  s_params->SetNonPassPhrase(true);

  auto [err, data_object] =
      KeyGenerationOperation::GetInstance(kRpgpChannelForUnitTest)
          .GenerateKeyWithSubkeySync(p_params, s_params);
  ASSERT_TRUE(err.Ok());

  auto result = ExtractParams<GpgGenerateKeyResult>(data_object, 0);
  ASSERT_TRUE(result.IsGood());
  auto key = ReloadKey(result.GetFingerprint());
  ASSERT_TRUE(key != nullptr);
  EXPECT_FALSE(key->IsExpired());
  EXPECT_EQ(key->ExpirationTime().toSecsSinceEpoch(),
            p_expires.toSecsSinceEpoch());

  // The primary key is also surfaced as a subkey entry, so pick the real
  // encryption subkey (no certify capability) rather than the front element.
  bool found_encr_sub = false;
  for (const auto& sub : key->SubKeys()) {
    if (sub.IsHasCertCap() || !sub.IsHasEncrCap()) continue;
    found_encr_sub = true;
    EXPECT_FALSE(sub.IsExpired());
    EXPECT_EQ(sub.ExpirationTime().toSecsSinceEpoch(),
              s_expires.toSecsSinceEpoch());
    break;
  }
  EXPECT_TRUE(found_encr_sub)
      << "the generated encryption subkey was not found";

  KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest).DeleteKey(key);
}

// A Brainpool key the engine made: an ECDSA primary and an ECDH subkey on
// the same curve, which signs, verifies, encrypts and decrypts.
TEST_F(RpgpCoreTest, GenerateBrainpoolKeyRoundTripTest) {
  for (const auto& curve : {u"brainpoolp256r1"_s, u"brainpoolp384r1"_s}) {
    SCOPED_TRACE(curve.toStdString());
    auto p_params = QSharedPointer<KeyGenerateInfo>::create();
    p_params->SetName("brainpool_probe");
    p_params->SetEmail(curve + u"@gpgfrontend.bktus.com"_s);
    auto [p_found, p_algo] = KeyGenerateInfo::SearchPrimaryKeyAlgo(curve);
    ASSERT_TRUE(p_found);
    ASSERT_EQ(p_algo.Type(), u"ECDSA"_s);
    p_params->SetAlgo(p_algo);
    p_params->SetNonExpired(true);
    p_params->SetNonPassPhrase(true);
    p_params->SetKeyVersion(4);

    auto s_params = QSharedPointer<KeyGenerateInfo>::create();
    s_params->SetIsSubKey(true);
    auto [s_found, s_algo] = KeyGenerationOperation::SearchSubKeyAlgo(
        curve, kRpgpChannelForUnitTest, u"ECDH"_s);
    ASSERT_TRUE(s_found);
    ASSERT_EQ(s_algo.Type(), u"ECDH"_s);
    s_params->SetAlgo(s_algo);
    s_params->SetNonExpired(true);
    s_params->SetNonPassPhrase(true);

    auto [err, data_object] =
        KeyGenerationOperation::GetInstance(kRpgpChannelForUnitTest)
            .GenerateKeyWithSubkeySync(p_params, s_params);
    ASSERT_TRUE(err.Ok());
    auto result = ExtractParams<GpgGenerateKeyResult>(data_object, 0);
    ASSERT_TRUE(result.IsGood());
    auto key = ReloadKey(result.GetFingerprint());
    ASSERT_TRUE(key != nullptr);
    EXPECT_TRUE(key->IsHasEncrCap());

    auto& crypto = MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest);
    const auto buffer = GFBuffer(u"Hello Brainpool!"_s);
    auto [encr_err, encrypted] = crypto.EncryptSync({key}, buffer, true);
    ASSERT_TRUE(encr_err.Ok());
    EXPECT_TRUE(ExtractParams<GpgEncryptResult>(encrypted, 0)
                    .InvalidRecipients()
                    .empty());
    auto [decr_err, decrypted] =
        crypto.DecryptSync(ExtractParams<GFBuffer>(encrypted, 1));
    ASSERT_TRUE(decr_err.Ok());
    EXPECT_EQ(ExtractParams<GFBuffer>(decrypted, 1), buffer);

    auto [sign_err, signed_data] =
        crypto.SignSync({key}, buffer, GpgSignMode::kNORMAL, true);
    ASSERT_TRUE(sign_err.Ok());
    auto [verify_err, verified] =
        crypto.VerifySync(ExtractParams<GFBuffer>(signed_data, 1), GFBuffer());
    ASSERT_TRUE(verify_err.Ok());
    const auto signatures =
        ExtractParams<GpgVerifyResult>(verified, 0).Signatures();
    ASSERT_EQ(signatures.size(), 1);
    EXPECT_EQ(signatures.front().GetFingerprint(), key->Fingerprint());

    KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest).DeleteKey(key);
  }
}

// The ECDH KDF-parameter extractor (used to build gpg-agent's KEYTOCARD <ecdh>
// argument) returns a well-formed `0301<hash><cipher>` octet-string for an ECDH
// encryption subkey, and refuses non-ECDH keys.
TEST_F(RpgpCoreTest, CoreGetEcdhKdfParamsTest) {
  auto info =
      KeyImportExportOperation::GetInstance(kRpgpChannelForUnitTest)
          .ImportKey(GFBuffer(QString::fromLatin1(test_private_key_data)));
  ASSERT_TRUE(info != nullptr);

  auto key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                 .GetKeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(key != nullptr);

  auto [export_err, pub] =
      KeyImportExportOperation::GetInstance(kRpgpChannelForUnitTest)
          .ExportKey(key, false, true, false);
  ASSERT_TRUE(export_err.Ok());
  ASSERT_FALSE(pub.Empty());

  QString ecdh_fpr;
  QString non_ecdh_fpr;
  for (const auto& sk : key->SubKeys()) {
    const auto algo = sk.PublicKeyAlgo().toUpper();
    const bool ecc_encr =
        sk.IsHasEncrCap() && !algo.startsWith("RSA") && !algo.startsWith("ELG");
    if (ecc_encr) {
      ecdh_fpr = sk.Fingerprint();
    } else if (sk.IsHasSignCap() || sk.IsHasCertCap()) {
      non_ecdh_fpr = sk.Fingerprint();
    }
  }
  ASSERT_FALSE(ecdh_fpr.isEmpty())
      << "fixture key is expected to carry an ECDH encryption subkey";

  auto [err, hex] = GetEcdhKdfParamsRpgpImpl(pub, ecdh_fpr);
  ASSERT_TRUE(err.Ok());
  EXPECT_EQ(hex.size(), 8) << "four hex-encoded octets";
  EXPECT_TRUE(hex.startsWith("0301"))
      << "native KDF prefix, got " << hex.toStdString();

  if (!non_ecdh_fpr.isEmpty()) {
    auto [serr, shex] = GetEcdhKdfParamsRpgpImpl(pub, non_ecdh_fpr);
    EXPECT_FALSE(serr.Ok());
    EXPECT_TRUE(shex.isEmpty());
  }

  // an unknown fingerprint is rejected, not silently coerced
  auto [uerr, uhex] = GetEcdhKdfParamsRpgpImpl(pub, "DEADBEEF");
  EXPECT_FALSE(uerr.Ok());
  EXPECT_TRUE(uhex.isEmpty());

  KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest).DeleteKey(key);
}

// Adding a subkey under a passphrase that is never right must report the bad
// passphrase, and say why, instead of collapsing into "General error".
TEST_F(RpgpCoreTest, GenerateSubkeyReportsBadPassphraseTest) {
  auto key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                 .GetKeyPtr(kFixtureKeyFpr);
  ASSERT_TRUE(key != nullptr);

  auto params = QSharedPointer<KeyGenerateInfo>::create();
  params->SetIsSubKey(true);
  auto [found, algo] = KeyGenerationOperation::SearchSubKeyAlgo(
      "cv25519", kRpgpChannelForUnitTest);
  ASSERT_TRUE(found);
  params->SetAlgo(algo);
  params->SetNonExpired(true);
  params->SetNonPassPhrase(true);

  ClearRpgpPasswordCache();
  InstallPassphraseScript(
      {.unlock_default = "always-wrong", .fresh = kNewPassphrase});

  auto [err, data_object] =
      KeyGenerationOperation::GetInstance(kRpgpChannelForUnitTest)
          .GenerateSubkeySync(key, params);
  RestoreDefaultPassphraseFetcher();

  EXPECT_EQ(err.code, GFErrorCode::kBAD_PASSPHRASE);
}

// A key edit refused for a wrong passphrase must say why; GPG_ERR_CANCELED or
// "General error" would misstate what happened.
TEST_F(RpgpCoreTest, CoreSetExpireReportsBadPassphraseTest) {
  auto key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                 .GetKeyPtr(kFixtureKeyFpr);
  ASSERT_TRUE(key != nullptr);

  ClearRpgpPasswordCache();
  InstallPassphraseScript({.unlock_default = "always-wrong"});

  auto err =
      KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest)
          .SetExpire(key, {}, QDateTime::currentDateTimeUtc().addYears(1));
  RestoreDefaultPassphraseFetcher();

  // A wrong passphrase is reported as one, not as a general error, a
  // cancel, or the invalid input the failed re-signing would produce.
  EXPECT_EQ(err.code, GFErrorCode::kBAD_PASSPHRASE);

  // The refused edit left the key in place.
  GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest).FlushKeyCache();
  EXPECT_TRUE(GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                  .GetKeyPtr(kFixtureKeyFpr) != nullptr);
}

namespace {

// The certifications one signer made on a user ID, as rPGP lists them.
auto RpgpCertificationsBy(const GpgKeyPtr& key, const QString& uid,
                          const GpgKeyPtr& signer) -> QList<GpgKeySignature> {
  QList<GpgKeySignature> found;
  const auto listed =
      KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest)
          .ListCertifications(key);
  for (const auto& sig : listed.value(uid)) {
    if (sig.GetKeyID().compare(signer->ID(), Qt::CaseInsensitive) == 0) {
      found.push_back(sig);
    }
  }
  return found;
}

auto CertifySync(const GpgKeyPtr& target, const GpgKeyPtr& signer,
                 const std::optional<QDateTime>& expires = std::nullopt)
    -> GFError {
  auto [err, _] = KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest)
                      .SignKeySync(target, {signer}, QString{}, expires);
  return err;
}

}  // namespace

// A target whose secret is held is edited as its secret block: certifying it
// must not turn it into a public key.
TEST_F(RpgpCoreTest, CoreCertifyKeepsTheTargetSecretTest) {
  auto target =
      GenerateRpgpKeyWithVersion(4, "cert-secret@gpgfrontend.bktus.com");
  auto signer =
      GenerateRpgpKeyWithVersion(4, "cert-signer@gpgfrontend.bktus.com");
  ASSERT_TRUE(target != nullptr && signer != nullptr);
  ASSERT_TRUE(target->IsPrivateKey());

  ASSERT_TRUE(CertifySync(target, signer).Ok());

  target = ReloadKey(target->Fingerprint());
  ASSERT_TRUE(target != nullptr);
  EXPECT_TRUE(target->IsPrivateKey());
  EXPECT_TRUE(target->IsHasMasterKey());
  const auto sigs =
      RpgpCertificationsBy(target, target->UIDs().front().GetUID(), signer);
  ASSERT_EQ(sigs.size(), 1);
  EXPECT_FALSE(sigs.front().IsInvalid());
  EXPECT_EQ(sigs.front().GetEmail(), "cert-signer@gpgfrontend.bktus.com");

  auto& op = KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest);
  op.DeleteKey(target);
  op.DeleteKey(signer);
}

// Certifying someone else's key, of which only the public key is here, is
// the common case; the key stays public.
TEST_F(RpgpCoreTest, CoreCertifyAPublicOnlyKeyTest) {
  auto target =
      GenerateRpgpKeyWithVersion(4, "cert-public@gpgfrontend.bktus.com");
  auto signer =
      GenerateRpgpKeyWithVersion(4, "cert-signer@gpgfrontend.bktus.com");
  ASSERT_TRUE(target != nullptr && signer != nullptr);
  const auto fpr = target->Fingerprint();

  auto& io = KeyImportExportOperation::GetInstance(kRpgpChannelForUnitTest);
  auto [export_err, public_block] = io.ExportKey(target, false, true, false);
  ASSERT_TRUE(export_err.Ok());
  auto& op = KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest);
  ASSERT_TRUE(op.DeleteKey(target));
  ASSERT_TRUE(io.ImportKey(public_block) != nullptr);
  target = ReloadKey(fpr);
  ASSERT_TRUE(target != nullptr);
  ASSERT_FALSE(target->IsPrivateKey());

  ASSERT_TRUE(CertifySync(target, signer).Ok());

  target = ReloadKey(fpr);
  ASSERT_TRUE(target != nullptr);
  EXPECT_FALSE(target->IsPrivateKey());
  const auto sigs =
      RpgpCertificationsBy(target, target->UIDs().front().GetUID(), signer);
  ASSERT_EQ(sigs.size(), 1);
  EXPECT_FALSE(sigs.front().IsInvalid());

  op.DeleteKey(target);
  op.DeleteKey(signer);
}

// Certifying again, a second later, with a new expiry replaces the old
// certification: only the newest from one signer is listed.
TEST_F(RpgpCoreTest, CoreRecertifySupersedesTest) {
  auto target =
      GenerateRpgpKeyWithVersion(6, "recert-target@gpgfrontend.bktus.com");
  auto signer =
      GenerateRpgpKeyWithVersion(6, "recert-signer@gpgfrontend.bktus.com");
  ASSERT_TRUE(target != nullptr && signer != nullptr);

  const auto now = QDateTime::currentDateTime();
  ASSERT_TRUE(CertifySync(target, signer, now.addYears(1)).Ok());
  // Certifications are dated to the second, and one made in the same second
  // as the last would leave two equally new ones.
  std::this_thread::sleep_for(std::chrono::milliseconds(1100));
  target = ReloadKey(target->Fingerprint());
  ASSERT_TRUE(target != nullptr);
  ASSERT_TRUE(CertifySync(target, signer, now.addYears(2)).Ok());

  target = ReloadKey(target->Fingerprint());
  ASSERT_TRUE(target != nullptr);
  const auto sigs =
      RpgpCertificationsBy(target, target->UIDs().front().GetUID(), signer);
  ASSERT_EQ(sigs.size(), 1);
  EXPECT_FALSE(sigs.front().IsInvalid());
  EXPECT_LT(std::llabs(sigs.front().GetExpireTime().secsTo(now.addYears(2))),
            120);

  auto& op = KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest);
  op.DeleteKey(target);
  op.DeleteKey(signer);
}

// A certification's version is its signer's, and OpenPGP programs take on a
// key only signatures of the key's own version.
TEST_F(RpgpCoreTest, CoreCertifyNeedsTheSameKeyVersionTest) {
  auto v4 = GenerateRpgpKeyWithVersion(4, "cert-v4@gpgfrontend.bktus.com");
  auto v6 = GenerateRpgpKeyWithVersion(6, "cert-v6@gpgfrontend.bktus.com");
  auto v6_signer =
      GenerateRpgpKeyWithVersion(6, "cert-v6-signer@gpgfrontend.bktus.com");
  ASSERT_TRUE(v4 != nullptr && v6 != nullptr && v6_signer != nullptr);

  EXPECT_EQ(CertifySync(v6, v4).code, GFErrorCode::kNOT_SUPPORTED);
  EXPECT_EQ(CertifySync(v4, v6).code, GFErrorCode::kNOT_SUPPORTED);
  ASSERT_TRUE(CertifySync(v6, v6_signer).Ok());

  v6 = ReloadKey(v6->Fingerprint());
  ASSERT_TRUE(v6 != nullptr);
  const auto uid = v6->UIDs().front().GetUID();
  EXPECT_TRUE(RpgpCertificationsBy(v6, uid, v4).isEmpty());
  const auto sigs = RpgpCertificationsBy(v6, uid, v6_signer);
  ASSERT_EQ(sigs.size(), 1);
  EXPECT_FALSE(sigs.front().IsInvalid());

  auto& op = KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest);
  op.DeleteKey(v4);
  op.DeleteKey(v6);
  op.DeleteKey(v6_signer);
}

// A wrong passphrase for the certifying key is told as one and certifies
// nothing; the right one then works.
TEST_F(RpgpCoreTest, CoreCertifyReportsBadPassphraseTest) {
  auto signer = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                    .GetKeyPtr(kFixtureKeyFpr);
  auto target =
      GenerateRpgpKeyWithVersion(4, "cert-pass@gpgfrontend.bktus.com");
  ASSERT_TRUE(signer != nullptr && target != nullptr);
  const auto uid = target->UIDs().front().GetUID();

  ClearRpgpPasswordCache();
  InstallPassphraseScript({.unlock_default = "always-wrong"});
  const auto wrong = CertifySync(target, signer);
  RestoreDefaultPassphraseFetcher();
  EXPECT_EQ(wrong.code, GFErrorCode::kBAD_PASSPHRASE);

  target = ReloadKey(target->Fingerprint());
  ASSERT_TRUE(target != nullptr);
  EXPECT_TRUE(RpgpCertificationsBy(target, uid, signer).isEmpty());

  ClearRpgpPasswordCache();
  ASSERT_TRUE(CertifySync(target, signer).Ok());
  target = ReloadKey(target->Fingerprint());
  ASSERT_TRUE(target != nullptr);
  EXPECT_EQ(RpgpCertificationsBy(target, uid, signer).size(), 1);

  KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest)
      .DeleteKey(target);
}

// A certification whose signer is not here is listed, unverified, as from a
// missing key, not dropped and not called bad.
TEST_F(RpgpCoreTest, CoreCertificationWithoutItsSignerTest) {
  auto target =
      GenerateRpgpKeyWithVersion(4, "cert-orphan@gpgfrontend.bktus.com");
  auto signer =
      GenerateRpgpKeyWithVersion(4, "cert-gone-signer@gpgfrontend.bktus.com");
  ASSERT_TRUE(target != nullptr && signer != nullptr);
  ASSERT_TRUE(CertifySync(target, signer).Ok());

  auto& op = KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest);
  ASSERT_TRUE(op.DeleteKey(signer));
  target = ReloadKey(target->Fingerprint());
  ASSERT_TRUE(target != nullptr);

  const auto sigs =
      RpgpCertificationsBy(target, target->UIDs().front().GetUID(), signer);
  ASSERT_EQ(sigs.size(), 1);
  EXPECT_EQ(sigs.front().GetStatus().code, GFErrorCode::kNO_PUBLIC_KEY);
  EXPECT_FALSE(sigs.front().IsInvalid());
  EXPECT_TRUE(sigs.front().GetEmail().isEmpty());
  // Still what to look the signer up by.
  EXPECT_EQ(sigs.front().GetFingerprint().toUpper(),
            signer->Fingerprint().toUpper());

  op.DeleteKey(target);
}

// The fixture's keyring directories are fresh and empty, one per call.
TEST(FixtureSupportTest, EveryFixtureKeyringDirIsNewAndEmpty) {
  const auto first = MakeFixtureKeyringDir();
  const auto second = MakeFixtureKeyringDir();
  ASSERT_FALSE(first.isEmpty());
  ASSERT_FALSE(second.isEmpty());
  EXPECT_NE(first, second);
  for (const auto& path : {first, second}) {
    const QDir dir(path);
    EXPECT_TRUE(dir.exists()) << path.toStdString();
    EXPECT_TRUE(dir.isEmpty()) << path.toStdString();
    EXPECT_TRUE(path.startsWith(QDir(QDir::tempPath()).canonicalPath()));
  }
}

// The shared fixture import says which keys it brought in, and a fixture that
// has no keys fails instead of setting up an empty keyring.
TEST_F(RpgpCoreTest, TheFixtureImportSaysWhatItImported) {
  const auto imported =
      ImportFixtureKeys(u":/test/rpgp_keys"_s, kRpgpChannelForUnitTest);
  ASSERT_TRUE(imported.has_value());
  EXPECT_TRUE(imported->contains(QString::fromLatin1(kFixtureKeyFpr)));

  EXPECT_FALSE(
      ImportFixtureKeys(u":/test/no_such_fixture"_s, kRpgpChannelForUnitTest)
          .has_value());
}

}  // namespace GpgFrontend::Test
