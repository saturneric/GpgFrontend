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

#include <QTemporaryDir>
#include <algorithm>
#include <atomic>
#include <mutex>
#include <thread>

#include "RpgpCoreTest.h"
#include "core/GFCoreRust.h"
#include "core/function/GFKeyDatabase.h"
#include "core/function/SettingCatalog.h"
#include "core/function/openpgp/AbstractKeyRepository.h"
#include "core/function/openpgp/FileCryptoOperation.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/KeyGenerationOperation.h"
#include "core/function/openpgp/KeyGroupRepository.h"
#include "core/function/openpgp/KeyImportExportOperation.h"
#include "core/function/openpgp/KeyManagementOperation.h"
#include "core/function/openpgp/KeyNoteRepository.h"
#include "core/function/openpgp/MessageCryptoOperation.h"
#include "core/function/openpgp/OpenPGPContext.h"
#include "core/function/rpgp/EncryptSignAttribution.h"
#include "core/function/rpgp/PasswordFetcher.h"
#include "core/function/rpgp/RpgpContext.h"
#include "core/model/GpgDecryptResult.h"
#include "core/model/GpgEncryptResult.h"
#include "core/model/GpgGenerateKeyResult.h"
#include "core/model/GpgKeyGenerateInfo.h"
#include "core/model/GpgKeyGroup.h"
#include "core/model/GpgSignResult.h"
#include "core/model/GpgVerifyResult.h"
#include "core/utils/AsyncUtils.h"
#include "core/utils/CommonUtils.h"
#include "core/utils/GpgUtils.h"
#include "core/utils/IOUtils.h"
#include "core/utils/RustUtils.h"
#include "shell/present/KeyPresentation.h"
#include "shell/result_analyse/GpgDecryptResultAnalyse.h"
#include "shell/result_analyse/GpgEncryptResultAnalyse.h"
#include "shell/result_analyse/GpgSignResultAnalyse.h"
#include "shell/result_analyse/GpgVerifyResultAnalyse.h"
#include "shell/rules/RecipientRules.h"

namespace GpgFrontend::Test {

TEST_F(RpgpCoreTest, CoreEncryptDecryptTest) {
  auto encrypt_key =
      GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
          .GetPubkeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(encrypt_key != nullptr);

  auto buffer = GFBuffer(QString("Hello RPGP!"));

  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptSync({encrypt_key}, buffer, true);

  ASSERT_TRUE(err.Ok());
  ASSERT_TRUE((data_object->Check<GpgEncryptResult, GFBuffer>()));

  auto result = ExtractParams<GpgEncryptResult>(data_object, 0);
  auto encr_out_buffer = ExtractParams<GFBuffer>(data_object, 1);

  ASSERT_FALSE(encr_out_buffer.Empty());
  ASSERT_TRUE(result.InvalidRecipients().empty());

  auto [err_0, data_object_0] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .DecryptSync(encr_out_buffer);

  ASSERT_TRUE(err_0.Ok());
  ASSERT_TRUE((data_object_0->Check<GpgDecryptResult, GFBuffer>()));

  auto decr_result = ExtractParams<GpgDecryptResult>(data_object_0, 0);
  auto decr_out_buffer = ExtractParams<GFBuffer>(data_object_0, 1);

  ASSERT_FALSE(decr_result.Recipients().empty());
  ASSERT_EQ(decr_out_buffer, buffer);
}

TEST_F(RpgpCoreTest, CoreEncryptReportsActualRecipientSubKeyTest) {
  auto encrypt_key =
      GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
          .GetPubkeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(encrypt_key != nullptr);

  auto buffer = GFBuffer(QString("Hello RPGP!"));

  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptSync({encrypt_key}, buffer, true);
  ASSERT_TRUE(err.Ok());
  ASSERT_TRUE((data_object->Check<GpgEncryptResult, GFBuffer>()));

  auto encr_result = ExtractParams<GpgEncryptResult>(data_object, 0);
  auto encr_out_buffer = ExtractParams<GFBuffer>(data_object, 1);

  // The engine must report the subkey it actually encrypted to, not the
  // certify-only primary key (BDB8BB6BDDFA8497).
  auto recipients = encr_result.Recipients();
  ASSERT_EQ(recipients.size(), 1);
  EXPECT_FALSE(recipients.front().keyid.isEmpty());
  EXPECT_FALSE(recipients.front().pubkey_algo.isEmpty());
  EXPECT_NE(recipients.front().keyid, QString("BDB8BB6BDDFA8497"));

  // The reported recipient subkey must match what decryption reads from the
  // PKESK packets of the produced ciphertext.
  auto [err_0, data_object_0] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .DecryptSync(encr_out_buffer);
  ASSERT_TRUE(err_0.Ok());

  auto decr_result = ExtractParams<GpgDecryptResult>(data_object_0, 0);
  ASSERT_FALSE(decr_result.Recipients().empty());
  EXPECT_EQ(recipients.front().keyid, decr_result.Recipients().front().keyid);
}

namespace {

// Locate the fixture key's first usable (non-cert, non-revoked) encryption
// subkey; returns its fingerprint + key id, or empty strings if none.
auto FindEncryptionSubkey(const GpgAbstractKeyPtr& key)
    -> std::pair<QString, QString> {
  auto gpg_key = qSharedPointerDynamicCast<GpgKey>(key);
  if (gpg_key == nullptr) return {};
  // The one the engine picks on its own: the newest usable encryption
  // subkey, the later one on a tie.
  std::pair<QString, QString> found;
  QDateTime newest;
  for (const auto& s : gpg_key->SubKeys()) {
    if (s.IsHasCertCap() || !s.IsHasEncrCap() || s.IsRevoked() ||
        s.IsExpired()) {
      continue;
    }
    if (found.first.isEmpty() || s.CreationTime() >= newest) {
      found = {s.Fingerprint(), s.ID()};
      newest = s.CreationTime();
    }
  }
  return found;
}

}  // namespace

TEST_F(RpgpCoreTest, CoreEncryptHonorsPinnedSubkeyTest) {
  // Pin a specific encryption subkey via the "<fpr>!" marker and confirm the
  // engine encrypts to exactly that subkey.
  auto base = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                  .GetPubkeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(base != nullptr);

  auto [sub_fpr, sub_keyid] = FindEncryptionSubkey(base);
  ASSERT_FALSE(sub_fpr.isEmpty());

  auto pinned = AbstractKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                    .GetKey(sub_fpr + "!");
  ASSERT_TRUE(pinned != nullptr);

  auto buffer = GFBuffer(QString("Hello RPGP!"));
  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptSync({pinned}, buffer, true);
  ASSERT_TRUE(err.Ok());
  ASSERT_TRUE((data_object->Check<GpgEncryptResult, GFBuffer>()));

  auto result = ExtractParams<GpgEncryptResult>(data_object, 0);
  ASSERT_EQ(result.Recipients().size(), 1);
  EXPECT_EQ(result.Recipients().front().keyid, sub_keyid);

  // The ciphertext must round-trip.
  auto encr_out_buffer = ExtractParams<GFBuffer>(data_object, 1);
  auto [err_0, data_object_0] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .DecryptSync(encr_out_buffer);
  ASSERT_TRUE(err_0.Ok());
  auto decr_out_buffer = ExtractParams<GFBuffer>(data_object_0, 1);
  EXPECT_EQ(decr_out_buffer, buffer);
}

TEST_F(RpgpCoreTest, CoreEncryptSkipsRevokedSubkeyTest) {
  auto& repo = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest);
  auto key = repo.GetKeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(key != nullptr);

  auto [sub_fpr, sub_keyid] = FindEncryptionSubkey(key);
  ASSERT_FALSE(sub_keyid.isEmpty());

  // Baseline: with the subkey valid, encryption selects it.
  {
    auto [err, dobj] =
        MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
            .EncryptSync(
                {repo.GetPubkeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497")},
                GFBuffer(QString("hi")), true);
    ASSERT_TRUE(err.Ok());
    auto r = ExtractParams<GpgEncryptResult>(dobj, 0);
    ASSERT_EQ(r.Recipients().size(), 1);
    EXPECT_EQ(r.Recipients().front().keyid, sub_keyid);
  }

  // Revoke that encryption subkey.
  int idx = -1;
  auto s_keys = key->SubKeys();
  for (int i = 0; i < s_keys.size(); ++i) {
    if (s_keys[i].ID() == sub_keyid) {
      idx = i;
      break;
    }
  }
  ASSERT_GE(idx, 0);
  ASSERT_TRUE(KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest)
                  .RevokeSubkey(key, idx, 0, QString("Test revocation")));
  repo.FlushKeyCache();

  // The revoked subkey must never be used as a recipient. The key carries
  // other, still valid encryption subkeys, so encryption succeeds and picks
  // exactly one of them.
  auto pub = repo.GetPubkeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(pub != nullptr);

  QStringList usable_encr_keyids;
  for (const auto& s_key : pub->SubKeys()) {
    if (s_key.IsHasEncrCap() && !s_key.IsRevoked()) {
      usable_encr_keyids.append(s_key.ID());
    }
  }
  ASSERT_FALSE(usable_encr_keyids.isEmpty());
  ASSERT_FALSE(usable_encr_keyids.contains(sub_keyid));

  auto [err2, dobj2] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptSync({pub}, GFBuffer(QString("hi")), true);
  ASSERT_TRUE(err2.Ok());
  ASSERT_TRUE((dobj2->Check<GpgEncryptResult, GFBuffer>()));

  auto r2 = ExtractParams<GpgEncryptResult>(dobj2, 0);
  EXPECT_TRUE(r2.InvalidRecipients().empty());
  ASSERT_EQ(r2.Recipients().size(), 1);
  EXPECT_NE(r2.Recipients().front().keyid, sub_keyid);
  EXPECT_TRUE(usable_encr_keyids.contains(r2.Recipients().front().keyid))
      << r2.Recipients().front().keyid.toStdString();
}

TEST_F(RpgpCoreTest, CoreEncryptRejectsPinnedRevokedSubkeyTest) {
  auto& repo = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest);
  auto key = repo.GetKeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(key != nullptr);

  auto [sub_fpr, sub_keyid] = FindEncryptionSubkey(key);
  ASSERT_FALSE(sub_fpr.isEmpty());

  int idx = -1;
  auto s_keys = key->SubKeys();
  for (int i = 0; i < s_keys.size(); ++i) {
    if (s_keys[i].ID() == sub_keyid) {
      idx = i;
      break;
    }
  }
  ASSERT_GE(idx, 0);
  ASSERT_TRUE(KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest)
                  .RevokeSubkey(key, idx, 0, QString("Test revocation")));
  repo.FlushKeyCache();

  // Pinning the now-revoked subkey must be rejected, not honored.
  auto pinned = AbstractKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                    .GetKey(sub_fpr + "!");
  ASSERT_TRUE(pinned != nullptr);

  auto [err, dobj] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptSync({pinned}, GFBuffer(QString("hi")), true);

  // No usable recipient: an unusable key, named with its reason, not bad
  // input. Nothing is encrypted.
  EXPECT_EQ(err.code, GFErrorCode::kUNUSABLE_PUBLIC_KEY);
  ASSERT_TRUE((dobj->Check<GpgEncryptResult, GFBuffer>()));
  EXPECT_EQ(ExtractParams<GpgEncryptResult>(dobj, 0).InvalidRecipients().size(),
            1);
  auto r = ExtractParams<GpgEncryptResult>(dobj, 0);
  EXPECT_TRUE(r.Recipients().empty());
  EXPECT_TRUE(ExtractParams<GFBuffer>(dobj, 1).Empty());
}

TEST_F(RpgpCoreTest, CoreDecryptInvalidDataReportsDetailTest) {
  // Feed data that is not an OpenPGP message at all. The rPGP engine must fail
  // and, unlike a bare status code, expose a human-readable detail so the user
  // learns *why* it failed (mirroring GnuPG's gpg_strerror precision).
  auto garbage = GFBuffer(QString("this is definitely not an OpenPGP message"));

  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .DecryptSync(garbage);

  ASSERT_FALSE(err.Ok());
  ASSERT_TRUE((data_object->Check<GpgDecryptResult, GFBuffer>()));

  auto decr_result = ExtractParams<GpgDecryptResult>(data_object, 0);
  ASSERT_FALSE(decr_result.ErrorDetail().isEmpty());
}

TEST_F(RpgpCoreTest, CoreEncryptSymmetricDecryptTest) {
  auto encrypt_text = GFBuffer(QString("Hello RPGP Symmetric!"));
  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptSymmetricSync(encrypt_text, true);

  ASSERT_TRUE(err.Ok());
  ASSERT_TRUE((data_object->Check<GpgEncryptResult, GFBuffer>()));
  auto encr_result = ExtractParams<GpgEncryptResult>(data_object, 0);
  auto encr_out_buffer = ExtractParams<GFBuffer>(data_object, 1);
  ASSERT_TRUE(encr_result.InvalidRecipients().empty());

  auto [err_0, data_object_0] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .DecryptSync(encr_out_buffer);

  ASSERT_TRUE(err_0.Ok());
  ASSERT_TRUE((data_object_0->Check<GpgDecryptResult, GFBuffer>()));
  auto decr_result = ExtractParams<GpgDecryptResult>(data_object_0, 0);
  auto decr_out_buffer = ExtractParams<GFBuffer>(data_object_0, 1);

  ASSERT_TRUE(decr_result.Recipients().empty());
  ASSERT_EQ(decr_out_buffer, encrypt_text);
}

TEST_F(RpgpCoreTest, CoreArgon2ProfileResolvesToRfc9106Parameters) {
  // RFC 9106 section 4 first recommendation: t=1, p=4, m=2^21 KiB (2 GiB).
  auto high = RpgpArgon2ParamsOfProfile(kRpgpArgon2ProfileHighMemory);
  ASSERT_EQ(high.t, 1);
  ASSERT_EQ(high.p, 4);
  ASSERT_EQ(high.m_enc, 21);

  // Second recommendation: t=3, p=4, m=2^16 KiB (64 MiB).
  auto low = RpgpArgon2ParamsOfProfile(kRpgpArgon2ProfileLowMemory);
  ASSERT_EQ(low.t, 3);
  ASSERT_EQ(low.p, 4);
  ASSERT_EQ(low.m_enc, 16);

  // An unrecognised or absent token must never silently weaken the
  // derivation, so it resolves to the stronger of the two.
  for (const auto& unknown : {QString(""), QString("rfc9106_third")}) {
    auto params = RpgpArgon2ParamsOfProfile(unknown);
    ASSERT_EQ(params.t, high.t);
    ASSERT_EQ(params.p, high.p);
    ASSERT_EQ(params.m_enc, high.m_enc);
  }
}

TEST_F(RpgpCoreTest, CacheMaxTimeIsNeverShorterThanTheIdleTime) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  QSettings settings(dir.filePath(u"settings.ini"_s), QSettings::IniFormat);

  SettingItems::kPasswordCacheTtl.Write(settings, qint64{1200});
  SettingItems::kPasswordCacheMaxTtl.Write(settings, qint64{600});
  ApplyRpgpPasswordCacheSettings(settings);
  const auto raised = SettingItems::kPasswordCacheMaxTtl.Read(settings);

  SettingItems::kPasswordCacheMaxTtl.Write(settings, qint64{3600});
  ApplyRpgpPasswordCacheSettings(settings);
  const auto kept = SettingItems::kPasswordCacheMaxTtl.Read(settings);

  // Process-wide: put the defaults back before any assertion can abort.
  SetRpgpPasswordCacheTtl(
      static_cast<uint64_t>(SettingItems::kPasswordCacheTtl.Default()),
      static_cast<uint64_t>(SettingItems::kPasswordCacheMaxTtl.Default()));

  EXPECT_EQ(raised, 1200);
  EXPECT_EQ(kept, 3600);
}

TEST_F(RpgpCoreTest, CoreEncryptSymmetricLowMemoryProfileRoundTrips) {
  SetRpgpArgon2S2kParams(
      RpgpArgon2ParamsOfProfile(kRpgpArgon2ProfileLowMemory));

  auto encrypt_text = GFBuffer(QString("Hello RPGP Low Memory Argon2!"));
  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptSymmetricSync(encrypt_text, true);

  // The parameters are process-wide, so restore them before any assertion can
  // abort this test and leave them changed for the next one. Restore the
  // *test process* default, which SetupGlobalTestEnv sets to the low-memory
  // profile -- putting back the high-memory one instead would hand every
  // symmetric test that runs after this a 2 GiB derivation, which is exactly
  // the cost the test binary opts out of.
  SetRpgpArgon2S2kParams(
      RpgpArgon2ParamsOfProfile(kRpgpArgon2ProfileLowMemory));

  ASSERT_TRUE(err.Ok());
  ASSERT_TRUE((data_object->Check<GpgEncryptResult, GFBuffer>()));
  auto encr_out_buffer = ExtractParams<GFBuffer>(data_object, 1);

  auto [err_0, data_object_0] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .DecryptSync(encr_out_buffer);

  ASSERT_TRUE(err_0.Ok());
  ASSERT_TRUE((data_object_0->Check<GpgDecryptResult, GFBuffer>()));
  auto decr_out_buffer = ExtractParams<GFBuffer>(data_object_0, 1);
  ASSERT_EQ(decr_out_buffer, encrypt_text);
}

TEST_F(RpgpCoreTest, CoreSignVerifyNormalTest) {
  auto sign_key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                      .GetPubkeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(sign_key != nullptr);

  auto sign_text = GFBuffer(QString("Hello RPGP!"));

  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .SignSync({sign_key}, sign_text, GpgSignMode::kNORMAL, true);

  ASSERT_TRUE(err.Ok());
  ASSERT_TRUE((data_object->Check<GpgSignResult, GFBuffer>()));
  auto result = ExtractParams<GpgSignResult>(data_object, 0);
  auto sign_out_buffer = ExtractParams<GFBuffer>(data_object, 1);
  ASSERT_TRUE(result.InvalidSigners().empty());

  auto [err_0, data_object_0] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .VerifySync(sign_out_buffer, GFBuffer());

  ASSERT_TRUE(err_0.Ok());
  ASSERT_TRUE((data_object_0->Check<GpgVerifyResult, GFBuffer>()));
  auto verify_result = ExtractParams<GpgVerifyResult>(data_object_0, 0);
  ASSERT_FALSE(verify_result.Signatures().empty());
  ASSERT_EQ(verify_result.Signatures().at(0).GetFingerprint(),
            "575572EF0DF799AB884EC6C114C6B0B1596A2755");
}

TEST_F(RpgpCoreTest, CoreSignVerifyDetachTest) {
  auto sign_key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                      .GetPubkeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(sign_key != nullptr);
  auto sign_text = GFBuffer(QString("Hello RPGP!"));

  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .SignSync({sign_key}, sign_text, GpgSignMode::kDETACH, true);

  ASSERT_TRUE(err.Ok());
  ASSERT_TRUE((data_object->Check<GpgSignResult, GFBuffer>()));
  auto result = ExtractParams<GpgSignResult>(data_object, 0);
  auto sign_out_buffer = ExtractParams<GFBuffer>(data_object, 1);
  ASSERT_TRUE(result.InvalidSigners().empty());

  auto [err_0, data_object_0] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .VerifySync(sign_text, sign_out_buffer);

  ASSERT_TRUE(err_0.Ok());
  ASSERT_TRUE((data_object_0->Check<GpgVerifyResult, GFBuffer>()));
  auto verify_result = ExtractParams<GpgVerifyResult>(data_object_0, 0);
  ASSERT_FALSE(verify_result.Signatures().empty());
  ASSERT_EQ(verify_result.Signatures().at(0).GetFingerprint(),
            "575572EF0DF799AB884EC6C114C6B0B1596A2755");
}

TEST_F(RpgpCoreTest, CoreSignVerifyClearTest) {
  auto sign_key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                      .GetPubkeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(sign_key != nullptr);

  auto sign_text = GFBuffer(QString("Hello RPGP!"));

  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .SignSync({sign_key}, sign_text, GpgSignMode::kCLEAR, true);

  ASSERT_TRUE(err.Ok());
  ASSERT_TRUE((data_object->Check<GpgSignResult, GFBuffer>()));
  auto result = ExtractParams<GpgSignResult>(data_object, 0);
  auto sign_out_buffer = ExtractParams<GFBuffer>(data_object, 1);
  ASSERT_TRUE(result.InvalidSigners().empty());

  auto [err_0, data_object_0] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .VerifySync(sign_out_buffer, GFBuffer());

  ASSERT_TRUE(err_0.Ok());
  auto verify_result = ExtractParams<GpgVerifyResult>(data_object_0, 0);
  ASSERT_FALSE(verify_result.Signatures().empty());
  ASSERT_EQ(verify_result.Signatures().at(0).GetFingerprint(),
            "575572EF0DF799AB884EC6C114C6B0B1596A2755");
}

TEST_F(RpgpCoreTest, CoreEncryptSignDecryptVerifyTest) {
  auto encrypt_key =
      GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
          .GetPubkeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(encrypt_key != nullptr);
  auto sign_key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                      .GetKeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(sign_key != nullptr);
  auto encrypt_text = GFBuffer(QString("Hello RPGP!"));

  ASSERT_TRUE(sign_key->IsPrivateKey());
  ASSERT_TRUE(sign_key->IsHasSignCap());

  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptSignSync({encrypt_key}, {sign_key}, encrypt_text, true);

  ASSERT_TRUE(err.Ok());
  ASSERT_TRUE(
      (data_object->Check<GpgEncryptResult, GpgSignResult, GFBuffer>()));
  auto encr_result = ExtractParams<GpgEncryptResult>(data_object, 0);
  auto sign_result = ExtractParams<GpgSignResult>(data_object, 1);
  auto encr_out_buffer = ExtractParams<GFBuffer>(data_object, 2);
  ASSERT_TRUE(encr_result.InvalidRecipients().empty());
  ASSERT_TRUE(sign_result.InvalidSigners().empty());

  auto [err_0, data_object_0] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .DecryptVerifySync(encr_out_buffer);

  ASSERT_TRUE(err_0.Ok());
  ASSERT_TRUE(
      (data_object_0->Check<GpgDecryptResult, GpgVerifyResult, GFBuffer>()));
  auto decrypt_result = ExtractParams<GpgDecryptResult>(data_object_0, 0);
  auto verify_result = ExtractParams<GpgVerifyResult>(data_object_0, 1);
  auto decr_out_buffer = ExtractParams<GFBuffer>(data_object_0, 2);

  ASSERT_FALSE(decrypt_result.Recipients().empty());
  ASSERT_EQ(decr_out_buffer, encrypt_text);
  ASSERT_FALSE(verify_result.Signatures().empty());
  ASSERT_EQ(verify_result.Signatures().at(0).GetFingerprint(),
            "575572EF0DF799AB884EC6C114C6B0B1596A2755");
}

// --- Per-channel operation cancellation -------------------------------------
//
// These cases exercise the per-channel cancel mechanism: each OpenPGP context
// channel owns an independent cancel flag, so a cancel requested on one channel
// must never disturb work on another. The rPGP CancellableReader consults the
// flag for its own channel before every chunk read, aborting the operation with
// GPG_ERR_CANCELED.

// The C++ cancel bookkeeping is keyed by channel: requesting/resetting a cancel
// on one channel leaves other channels untouched.
TEST_F(RpgpCoreTest, CancelStatePerChannelIsolationTest) {
  // Start from a clean slate for both channels.
  ResetGpgOperationCancelState(kRpgpChannelForUnitTest);
  ResetGpgOperationCancelState(kGpgChannelForUnitTest);
  ASSERT_FALSE(IsGpgOperationCancelRequested(kRpgpChannelForUnitTest));
  ASSERT_FALSE(IsGpgOperationCancelRequested(kGpgChannelForUnitTest));

  // Requesting a cancel on the rPGP channel must not mark the GnuPG channel.
  RequestCancelGpgOperation(kRpgpChannelForUnitTest);
  ASSERT_TRUE(IsGpgOperationCancelRequested(kRpgpChannelForUnitTest));
  ASSERT_FALSE(IsGpgOperationCancelRequested(kGpgChannelForUnitTest));

  // Resetting that channel clears only its own flag.
  ResetGpgOperationCancelState(kRpgpChannelForUnitTest);
  ASSERT_FALSE(IsGpgOperationCancelRequested(kRpgpChannelForUnitTest));
  ASSERT_FALSE(IsGpgOperationCancelRequested(kGpgChannelForUnitTest));
}

// A cancel pending on a channel aborts an rPGP encryption on that channel, and
// resetting the flag restores normal operation.
TEST_F(RpgpCoreTest, CoreEncryptCancelTest) {
  auto encrypt_key =
      GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
          .GetPubkeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(encrypt_key != nullptr);

  auto buffer = GFBuffer(QString("Hello RPGP Cancel!"));

  // With a cancel pending on this channel, the encryption must abort.
  ResetGpgOperationCancelState(kRpgpChannelForUnitTest);
  RequestCancelGpgOperation(kRpgpChannelForUnitTest);

  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptSync({encrypt_key}, buffer, true);
  ASSERT_EQ(err.code, GFErrorCode::kCANCELED);

  // After resetting the flag, the same operation succeeds again.
  ResetGpgOperationCancelState(kRpgpChannelForUnitTest);

  auto [err_0, data_object_0] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptSync({encrypt_key}, buffer, true);
  ASSERT_TRUE(err_0.Ok());
  ASSERT_TRUE((data_object_0->Check<GpgEncryptResult, GFBuffer>()));
}

// A cancel pending on a channel aborts an rPGP signing on that channel.
TEST_F(RpgpCoreTest, CoreSignCancelTest) {
  auto sign_key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                      .GetPubkeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(sign_key != nullptr);

  auto sign_text = GFBuffer(QString("Hello RPGP Cancel!"));

  ResetGpgOperationCancelState(kRpgpChannelForUnitTest);
  RequestCancelGpgOperation(kRpgpChannelForUnitTest);

  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .SignSync({sign_key}, sign_text, GpgSignMode::kNORMAL, true);
  ASSERT_EQ(err.code, GFErrorCode::kCANCELED);

  ResetGpgOperationCancelState(kRpgpChannelForUnitTest);

  auto [err_0, data_object_0] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .SignSync({sign_key}, sign_text, GpgSignMode::kNORMAL, true);
  ASSERT_TRUE(err_0.Ok());
}

// A cancelled encrypt-and-sign must report the cancellation, not success with
// an empty ciphertext.
TEST_F(RpgpCoreTest, CoreEncryptSignCancelReportsCanceledTest) {
  auto encrypt_key =
      GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
          .GetPubkeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(encrypt_key != nullptr);
  auto sign_key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                      .GetKeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(sign_key != nullptr);

  ResetGpgOperationCancelState(kRpgpChannelForUnitTest);
  RequestCancelGpgOperation(kRpgpChannelForUnitTest);

  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptSignSync({encrypt_key}, {sign_key},
                           GFBuffer(QString("Hello RPGP Cancel!")), true);
  ResetGpgOperationCancelState(kRpgpChannelForUnitTest);

  ASSERT_EQ(err.code, GFErrorCode::kCANCELED);
}

// A cancelled symmetric encryption must report the cancellation, not a
// generic failure.
TEST_F(RpgpCoreTest, CoreEncryptSymmetricCancelReportsCanceledTest) {
  ResetGpgOperationCancelState(kRpgpChannelForUnitTest);
  RequestCancelGpgOperation(kRpgpChannelForUnitTest);

  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptSymmetricSync(GFBuffer(QString("Hello RPGP Cancel!")),
                                true);
  ResetGpgOperationCancelState(kRpgpChannelForUnitTest);

  ASSERT_EQ(err.code, GFErrorCode::kCANCELED);
}

// A cancel pending on a channel aborts an rPGP decryption on that channel.
TEST_F(RpgpCoreTest, CoreDecryptCancelTest) {
  auto encrypt_key =
      GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
          .GetPubkeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(encrypt_key != nullptr);

  auto buffer = GFBuffer(QString("Hello RPGP Cancel!"));

  // Produce a ciphertext while no cancel is pending.
  ResetGpgOperationCancelState(kRpgpChannelForUnitTest);
  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptSync({encrypt_key}, buffer, true);
  ASSERT_TRUE(err.Ok());
  auto encr_out_buffer = ExtractParams<GFBuffer>(data_object, 1);
  ASSERT_FALSE(encr_out_buffer.Empty());

  // With a cancel pending, decryption of that ciphertext must abort.
  RequestCancelGpgOperation(kRpgpChannelForUnitTest);
  auto [err_0, data_object_0] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .DecryptSync(encr_out_buffer);
  ASSERT_EQ(err_0.code, GFErrorCode::kCANCELED);

  ResetGpgOperationCancelState(kRpgpChannelForUnitTest);
}

// A cancel pending on a *different* channel must not affect an operation on the
// channel actually doing the work. This proves the Rust-side cancel map is
// keyed per channel rather than process-global.
TEST_F(RpgpCoreTest, CoreEncryptCancelOtherChannelTest) {
  auto encrypt_key =
      GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
          .GetPubkeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(encrypt_key != nullptr);

  auto buffer = GFBuffer(QString("Hello RPGP Cancel!"));

  ResetGpgOperationCancelState(kRpgpChannelForUnitTest);

  // Raise the cancel flag for an unrelated channel only (Rust side directly, to
  // avoid materialising a context for a channel we never use).
#ifdef HAS_RUST_SUPPORT
  const int other_channel = kRpgpChannelForUnitTest + 100;
  GpgFrontend::Rust::gfr_set_operation_cancelled(other_channel, true);
#endif

  // The encryption on the test channel must still succeed.
  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptSync({encrypt_key}, buffer, true);
  ASSERT_TRUE(err.Ok());
  ASSERT_TRUE((data_object->Check<GpgEncryptResult, GFBuffer>()));

  // Clean up the unrelated channel's flag.
#ifdef HAS_RUST_SUPPORT
  GpgFrontend::Rust::gfr_set_operation_cancelled(other_channel, false);
#endif
}

// Regression: rPGP-backed results carry no native gpgme_*_result handle; their
// data lives in the Gpg*Result model instead. The result analysers must read
// that engine-agnostic model so a successful operation is reported as success.
// Previously the EML flow analysed a null gpgme handle and surfaced a perfectly
// good sign/verify as "failed" (status -1). These analysers are exactly what
// the SDK's analyse-by-capsule path drives, so a non-negative status here is
// the guarantee that path relies on.
TEST_F(RpgpCoreTest, CoreSignVerifyResultAnalyseEngineAgnosticTest) {
  auto sign_key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                      .GetPubkeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(sign_key != nullptr);

  auto sign_text = GFBuffer(QString("Hello RPGP!"));

  // PGP/MIME (and therefore the EML flow this fixes) uses a detached signature,
  // so exercise detached sign + verify here.
  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .SignSync({sign_key}, sign_text, GpgSignMode::kDETACH, true);
  ASSERT_TRUE(err.Ok());
  auto sign_result = ExtractParams<GpgSignResult>(data_object, 0);
  auto sign_out_buffer = ExtractParams<GFBuffer>(data_object, 1);

  GpgSignResultAnalyse sign_analyse{kRpgpChannelForUnitTest, err, sign_result};
  sign_analyse.Analyse();
  EXPECT_GT(sign_analyse.GetStatus(), 0);
  EXPECT_FALSE(sign_analyse.GetResultReport().isEmpty());

  auto [err_0, data_object_0] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .VerifySync(sign_text, sign_out_buffer);
  ASSERT_TRUE(err_0.Ok());
  auto verify_result = ExtractParams<GpgVerifyResult>(data_object_0, 0);

  GpgVerifyResultAnalyse verify_analyse{kRpgpChannelForUnitTest, err_0,
                                        verify_result};
  verify_analyse.Analyse();
  // A good signature must never be reported as a failure (-1).
  EXPECT_GE(verify_analyse.GetStatus(), 0);
  EXPECT_FALSE(verify_analyse.GetResultReport().isEmpty());
}

TEST_F(RpgpCoreTest, CoreEncryptDecryptResultAnalyseEngineAgnosticTest) {
  auto encrypt_key =
      GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
          .GetPubkeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(encrypt_key != nullptr);

  auto buffer = GFBuffer(QString("Hello RPGP!"));

  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptSync({encrypt_key}, buffer, true);
  ASSERT_TRUE(err.Ok());
  auto encr_result = ExtractParams<GpgEncryptResult>(data_object, 0);
  auto encr_out_buffer = ExtractParams<GFBuffer>(data_object, 1);

  GpgEncryptResultAnalyse encr_analyse{kRpgpChannelForUnitTest, err,
                                       encr_result};
  encr_analyse.Analyse();
  EXPECT_GT(encr_analyse.GetStatus(), 0);
  EXPECT_FALSE(encr_analyse.GetResultReport().isEmpty());

  auto [err_0, data_object_0] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .DecryptSync(encr_out_buffer);
  ASSERT_TRUE(err_0.Ok());
  auto decr_result = ExtractParams<GpgDecryptResult>(data_object_0, 0);

  GpgDecryptResultAnalyse decr_analyse{kRpgpChannelForUnitTest, err_0,
                                       decr_result};
  decr_analyse.Analyse();
  // A good decryption must never be reported as a failure (-1).
  EXPECT_GE(decr_analyse.GetStatus(), 0);
  EXPECT_FALSE(decr_analyse.GetResultReport().isEmpty());
}

// An RSA-1024 key, generated once with GnuPG 2.4 (unprotected). RFC 9580
// §12.4: "MUST NOT encrypt, sign, or verify using RSA keys of a size less than
// 2048 bits." The engine refuses to sign with it, and the GUI must learn why.
constexpr const char* kRsa1024Secret = R"(-----BEGIN PGP PRIVATE KEY BLOCK-----

lQHYBGrX0zUBBADD3X9GN8IMYaJYs82kNaX/i09AInAqPcyGzmuWajHGFrQcrv9+
QY1XVYJBywQmBMZfTyYQbKtLuF+Gd+2Cblr7W1pM4xqaCzSx3TeVkzCpWVeSj2gq
X8n1YbrhqJqKRzEE5EY1Cht5hXlnSiWvY2beZWUkijkI6kU23ogR1R4aJwARAQAB
AAP/VRR+GM5XqHEwyD8ycMYtGVg2ULGk73Rwx44bBfeTL2zlSCBsMzfeYbVvI41A
fBNO6E/FRRUvQ3EPbaXiseml8w1w+bVpPFsj6QbBbQMAvlzLRKRw/CM76HTttHHa
APX4ibwSdx50oUBazPhlqySyHma/PQ5Wo19fMfkPx/hjY8ECAMPtlr3WA3qqUt8P
3hOJqSLjmC4kwgTgLrCQ9H4g3LN/i8FWr2AeQKt9tF3Ro7BJveP468Oe9N7u+hGy
aA0IYukCAP/q+X8PHto0gjg5mJir/QiTjAajxEHOOcoJJSzva1HtHUyNJp9YHxaF
ReeXrIBP/zmu8sN5p1w19crplNhryo8CAO6cIgZwvLbaEv9jiYMV9eTi+VF9+A7X
WHMPhMx048TenPoeCn65tf9mxOL4n0lHsXsgGpJYD2paoezsCVe4+A6k+7QfUlNB
IDEwMjQgPHJzYTEwMjRAdGVzdC5leGFtcGxlPojOBBMBCgA4FiEE3k5RkBwVhBtJ
p57+cdGo3WXK0LoFAmrX0zUCGwMFCwkIBwIGFQoJCAsCBBYCAwECHgECF4AACgkQ
cdGo3WXK0LonVgQAv8cQl3rgP2ufnINqEqpUGzE0AGrRNDaTUfOvokKD3MNPGYol
A3Ga3W3TSWMM3+iFUuw66/iXGKMpkDhpAi1htTwi31R7H3uCA0fK9CiyepKOzQya
LIw1mWLtrArMB53aWTVLn0z0pQK4/kAQkFOkuJBjvut8ds/MLgX5qdnwR/ydAdgE
atfTNQEEAJnicjBprzlo+YXYJoNojlvnKxuC2VEyq98QzrMzOtcAGVi7luYCf9IC
7kwKPKgWSutxW17w3laP2X2nFzGygwTBZLENnBF1+OHQf8phV5jCYTeHUloxXcII
gKrQcQrbIJsYVZ+eUuZktYCoHqNW0aIwMl2wNsgbTwkYgZ5e0SyJABEBAAEAA/0R
nStf4kD1y8+/48Foyjd9SoUTJZOVaTzmEAjw1xzVjkPYdcRseH3D/qTjHErcHI0f
zP5d7Cku9FE7Qjxz6lB3tezzDY+xXHmccB7veUFmNH0QI/toyMp0tgUpwxXidZ+K
PJwoXVGdQkCvp6FL8IvIFF0ZNbUiJ9th7wOYFzJpzwIAwS5XrUM0VMzUhZ/RDI9k
pWFOlh4drSqCPDvbgUNFwO5EugfXgsnfiropEg0o/Gtt19QW22zRWC/qIe3iwAFk
ZwIAy+zOptgXDbiNwPlYAjegwkPisg0eSmG2Xw0bD8imzDezNFTy+KRBz0A6yin+
1myqyxhziyY2aJDJU4UJsR7RjwIAhrKxzr+JUIRTh/8LV5j+aYfVvzoMpNioPq45
b00ZSQpl5O7Yqc6Lo3puaCc/ExMATssxr486s4qsK5m/lNEszJ6YiLYEGAEKACAW
IQTeTlGQHBWEG0mnnv5x0ajdZcrQugUCatfTNQIbDAAKCRBx0ajdZcrQuonoA/9Y
xZ2RD21yzuAC5i2j+yyyqL/d1dwAAdbWXpha0dlPbvELHMUCZO9CXuku4kO+ye/L
sXEz2yrRo+4pNpIx9aVIxpu+BoVtMweoFb6XOgQwhm1mCywXRuqUImYCRlrI0WYB
kNl6eEN+fsTGbm+i2S1SGleCuh6yLEONt4TkhMjYIg==
=u2L9
-----END PGP PRIVATE KEY BLOCK-----)";
constexpr const char* kRsa1024Fpr = "DE4E51901C15841B49A79EFE71D1A8DD65CAD0BA";

TEST_F(RpgpCoreTest, CoreSignWithRsaUnder2048BitsIsUnusableTest) {
  auto info = KeyImportExportOperation::GetInstance(kRpgpChannelForUnitTest)
                  .ImportKey(GFBuffer(QString::fromLatin1(kRsa1024Secret)));
  ASSERT_TRUE(info != nullptr);
  AbstractKeyRepository::GetInstance(kRpgpChannelForUnitTest).FlushCache();
  AbstractKeyRepository::GetInstance(kRpgpChannelForUnitTest).Fetch();

  auto key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                 .GetKeyPtr(kRsa1024Fpr);
  ASSERT_TRUE(key != nullptr);

  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .SignSync({key}, GFBuffer(QString("rsa 1024")), GpgSignMode::kDETACH,
                    true);
  EXPECT_EQ(err.code, GFErrorCode::kUNUSABLE_SECRET_KEY);
}

// The engine header is generated at build time; a build tree that links an
// engine built from other sources would read every result struct at the wrong
// offsets. Each type the header lays out must match the linked engine.
TEST(RustEngineAbiTest, TheHeaderLaysOutTypesAsTheEngineDoes) {
  EXPECT_EQ(RustAbiLayoutMismatches(), QStringList{});
}

TEST_F(RpgpCoreTest, EngineBuildInfoTest) {
  const auto info = RustEngineBuildInfo();

  // The engine version is reported (resolved inside gf_core, which is built
  // with Rust support regardless of the test target's own definitions).
  EXPECT_FALSE(info.engine_version.isEmpty());

  // Build environment details are captured at compile time.
  EXPECT_FALSE(info.rustc_version.isEmpty());

  // The rPGP crate (pgp) must be present among the tracked dependencies.
  EXPECT_FALSE(info.dependencies.isEmpty());
  const bool has_pgp =
      std::any_of(info.dependencies.cbegin(), info.dependencies.cend(),
                  [](const auto& dep) {
                    return dep.first == "pgp" && !dep.second.isEmpty();
                  });
  EXPECT_TRUE(has_pgp);
}

namespace {

constexpr const char* kFixtureFpr = "3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497";

// A fresh, unprotected Ed25519 + Curve25519 key on the rPGP channel, for tests
// that need a key they may delete without disturbing the shared fixture.
auto GenerateThrowawayRpgpKey(const QString& email) -> GpgKeyPtr {
  auto p_params = QSharedPointer<KeyGenerateInfo>::create();
  p_params->SetName("throwaway");
  p_params->SetEmail(email);
  auto [p_found, p_algo] = KeyGenerateInfo::SearchPrimaryKeyAlgo("ed25519");
  if (!p_found) return nullptr;
  p_params->SetAlgo(p_algo);
  p_params->SetNonExpired(true);
  p_params->SetNonPassPhrase(true);
  p_params->SetKeyVersion(4);

  auto s_params = QSharedPointer<KeyGenerateInfo>::create();
  s_params->SetIsSubKey(true);
  auto [s_found, s_algo] = KeyGenerationOperation::SearchSubKeyAlgo(
      "cv25519", kRpgpChannelForUnitTest);
  if (!s_found) return nullptr;
  s_params->SetAlgo(s_algo);
  s_params->SetNonExpired(true);
  s_params->SetNonPassPhrase(true);

  auto [err, data_object] =
      KeyGenerationOperation::GetInstance(kRpgpChannelForUnitTest)
          .GenerateKeyWithSubkeySync(p_params, s_params);
  if (!err.Ok()) return nullptr;

  auto result = ExtractParams<GpgGenerateKeyResult>(data_object, 0);
  GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest).FlushKeyCache();
  return GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
      .GetKeyPtr(result.GetFingerprint());
}

// A v6 key whose encryption subkey is ML-KEM-768+X25519 (RFC 9980).
auto GeneratePostQuantumRpgpKey(const QString& email) -> GpgKeyPtr {
  auto p_params = QSharedPointer<KeyGenerateInfo>::create();
  p_params->SetName("post-quantum");
  p_params->SetEmail(email);
  auto [p_found, p_algo] = KeyGenerateInfo::SearchPrimaryKeyAlgo("ed25519");
  if (!p_found) return nullptr;
  p_params->SetAlgo(p_algo);
  p_params->SetNonExpired(true);
  p_params->SetNonPassPhrase(true);
  p_params->SetKeyVersion(6);

  auto s_params = QSharedPointer<KeyGenerateInfo>::create();
  s_params->SetIsSubKey(true);
  for (const auto& algo : KeyGenerateInfo::kHybridSubKeyAlgos) {
    if (algo.Id() != "ky768") continue;
    s_params->SetAlgo(algo);
    for (const auto& sub : algo.SubAlgos(kRpgpChannelForUnitTest)) {
      if (sub.Id() == "cv25519") s_params->SetSubAlgo(sub);
    }
  }
  if (s_params->GetAlgo().Id() != "ky768") return nullptr;
  s_params->SetNonExpired(true);
  s_params->SetNonPassPhrase(true);

  auto [err, data_object] =
      KeyGenerationOperation::GetInstance(kRpgpChannelForUnitTest)
          .GenerateKeyWithSubkeySync(p_params, s_params);
  if (!err.Ok()) return nullptr;

  auto result = ExtractParams<GpgGenerateKeyResult>(data_object, 0);
  GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest).FlushKeyCache();
  return GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
      .GetKeyPtr(result.GetFingerprint());
}

auto MakeRpgpSignature(GFSignatureStatus status) -> GFSignature {
  return GFSignature{
      .issuer_fpr = kFixtureFpr,
      .status = status,
      .created_at = 1700000000U,
      .pub_algo = "EdDSA",
      .hash_algo = "SHA256",
      .sig_type = {},
  };
}

}  // namespace

// rPGP reports invalid recipients only through the model (GetRaw() is null),
// so the analyser must read them from there: encrypting to one good and one
// unusable recipient is not a clean success.
TEST_F(RpgpCoreTest, CoreEncryptResultAnalyseShowsRpgpInvalidRecipientsTest) {
  const QString bad_fpr = "0123456789ABCDEF0123456789ABCDEF01234567";
  GFEncryptResult gf_result;
  gf_result.invalid_recipients.push_back(
      {bad_fpr, GFError::Application(GFErrorCode::kKEY_REVOKED)});

  GpgEncryptResultAnalyse analyse{kRpgpChannelForUnitTest, GFError{},
                                  GpgEncryptResult(gf_result)};
  analyse.Analyse();

  EXPECT_TRUE(analyse.GetResultReport().contains(bad_fpr))
      << analyse.GetResultReport().toStdString();
  EXPECT_TRUE(analyse.GetOpInfo().description.contains(
      "Some recipients could not be added"))
      << analyse.GetOpInfo().description.toStdString();
}

// Encrypted to a passphrase there are no recipients, and the summary must not
// claim there were.
TEST_F(RpgpCoreTest, CoreEncryptToAPassphraseIsNotSummedUpAsRecipientsTest) {
  GpgEncryptResultAnalyse analyse{kRpgpChannelForUnitTest, GFError{},
                                  GpgEncryptResult(GFEncryptResult{})};
  analyse.Analyse();
  auto info = analyse.GetOpInfo();
  ASSERT_GT(info.status, 0);
  AttachEncryptRecipients(kRpgpChannelForUnitTest, info, analyse.GetResult(),
                          {});
  EXPECT_TRUE(info.description.contains("with a passphrase"))
      << info.description.toStdString();
  EXPECT_FALSE(info.description.contains("recipients"))
      << info.description.toStdString();

  // A failure keeps its own summary.
  GpgEncryptResultAnalyse failed{kRpgpChannelForUnitTest,
                                 GFError::Application(GFErrorCode::kGENERAL),
                                 GpgEncryptResult(GFEncryptResult{})};
  failed.Analyse();
  auto failure = failed.GetOpInfo();
  const auto said = failure.description;
  AttachEncryptRecipients(kRpgpChannelForUnitTest, failure, failed.GetResult(),
                          {});
  EXPECT_EQ(failure.description, said);
}

// RFC 9580 §9.3 / §12.2: a message decrypted with a deprecated cipher, or one
// the decrypting key does not prefer, must not read as a clean success.
TEST_F(RpgpCoreTest, CoreDecryptResultAnalyseShowsCipherWarningTest) {
  const QString warning =
      "the message is encrypted with CAST5, a deprecated cipher whose "
      "confidentiality is suspect (RFC 9580 §9.3)";
  GFDecryptResult gf_result;
  gf_result.symkey_algo = "CAST5.CFB";
  gf_result.cipher_warning = warning;
  // A password-only message: no recipient (and so no missing key) lowers the
  // status by itself.

  GpgDecryptResultAnalyse analyse{kRpgpChannelForUnitTest, GFError{},
                                  GpgDecryptResult(gf_result)};
  analyse.Analyse();

  EXPECT_EQ(analyse.GetStatus(), 0) << analyse.GetResultReport().toStdString();
  EXPECT_TRUE(analyse.GetResultReport().contains(warning))
      << analyse.GetResultReport().toStdString();
}

// Encrypting to one good recipient and one whose pinned subkey is revoked must
// not read as a clean success: the rejected recipient, with a specific reason,
// has to reach the user-visible result (rPGP has no gpgme handle to read).
TEST_F(RpgpCoreTest, CoreEncryptPartialInvalidRecipientIsReportedTest) {
  auto& repo = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest);
  auto key = GenerateThrowawayRpgpKey("revoked-recp@gpgfrontend.bktus.com");
  ASSERT_TRUE(key != nullptr);
  const auto fpr = key->Fingerprint();

  QString sub_fpr;
  int sub_idx = -1;
  auto s_keys = key->SubKeys();
  for (int i = 0; i < s_keys.size(); ++i) {
    if (!s_keys[i].IsHasCertCap() && s_keys[i].IsHasEncrCap()) {
      sub_fpr = s_keys[i].Fingerprint();
      sub_idx = i;
      break;
    }
  }
  ASSERT_GE(sub_idx, 0);
  ASSERT_TRUE(KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest)
                  .RevokeSubkey(key, sub_idx, 0, QString("Test revocation")));
  repo.FlushKeyCache();

  auto pinned = AbstractKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                    .GetKey(sub_fpr + "!");
  ASSERT_TRUE(pinned != nullptr);
  auto good = repo.GetPubkeyPtr(kFixtureFpr);
  ASSERT_TRUE(good != nullptr);

  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptSync({good, pinned}, GFBuffer(QString("hi")), true);
  ASSERT_TRUE((data_object->Check<GpgEncryptResult, GFBuffer>()));
  auto result = ExtractParams<GpgEncryptResult>(data_object, 0);

  auto invalid = result.InvalidRecipients();
  ASSERT_FALSE(invalid.empty());
  for (const auto& [inv_fpr, reason] : invalid) {
    EXPECT_NE(reason.code, GFErrorCode::kGENERAL)
        << "reason for " << inv_fpr.toStdString() << " was not specific";
  }

  GpgEncryptResultAnalyse analyse{kRpgpChannelForUnitTest, err, result};
  analyse.Analyse();
  if (err.Ok()) {
    EXPECT_TRUE(analyse.GetOpInfo().description.contains(
        "Some recipients could not be added"))
        << analyse.GetOpInfo().description.toStdString();
  }
  EXPECT_TRUE(analyse.GetResultReport().contains(std::get<0>(invalid.front())))
      << analyse.GetResultReport().toStdString();

  KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest)
      .DeleteKey(repo.GetKeyPtr(fpr));
}

// rPGP's KeyExpired means the key had already expired when it signed, so the
// signature is not valid. It must not read as a good, merely untrusted one.
TEST_F(RpgpCoreTest, CoreVerifyRpgpKeyExpiredAtSigningIsRejectedTest) {
  GFVerifyResult gf_result{};
  gf_result.signatures.push_back(
      MakeRpgpSignature(GFSignatureStatus::kKEY_EXPIRED));

  GpgVerifyResultAnalyse analyse{kRpgpChannelForUnitTest, GFError{},
                                 GpgVerifyResult(gf_result)};
  analyse.Analyse();

  EXPECT_LT(analyse.GetStatus(), 0) << analyse.GetResultReport().toStdString();
  ASSERT_EQ(analyse.GetOpInfo().signatures.size(), 1);
  EXPECT_EQ(analyse.GetOpInfo().signatures.front().validity,
            GpgSigValidity::kKEY_EXPIRED);
  EXPECT_TRUE(analyse.GetOpInfo().description.contains("expired"))
      << analyse.GetOpInfo().description.toStdString();
}

// A post-quantum key has a v6 fingerprint; its note is kept and goes with it.
TEST_F(RpgpCoreTest, CorePostQuantumKeyCarriesANoteTest) {
  const auto key = GeneratePostQuantumRpgpKey("pqnote@gpgfrontend.bktus.com");
  ASSERT_TRUE(key != nullptr);
  const auto fpr = key->Fingerprint();
  ASSERT_EQ(fpr.size(), 64);

  auto& notes = KeyNoteRepository::GetInstance(kRpgpChannelForUnitTest);
  EXPECT_TRUE(notes.SetNote(fpr, u"met at the fair"_s));
  EXPECT_EQ(notes.NoteOf(fpr), u"met at the fair"_s);

  EXPECT_TRUE(KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest)
                  .DeleteKeys({key}));
  EXPECT_TRUE(notes.NoteOf(fpr).isEmpty());
}

// Whether a recipient is post-quantum comes from its subkey's KeyAlgo
// metadata, read off a real rPGP key, not from the algorithm's display name.
TEST_F(RpgpCoreTest, CoreRecipientMixIsReadFromKeyAlgoMetadataTest) {
  auto pq = GeneratePostQuantumRpgpKey("pq@gpgfrontend.bktus.com");
  ASSERT_TRUE(pq != nullptr);
  auto classical = GenerateThrowawayRpgpKey("classic@gpgfrontend.bktus.com");
  ASSERT_TRUE(classical != nullptr);

  bool found_pq_subkey = false;
  for (const auto& s_key : pq->SubKeys()) {
    if (!s_key.IsHasEncrCap()) continue;
    EXPECT_EQ(s_key.AlgoId(), "ky768_cv25519");
    const auto algo = KeyGenerateInfo::SearchKeyAlgoByAlgoId(s_key.AlgoId());
    ASSERT_TRUE(algo.has_value());
    EXPECT_TRUE(algo->IsPostQuantum());
    found_pq_subkey = true;
  }
  EXPECT_TRUE(found_pq_subkey);

  const auto mixes = [](const GpgAbstractKeyPtrList& keys) {
    return RecipientsMixPostQuantumAndClassical(kRpgpChannelForUnitTest, keys);
  };
  EXPECT_TRUE(mixes({pq, classical}));
  EXPECT_FALSE(mixes({pq}));
  EXPECT_FALSE(mixes({classical}));

  // A group of classical keys beside a post-quantum recipient is a mix: the
  // engine wraps the session key to each member.
  auto& groups = KeyGroupRepository::GetInstance(kRpgpChannelForUnitTest);
  const auto stored_group = [&groups](const QString& name,
                                      const GpgAbstractKeyPtr& member) {
    GpgKeyGroup group(name, {}, {}, {});
    groups.AddKeyGroup(group);
    EXPECT_TRUE(groups.AddKey2KeyGroup(group.ID(), member));
    return GpgAbstractKeyPtr(groups.KeyGroup(group.ID()));
  };
  const auto team = stored_group(u"Team"_s, classical);
  ASSERT_TRUE(team != nullptr);
  EXPECT_TRUE(mixes({pq, team}));
  const auto pq_team = stored_group(u"PQ Team"_s, pq);
  ASSERT_TRUE(pq_team != nullptr);
  EXPECT_FALSE(mixes({pq, pq_team}));
  groups.Remove(team->ID());
  groups.Remove(pq_team->ID());

  KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest)
      .DeleteKeys({pq, classical});
}

// The subkey pickers open only when a key has more than one usable subkey for
// the operation: the primary key counts when it can sign, and a revoked
// subkey does not.
TEST_F(RpgpCoreTest, CoreAmbiguousSubkeyNeedsTwoUsableSubkeysTest) {
  auto key = GenerateThrowawayRpgpKey("ambiguous@gpgfrontend.bktus.com");
  ASSERT_TRUE(key != nullptr);
  const auto fpr = key->Fingerprint();
  auto& repo = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest);

  // Signing primary + one encryption subkey: nothing to choose.
  EXPECT_FALSE(HasAmbiguousSigningSubkey({key}));
  EXPECT_FALSE(HasAmbiguousEncryptionSubkey({key}));

  const auto add_subkey = [&](const QString& algo_id, bool sign) {
    auto params = QSharedPointer<KeyGenerateInfo>::create();
    params->SetIsSubKey(true);
    auto [found, algo] = KeyGenerationOperation::SearchSubKeyAlgo(
        algo_id, kRpgpChannelForUnitTest);
    ASSERT_TRUE(found);
    params->SetAlgo(algo);
    params->SetAllowSign(sign);
    params->SetAllowEncr(!sign);
    params->SetNonExpired(true);
    params->SetNonPassPhrase(true);
    auto [err, data_object] =
        KeyGenerationOperation::GetInstance(kRpgpChannelForUnitTest)
            .GenerateSubkeySync(key, params);
    ASSERT_TRUE(err.Ok());
    repo.FlushKeyCache();
    key = repo.GetKeyPtr(fpr);
    ASSERT_TRUE(key != nullptr);
  };

  add_subkey("ed25519", /*sign=*/true);
  EXPECT_TRUE(HasAmbiguousSigningSubkey({key}));
  EXPECT_FALSE(HasAmbiguousEncryptionSubkey({key}));

  add_subkey("cv25519", /*sign=*/false);
  EXPECT_TRUE(HasAmbiguousEncryptionSubkey({key}));

  // One ambiguous key among several is enough; a key group is left out.
  auto plain = GenerateThrowawayRpgpKey("plain@gpgfrontend.bktus.com");
  ASSERT_TRUE(plain != nullptr);
  EXPECT_FALSE(HasAmbiguousSigningSubkey({plain}));
  EXPECT_TRUE(HasAmbiguousSigningSubkey({plain, key}));
  EXPECT_FALSE(HasAmbiguousSigningSubkey({nullptr}));

  // Revoking the added subkeys leaves one usable subkey of each kind.
  const auto revoke_last =
      [&](const std::function<bool(const GpgSubKey&)>& pick) {
        auto s_keys = key->SubKeys();
        for (int i = static_cast<int>(s_keys.size()) - 1; i > 0; --i) {
          if (!pick(s_keys[i]) || s_keys[i].IsRevoked()) continue;
          ASSERT_TRUE(
              KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest)
                  .RevokeSubkey(key, i, 0, QString("retired")));
          repo.FlushKeyCache();
          key = repo.GetKeyPtr(fpr);
          ASSERT_TRUE(key != nullptr);
          return;
        }
        FAIL() << "no subkey to revoke";
      };

  revoke_last([](const GpgSubKey& s) { return s.IsHasSignCap(); });
  EXPECT_FALSE(HasAmbiguousSigningSubkey({key}));

  revoke_last([](const GpgSubKey& s) { return s.IsHasEncrCap(); });
  EXPECT_FALSE(HasAmbiguousEncryptionSubkey({key}));

  KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest)
      .DeleteKeys({key, plain});
}

// Encrypt+sign gets one engine status for both halves. An unusable key is the
// recipients' fault only when the engine named refused recipients; otherwise
// the signer may not sign, and neither half may blame the recipients.
TEST_F(RpgpCoreTest, CoreEncryptSignNamesTheSideThatMayNotBeUsedTest) {
  GFEncryptResult no_recipient_refused;
  GFError enc_err = GFError::Application(GFErrorCode::kUNUSABLE_PUBLIC_KEY);
  GFError sign_err = GFError::Application(GFErrorCode::kUNUSABLE_SECRET_KEY);
  AttributeUnusableKey(true, no_recipient_refused, enc_err, sign_err);
  EXPECT_EQ(enc_err.code, GFErrorCode::kUNUSABLE_SECRET_KEY);
  EXPECT_EQ(sign_err.code, GFErrorCode::kUNUSABLE_SECRET_KEY);

  GFEncryptResult refused;
  refused.invalid_recipients.push_back(
      {"ABCD", GFError::Application(GFErrorCode::kKEY_REVOKED)});
  AttributeUnusableKey(true, refused, enc_err, sign_err);
  EXPECT_EQ(enc_err.code, GFErrorCode::kUNUSABLE_PUBLIC_KEY);
  EXPECT_EQ(sign_err.code, GFErrorCode::kUNUSABLE_PUBLIC_KEY);

  // Only an unusable-key status is re-attributed.
  GFError untouched = GFError::Application(GFErrorCode::kBAD_PASSPHRASE);
  AttributeUnusableKey(false, refused, untouched, sign_err);
  EXPECT_EQ(untouched.code, GFErrorCode::kBAD_PASSPHRASE);
}

// A signature by a key not authorized to sign is invalid for that reason, not
// because the data was tampered with.
TEST_F(RpgpCoreTest, CoreVerifyKeyNotAuthorizedSummaryNamesCauseTest) {
  GFVerifyResult gf_result{};
  gf_result.signatures.push_back(
      MakeRpgpSignature(GFSignatureStatus::kKEY_NOT_AUTHORIZED));

  GpgVerifyResultAnalyse analyse{kRpgpChannelForUnitTest, GFError{},
                                 GpgVerifyResult(gf_result)};
  analyse.Analyse();

  const auto description = analyse.GetOpInfo().description;
  EXPECT_LT(analyse.GetStatus(), 0);
  // Modules see only the validity value: it must not read as a bad signature.
  ASSERT_EQ(analyse.GetOpInfo().signatures.size(), 1);
  EXPECT_EQ(analyse.GetOpInfo().signatures.front().validity,
            GpgSigValidity::kKEY_NOT_AUTHORIZED);
  EXPECT_FALSE(description.contains("tampered")) << description.toStdString();
  EXPECT_TRUE(description.contains("not authorized"))
      << description.toStdString();
}

// A recipient or signer missing from the key database fails before the engine
// runs. The GUI still needs a result object to explain why, as it gets on any
// other failure.
TEST_F(RpgpCoreTest, CoreKeyMissingFromDatabaseDeliversResultTest) {
  auto key = GenerateThrowawayRpgpKey("gone@gpgfrontend.bktus.com");
  ASSERT_TRUE(key != nullptr);
  KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest).DeleteKey(key);
  GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest).FlushKeyCache();

  auto buffer = GFBuffer(QString("Hello RPGP!"));
  {
    auto [err, data_object] =
        MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
            .EncryptSync({key}, buffer, true);
    EXPECT_EQ(err.code, GFErrorCode::kNO_PUBLIC_KEY);
    ASSERT_TRUE((data_object->Check<GpgEncryptResult, GFBuffer>()));
    auto result = ExtractParams<GpgEncryptResult>(data_object, 0);
    EXPECT_FALSE(result.InvalidRecipients().empty());
  }
  {
    auto [err, data_object] =
        MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
            .SignSync({key}, buffer, GpgSignMode::kNORMAL, true);
    EXPECT_EQ(err.code, GFErrorCode::kNO_SECRET_KEY);
    EXPECT_TRUE((data_object->Check<GpgSignResult, GFBuffer>()));
  }
  {
    auto [err, data_object] =
        MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
            .EncryptSignSync({key}, {key}, buffer, true);
    EXPECT_EQ(err.code, GFErrorCode::kNO_PUBLIC_KEY);
    EXPECT_TRUE(
        (data_object->Check<GpgEncryptResult, GpgSignResult, GFBuffer>()));
  }

  auto in_file = CreateTempFileAndWriteData(buffer);
  {
    auto [err, data_object] =
        FileCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
            .EncryptFileSync({key}, in_file, true, GetTempFilePath());
    EXPECT_EQ(err.code, GFErrorCode::kNO_PUBLIC_KEY);
    EXPECT_TRUE((data_object->Check<GpgEncryptResult>()));
  }
  {
    auto [err, data_object] =
        FileCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
            .SignFileSync({key}, in_file, true, GetTempFilePath());
    EXPECT_EQ(err.code, GFErrorCode::kNO_SECRET_KEY);
    EXPECT_TRUE((data_object->Check<GpgSignResult>()));
  }
  {
    auto [err, data_object] =
        FileCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
            .EncryptSignFileSync({key}, {key}, in_file, true,
                                 GetTempFilePath());
    EXPECT_EQ(err.code, GFErrorCode::kNO_PUBLIC_KEY);
    EXPECT_TRUE((data_object->Check<GpgEncryptResult, GpgSignResult>()));
  }
}

// Two flushes can run at once. One that read the keyring before a key was
// deleted, but ends after the flush that followed the delete, used to put its
// older listing in place and bring the key back.
TEST_F(RpgpCoreTest, CoreStaleKeyListingDoesNotReplaceANewerOneTest) {
  auto key = GenerateThrowawayRpgpKey("stale-listing@gpgfrontend.bktus.com");
  ASSERT_TRUE(key != nullptr);
  const auto fpr = key->Fingerprint();
  auto& repo = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest);

  QSemaphore stale_read;
  QSemaphore let_stale_end;
  std::atomic<std::thread::id> stale_id{};
  SetKeyListingReadHookForTesting([&](int channel) {
    if (channel != kRpgpChannelForUnitTest ||
        std::this_thread::get_id() != stale_id.load()) {
      return;
    }
    stale_read.release();
    let_stale_end.acquire();
  });

  std::thread stale([&] {
    stale_id = std::this_thread::get_id();
    repo.FlushKeyCache();
  });
  bool joined = false;
  const auto end_stale = qScopeGuard([&] {
    if (!joined) {
      let_stale_end.release();
      stale.join();
    }
    SetKeyListingReadHookForTesting(nullptr);
  });

  // Read, with the key still there, and held before it is put in place.
  EXPECT_TRUE(stale_read.tryAcquire(1, 30000));

  KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest).DeleteKey(key);
  repo.FlushKeyCache();

  let_stale_end.release();
  stale.join();
  joined = true;

  EXPECT_EQ(repo.GetKeyPtr(fpr), nullptr);
  const auto keys = repo.Fetch();
  EXPECT_TRUE(std::none_of(keys.begin(), keys.end(), [&](const auto& k) {
    return k->Fingerprint() == fpr;
  }));
}

// When the secret key is missing, file decryption must still name the
// recipients it was encrypted to, as message decryption does.
TEST_F(RpgpCoreTest, CoreFileDecryptWithoutSecretKeyNamesRecipientsTest) {
  auto key = GenerateThrowawayRpgpKey("absent@gpgfrontend.bktus.com");
  ASSERT_TRUE(key != nullptr);

  auto in_file = CreateTempFileAndWriteData(GFBuffer(QString("Hello RPGP!")));
  auto enc_file = GetTempFilePath();
  auto [err, data_object] =
      FileCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptFileSync({key}, in_file, true, enc_file);
  ASSERT_TRUE(err.Ok());

  KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest).DeleteKey(key);
  GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest).FlushKeyCache();

  auto [err_0, data_object_0] =
      FileCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .DecryptFileSync(enc_file, GetTempFilePath());
  EXPECT_EQ(err_0.code, GFErrorCode::kNO_SECRET_KEY);
  ASSERT_TRUE((data_object_0->Check<GpgDecryptResult>()));
  auto decr_result = ExtractParams<GpgDecryptResult>(data_object_0, 0);
  EXPECT_FALSE(decr_result.Recipients().empty());
}

// A decryption that fails for another reason than a missing key (here: the
// integrity check) still names its recipients, as GnuPG's failed result does.
// It used to list them only when no secret key was found.
TEST_F(RpgpCoreTest, CoreFailedDecryptNamesRecipientsTest) {
  auto encrypt_key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                         .GetPubkeyPtr(kFixtureFpr);
  ASSERT_TRUE(encrypt_key != nullptr);
  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptSync({encrypt_key}, GFBuffer(QString("Hello RPGP!")), false);
  ASSERT_TRUE(err.Ok());

  // The last byte belongs to the encrypted data, so the session-key packets
  // still read and only the integrity check fails.
  auto cipher = ExtractParams<GFBuffer>(data_object, 1).ConvertToQByteArray();
  ASSERT_FALSE(cipher.isEmpty());
  cipher[cipher.size() - 1] = static_cast<char>(cipher.back() ^ 0x01);

  // A message's result also carries the (empty) output; a file's does not.
  auto check = [](const GFError& failed, const DataObjectPtr& obj) {
    EXPECT_FALSE(failed.Ok());
    EXPECT_NE(failed.code, GFErrorCode::kNO_SECRET_KEY);
    ASSERT_TRUE((obj->Check<GpgDecryptResult, GFBuffer>() ||
                 obj->Check<GpgDecryptResult>()));
    const auto result = ExtractParams<GpgDecryptResult>(obj, 0);
    ASSERT_FALSE(result.Recipients().empty());
    for (const auto& rec : result.Recipients()) {
      EXPECT_NE(rec.status.code, GFErrorCode::kNO_SECRET_KEY)
          << rec.keyid.toStdString();
    }
  };

  {
    auto [err_0, data_object_0] =
        MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
            .DecryptSync(GFBuffer(cipher));
    check(err_0, data_object_0);
  }
  {
    auto [err_1, data_object_1] =
        FileCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
            .DecryptFileSync(CreateTempFileAndWriteData(GFBuffer(cipher)),
                             GetTempFilePath());
    check(err_1, data_object_1);
  }
}

// Both halves of a combined operation fail together; each must carry the
// engine's reason, not only the half that happened to read it first.
TEST_F(RpgpCoreTest, CoreDecryptVerifyFailureDetailOnBothHalvesTest) {
  auto garbage = GFBuffer(QString("this is definitely not an OpenPGP message"));

  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .DecryptVerifySync(garbage);
  ASSERT_FALSE(err.Ok());
  ASSERT_TRUE(
      (data_object->Check<GpgDecryptResult, GpgVerifyResult, GFBuffer>()));

  auto decr_result = ExtractParams<GpgDecryptResult>(data_object, 0);
  auto verify_result = ExtractParams<GpgVerifyResult>(data_object, 1);
  EXPECT_FALSE(decr_result.ErrorDetail().isEmpty());
  EXPECT_FALSE(verify_result.ErrorDetail().isEmpty());
}

// The signature mode ("Mode" on a sign result card) is reported by the engine
// and must reach the analyser.
TEST_F(RpgpCoreTest, CoreSignResultCarriesSignatureModeTest) {
  auto sign_key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                      .GetKeyPtr(kFixtureFpr);
  ASSERT_TRUE(sign_key != nullptr);

  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .SignSync({sign_key}, GFBuffer(QString("Hello RPGP!")),
                    GpgSignMode::kDETACH, true);
  ASSERT_TRUE(err.Ok());

  GpgSignResultAnalyse analyse{kRpgpChannelForUnitTest, err,
                               ExtractParams<GpgSignResult>(data_object, 0)};
  analyse.Analyse();
  ASSERT_FALSE(analyse.GetOpInfo().newSignatures.isEmpty());
  EXPECT_EQ(analyse.GetOpInfo().newSignatures.front().sigMode, "Detach");
}

// A cancel belongs to the batch it was requested for. Once that batch is over,
// later work on the same channel (key edits, module calls) whose wait carries
// no cancel channel of its own must not be skipped as cancelled.
TEST_F(RpgpCoreTest, CancelScopeEndsWithItsBatchTest) {
  ResetGpgOperationCancelState(kRpgpChannelForUnitTest);
  {
    const GpgOperationCancelScope scope(kRpgpChannelForUnitTest);
    RequestCancelGpgOperation(kRpgpChannelForUnitTest);
    ASSERT_TRUE(IsGpgOperationCancelRequested(kRpgpChannelForUnitTest));
  }
  EXPECT_FALSE(IsGpgOperationCancelRequested(kRpgpChannelForUnitTest));

  // The engine's own per-channel flag is cleared too: a streaming operation
  // after the batch runs to completion.
  auto encrypt_key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                         .GetPubkeyPtr(kFixtureFpr);
  ASSERT_TRUE(encrypt_key != nullptr);
  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptSync({encrypt_key}, GFBuffer(QString("after cancel")), true);
  EXPECT_TRUE(err.Ok());

  // A scope without a channel (a non-cancelable wait) leaves a pending cancel
  // alone: it is not its own to clear.
  RequestCancelGpgOperation(kRpgpChannelForUnitTest);
  {
    const GpgOperationCancelScope scope(-1);
  }
  EXPECT_TRUE(IsGpgOperationCancelRequested(kRpgpChannelForUnitTest));
  ResetGpgOperationCancelState(kRpgpChannelForUnitTest);
}

// The engine reports a wrong passphrase as ErrorBadPassphrase. ErrorNoKey for a
// recipient whose secret key is in the database means that key could not be
// used (here: a stored secret block the engine cannot parse), and must not be
// shown as a wrong passphrase.
TEST_F(RpgpCoreTest, CoreDecryptUnusableStoredSecretIsNotBadPassphraseTest) {
  auto encrypt_key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                         .GetPubkeyPtr(kFixtureFpr);
  ASSERT_TRUE(encrypt_key != nullptr);
  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptSync({encrypt_key}, GFBuffer(QString("no key")), true);
  ASSERT_TRUE(err.Ok());
  auto cipher = ExtractParams<GFBuffer>(data_object, 1);

  // Keep the metadata (which says the secret is present) but store a block
  // that is no secret key at all.
  auto key_db =
      RpgpKeyDatabase(OpenPGPContext::GetInstance(kRpgpChannelForUnitTest));
  ASSERT_TRUE(key_db != nullptr);
  auto meta = key_db->GetKeyMetadata(kFixtureFpr);
  auto blocks = key_db->GetKeyBlocks(kFixtureFpr);
  ASSERT_TRUE(meta.has_value() && blocks.has_value());
  ASSERT_TRUE(meta->has_secret);
  blocks->secret_key = blocks->public_key;
  ASSERT_TRUE(key_db->SaveKey(*meta, *blocks));

  auto [err_0, data_object_0] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .DecryptSync(cipher);
  EXPECT_NE(err_0.code, GFErrorCode::kBAD_PASSPHRASE);
  EXPECT_EQ(err_0.code, GFErrorCode::kUNUSABLE_SECRET_KEY);
  auto result = ExtractParams<GpgDecryptResult>(data_object_0, 0);
  ASSERT_FALSE(result.Recipients().empty());
  for (const auto& rec : result.Recipients()) {
    EXPECT_NE(rec.status.code, GFErrorCode::kBAD_PASSPHRASE)
        << rec.keyid.toStdString();
  }
}

// rPGP has no trust model, so a good rPGP signature is valid, but the summary
// must not claim the signer is trusted.
TEST_F(RpgpCoreTest, CoreVerifyRpgpValidSignatureDoesNotClaimTrustTest) {
  GFVerifyResult gf_result{};
  gf_result.signatures.push_back(MakeRpgpSignature(GFSignatureStatus::kVALID));

  GpgVerifyResultAnalyse analyse{kRpgpChannelForUnitTest, GFError{},
                                 GpgVerifyResult(gf_result)};
  analyse.Analyse();

  EXPECT_GT(analyse.GetStatus(), 0);
  const auto description = analyse.GetOpInfo().description;
  EXPECT_FALSE(description.contains("trusted")) << description.toStdString();
  EXPECT_TRUE(description.contains("valid")) << description.toStdString();
  EXPECT_FALSE(analyse.GetResultReport().contains("trusted"))
      << analyse.GetResultReport().toStdString();
}

// A signing key that two key pairs carry cannot say which of them signed:
// the verification names both and warns, instead of crediting the one a
// lookup lands on.
TEST_F(RpgpCoreTest, CoreVerifySharedSigningKeyNamesEveryKeyPair) {
  const QString shared_key = "C0FFEE00C0FFEE00C0FFEE00C0FFEE00C0FFEE00";
  const QStringList owners = {"5555555555555555555555555555555555555555",
                              "6666666666666666666666666666666666666666"};

  auto key_db =
      RpgpKeyDatabase(OpenPGPContext::GetInstance(kRpgpChannelForUnitTest));
  ASSERT_NE(key_db, nullptr);
  auto& repo = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest);

  // Taken out again however the test ends: the fixture's key DB is shared.
  struct Cleanup {
    QSharedPointer<GFKeyDatabase> db;
    QStringList fprs;
    GpgKeyRepository& repo;
    ~Cleanup() {
      for (const auto& fpr : fprs) db->DeleteKey(fpr);
      repo.FlushKeyCache();
    }
  } cleanup{key_db, owners, repo};

  for (const auto& fpr : owners) {
    GFKeyMetadata meta;
    meta.fpr = fpr;
    meta.key_id = fpr.right(16);
    meta.key_ver = 4;
    meta.algo = 22;
    GFUserId uid;
    uid.name = "Owner " + fpr.left(1);
    uid.email = fpr.left(1) + "@example.org";
    meta.user_ids.append(uid);
    GFSubKeyMetadata primary;
    primary.fpr = fpr;
    primary.key_id = meta.key_id;
    GFSubKeyMetadata sub;
    sub.fpr = shared_key;
    sub.key_id = shared_key.right(16);
    sub.can_sign = true;
    meta.subkeys = {primary, sub};
    GFKeyBlocks blocks;
    blocks.public_key = GFBuffer(QString("not a real key"));
    ASSERT_TRUE(key_db->SaveKey(meta, blocks));
  }
  repo.FlushKeyCache();
  ASSERT_EQ(repo.KeyPairsSharingKey(shared_key).size(), 2);

  GFVerifyResult gf_result{};
  auto sig = MakeRpgpSignature(GFSignatureStatus::kVALID);
  sig.issuer_fpr = shared_key;
  gf_result.signatures.push_back(sig);

  GpgVerifyResultAnalyse analyse{kRpgpChannelForUnitTest, GFError{},
                                 GpgVerifyResult(gf_result)};
  analyse.Analyse();

  const auto report = analyse.GetResultReport();
  EXPECT_EQ(analyse.GetStatus(), 0) << report.toStdString();
  for (const auto& fpr : owners) {
    EXPECT_TRUE(report.contains(Shell::FormatFingerprint(fpr)))
        << report.toStdString();
  }
  ASSERT_EQ(analyse.GetOpInfo().signatures.size(), 1);
  const auto& info = analyse.GetOpInfo().signatures.front();
  EXPECT_TRUE(info.signer.uid.contains("Owner 5") &&
              info.signer.uid.contains("Owner 6"))
      << info.signer.uid.toStdString();
  EXPECT_FALSE(info.warnings.isEmpty());
  EXPECT_TRUE(analyse.GetOpInfo().description.contains("more than one"))
      << analyse.GetOpInfo().description.toStdString();
}

namespace {

// Made with GnuPG 2.4: a key whose encryption subkey a message is sent to
// with --throw-keyids, so the message names no recipient, and a key that can
// only sign. Each is protected by its own passphrase.
constexpr auto kHiddenRecipientFpr = "88F3F68C0B95A9A5EE20C3BBA8856EAD57C81011";
constexpr auto kHiddenRecipientSubkeyFpr =
    "7F1AD2F3BB8F1F31D38BD19E68BC69FBFF723921";
constexpr auto kSignOnlyFpr = "3514A3A988C60E7A94A1EFBB4480DEF6825B2DC7";

constexpr auto kHiddenRecipientKey = R"(-----BEGIN PGP PRIVATE KEY BLOCK-----

lIYEaxpJcxYJKwYBBAHaRw8BAQdAPYJeDEdPsF/mE64Cupdjfb3H0xzOqHE+zdQt
RwD91a3+BwMCDUgV6zMepUD/vtX7DOvLCHuGTYi4RhnQ7g4jl6r6iIWpCpPciK4D
WEY1dw8q7Ja9CGaeMhyiEjIPZeOmTjhHw/FmDqbNtUTHKSTSXbq7Z7QlSGlkZGVu
IFJlY2lwaWVudCA8aGlkZGVuQGV4YW1wbGUub3JnPoiQBBMWCgA4FiEEiPP2jAuV
qaXuIMO7qIVurVfIEBEFAmsaSXMCGwMFCwkIBwIGFQoJCAsCBBYCAwECHgECF4AA
CgkQqIVurVfIEBG8KAD/cqeoq9jVymWnX+JdgLeUxXI5AAxeIu8c/6eLZWBKndwA
/0WcNJMIjkNfagilgMJJbX4FV4CxHB8etzrVboXphp0KnIsEaxpJcxIKKwYBBAGX
VQEFAQEHQAwFi47u6lFSsFazExIq7OroYjtFt0WQ6lqZYFcHc1lqAwEIB/4HAwJ8
CYFCkl9kLf+bc5Ts0RJ0Jed3DWImTA5/ChS6O4yDdGdxLyRFDbBBM84tdDa0Ob98
ugFDSI9+06+SCsaAGSk7wnnC83g1GtHaTFGyKvBGiHgEGBYKACAWIQSI8/aMC5Wp
pe4gw7uohW6tV8gQEQUCaxpJcwIbDAAKCRCohW6tV8gQEcwmAQDc7gVMktQHBzqR
rLNAt1evF5RgV+0PLh998MXvGtrI0gD+KRXapIFWHIpy7w/NfJ5RTUGBzPiTKqe6
rWsSB9xz8Ak=
=7MD/
-----END PGP PRIVATE KEY BLOCK-----)";

constexpr auto kSignOnlyKey = R"(-----BEGIN PGP PRIVATE KEY BLOCK-----

lIYEaxpJdhYJKwYBBAHaRw8BAQdACFz6ayDL7oZJ6BVzlkH2XGmJbmyhvHvZObiR
tMcXYTL+BwMCoCUhMms7Vk//S/njBjc7DkIS7/Tm/qTLRHhA1ozCvG/6KFG78G5C
qTbjW2HvG6Mz870WYGjVVINYuL+NIs6oIL5MiTjqD/7yUaWQBVmjdLQgU2lnbiBP
bmx5IDxzaWdub25seUBleGFtcGxlLm9yZz6IkAQTFgoAOBYhBDUUo6mIxg56lKHv
u0SA3vaCWy3HBQJrGkl2AhsDBQsJCAcCBhUKCQgLAgQWAgMBAh4BAheAAAoJEESA
3vaCWy3HePsA/REuvsEPz1buPYkKWkEhskT6/5TwBjjFKuNcbiknTKLRAQCBYBzQ
pYKp/4C4EHJvpghh4uapQvPh0KP7FTT3cGhLBQ==
=9Zf4
-----END PGP PRIVATE KEY BLOCK-----)";

constexpr auto kMessageToNobodyNamed = R"(-----BEGIN PGP MESSAGE-----

hF4DAAAAAAAAAAASAQdAmyNDLYb8Rg+AG5rTScjGGal7PNuuN/5qgdGQzJWMrV0w
HMc6t4KTKj5pKKNzRtf8/3bqxgDeSFcSZX0TKb6+Lze5Q+hf4zVyarf27OOK+ojq
0l8B1hi2HN9nLIQEDZXp+Z8nxuYK6DyFNzttDF7YJq8eg605wqkoRCXr9Tko46EW
BLT4oRrzjxcn5qPU5A8TtbDJm9vqn5kz3xk5a2lmPaM69YRtOEhuDgLXs1L3G97k
wg==
=aYNt
-----END PGP MESSAGE-----)";

}  // namespace

// A message that names no recipient is tried with every key that can decrypt
// it. Only those: a key that can only sign is never offered, so its
// passphrase is never asked for.
TEST_F(RpgpCoreTest, AHiddenRecipientIsTriedOnlyWithKeysThatDecrypt) {
  auto& import = KeyImportExportOperation::GetInstance(kRpgpChannelForUnitTest);
  for (const auto* armored : {kHiddenRecipientKey, kSignOnlyKey}) {
    const auto info = import.ImportKey(GFBuffer(QString::fromLatin1(armored)));
    ASSERT_NE(info, nullptr);
  }
  AbstractKeyRepository::GetInstance(kRpgpChannelForUnitTest).FlushCache();
  auto& repo = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest);
  for (const auto* fpr : {kSignOnlyFpr, kHiddenRecipientFpr}) {
    const auto key = repo.GetPubkeyPtr(fpr, false);
    ASSERT_TRUE(key != nullptr) << fpr;
    ASSERT_TRUE(key->IsPrivateKey()) << fpr;
  }

  struct Asked {
    std::mutex lock;
    QStringList fprs;
  };
  const auto asked = std::make_shared<Asked>();
  SetChannelPasswordFetcher(
      kRpgpChannelForUnitTest, [asked](const PassphraseState& state) {
        {
          const std::lock_guard<std::mutex> guard(asked->lock);
          asked->fprs.append(state.fpr.toUpper());
        }
        if (state.fpr.compare(kSignOnlyFpr, Qt::CaseInsensitive) == 0) {
          return GFBuffer(QString("signonly-pass"));
        }
        if (state.fpr.compare(kHiddenRecipientFpr, Qt::CaseInsensitive) == 0 ||
            state.fpr.compare(kHiddenRecipientSubkeyFpr, Qt::CaseInsensitive) ==
                0) {
          return GFBuffer(QString("hidden-pass"));
        }
        return GFBuffer(QString("123456"));
      });

  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .DecryptSync(GFBuffer(QString::fromLatin1(kMessageToNobodyNamed)));

  ASSERT_TRUE(err.Ok());
  ASSERT_TRUE((data_object->Check<GpgDecryptResult, GFBuffer>()));
  EXPECT_EQ(ExtractParams<GFBuffer>(data_object, 1),
            GFBuffer(QString("a message for nobody named\n")));

  const std::lock_guard<std::mutex> guard(asked->lock);
  EXPECT_FALSE(asked->fprs.contains(QString(kSignOnlyFpr)))
      << "asked for: " << asked->fprs.join(u", "_s).toStdString();
}

}  // namespace GpgFrontend::Test
