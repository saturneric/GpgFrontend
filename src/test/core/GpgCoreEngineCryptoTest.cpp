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

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <algorithm>
#include <atomic>
#include <thread>

#ifndef Q_OS_WINDOWS
#include <unistd.h>
#endif

#include "GpgCoreEngineTest.h"
#include "GpgFrontendTestOperation.h"
#if GF_ENGINE_GNUPG
#include "core/function/gpg/GpgContext.h"
#endif
#include "core//function/openpgp/FileCryptoOperation.h"
#include "core/function/ArchiveFileOperator.h"
#include "core/function/openpgp/AbstractKeyRepository.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/KeyGenerationOperation.h"
#include "core/function/openpgp/KeyGroupRepository.h"
#include "core/function/openpgp/KeyImportExportOperation.h"
#include "core/function/openpgp/KeyManagementOperation.h"
#include "core/function/openpgp/MessageCryptoOperation.h"
#include "core/function/openpgp/OpenPGPContext.h"
#include "core/function/openpgp/UserIdOperation.h"
#include "core/model/GpgDecryptResult.h"
#include "core/model/GpgEncryptResult.h"
#include "core/model/GpgGenerateKeyResult.h"
#include "core/model/GpgKey.h"
#include "core/model/GpgSignResult.h"
#include "core/model/GpgVerifyResult.h"
#include "core/module/GlobalRegisterTableKeys.h"
#include "core/module/ModuleManager.h"
#include "core/thread/TaskRunnerGetter.h"
#include "core/utils/AsyncUtils.h"
#include "core/utils/CommonUtils.h"
#include "core/utils/GpgUtils.h"
#include "core/utils/RustUtils.h"
#include "shell/result_analyse/GpgDecryptResultAnalyse.h"
#include "shell/result_analyse/GpgVerifyResultAnalyse.h"
#include "shell/rules/KeyAlgoNames.h"
#include "shell/rules/KeyGenProfile.h"

namespace GpgFrontend::Test {

// ---------------------------------------------------------------------------
// Key generation
// ---------------------------------------------------------------------------

TEST_P(GpgCoreEngineTest, GenerateKeyWithSubkey) {
  auto key = GenerateFullKey("genkey");
  ASSERT_TRUE(key != nullptr);

  EXPECT_TRUE(key->IsGood());
  EXPECT_TRUE(key->IsPrivateKey());
  EXPECT_TRUE(key->IsHasSignCap());
  EXPECT_TRUE(key->IsHasEncrCap());
  EXPECT_FALSE(key->SubKeys().empty());

  DeleteKey(key);
}

// A key's User ID is held to the rule for adding one, whichever engine makes
// it: only the dialogs checked it, and any other caller could generate a key
// whose User ID reads back as another name and email.
TEST_P(GpgCoreEngineTest, GeneratingAKeyRefusesAMalformedUserId) {
  const QList<std::tuple<QString, QString, QString>> malformed = {
      {"", "", "nobody@gpgfrontend.bktus.com"},
      {"a <b@c.d>", "", ""},
      {"engine_test", "x) (y", ""},
      {"engine_test", "", "not an address"},
  };

  auto& generation = KeyGenerationOperation::GetInstance(Channel());
  for (const auto& [name, comment, email] : malformed) {
    auto p_info = QSharedPointer<KeyGenerateInfo>::create();
    p_info->SetName(name);
    p_info->SetComment(comment);
    p_info->SetEmail(email);
    p_info->SetAlgo(PickPrimaryAlgo());
    p_info->SetNonExpired(true);
    p_info->SetNonPassPhrase(true);

    {
      auto [err, data_object] = generation.GenerateKeySync(p_info);
      EXPECT_EQ(err.code, GFErrorCode::kINVALID_VALUE) << name.toStdString();
      ASSERT_TRUE(data_object != nullptr);
      ASSERT_TRUE(data_object->Check<GpgGenerateKeyResult>());
      EXPECT_FALSE(
          ExtractParams<GpgGenerateKeyResult>(data_object, 0).IsGood());
    }

    auto s_info = QSharedPointer<KeyGenerateInfo>::create(true);
    s_info->SetAlgo(PickEncryptionSubAlgo());
    s_info->SetNonExpired(true);
    s_info->SetNonPassPhrase(true);
    {
      auto [err, data_object] =
          generation.GenerateKeyWithSubkeySync(p_info, s_info);
      EXPECT_EQ(err.code, GFErrorCode::kINVALID_VALUE) << name.toStdString();
      ASSERT_TRUE(data_object != nullptr);
      EXPECT_TRUE(
          (data_object->Check<GpgGenerateKeyResult, GpgGenerateKeyResult>()));
    }
  }
}

TEST_P(GpgCoreEngineTest, GenerateSubkey) {
  auto key = GenerateFullKey("addsubkey");
  ASSERT_TRUE(key != nullptr);
  auto original_size = key->SubKeys().size();

  auto s_info = QSharedPointer<KeyGenerateInfo>::create(true);
  s_info->SetAlgo(PickEncryptionSubAlgo());
  s_info->SetNonExpired(true);
  s_info->SetNonPassPhrase(true);

  auto [err, data_object] =
      KeyGenerationOperation::GetInstance(Channel()).GenerateSubkeySync(key,
                                                                        s_info);

  ASSERT_TRUE(err.Ok());
  ASSERT_TRUE(data_object->Check<GpgGenerateKeyResult>());
  auto result = ExtractParams<GpgGenerateKeyResult>(data_object, 0);
  ASSERT_TRUE(result.IsGood());

  GpgKeyRepository::GetInstance(Channel()).FlushKeyCache();
  auto reloaded =
      GpgKeyRepository::GetInstance(Channel()).GetKeyPtr(key->Fingerprint());
  ASSERT_TRUE(reloaded != nullptr);
  EXPECT_EQ(reloaded->SubKeys().size(), original_size + 1);

  DeleteKey(key);
}

// A NIST P-384 key, the default, gets the subkeys Add Subkey suggests, on its
// own curve: the engine makes them, each for its one job. GnuPG takes a bare
// curve name as ECDH, and refused those that sign or authenticate.
TEST_P(GpgCoreEngineTest, AP384KeyGetsTheSuggestedSubkeys) {
  const auto [found, p384] = KeyGenerateInfo::SearchPrimaryKeyAlgo("nistp384");
  ASSERT_TRUE(found);
  auto p_info = QSharedPointer<KeyGenerateInfo>::create();
  p_info->SetName("engine_test_p384");
  p_info->SetEmail("engine_test@gpgfrontend.bktus.com");
  p_info->SetAlgo(p384);
  p_info->SetNonExpired(true);
  p_info->SetNonPassPhrase(true);
  auto [gen_err, gen_object] =
      KeyGenerationOperation::GetInstance(Channel()).GenerateKeySync(p_info);
  ASSERT_TRUE(gen_err.Ok());
  const auto fpr = ExtractParams<GpgGenerateKeyResult>(gen_object, 0)
                       .GetFingerprint()
                       .toUpper();

  auto& keys = GpgKeyRepository::GetInstance(Channel());
  keys.FlushKeyCache();
  auto key = keys.GetKeyPtr(fpr);
  ASSERT_TRUE(key != nullptr);
  for (const auto purpose : {SubkeyPurpose::kEncrypt, SubkeyPurpose::kSign,
                             SubkeyPurpose::kAuthenticate}) {
    const auto name = SubkeyPurposeName(purpose).toStdString();
    const auto algo = SuggestSubkeyAlgo(
        purpose, NormalizeKeyAlgoId(key->Algo()),
        KeyGenerationOperation::GetSupportedSubkeyAlgo(Channel(), *key));
    ASSERT_EQ(algo.Id(), "nistp384") << name;

    QSet<QString> known;
    for (const auto& sub : key->SubKeys()) known.insert(sub.Fingerprint());

    auto info = QSharedPointer<KeyGenerateInfo>::create(true);
    ApplySubkeyPurpose(*info, purpose, algo, Channel());
    info->SetNonExpired(true);
    info->SetNonPassPhrase(true);
    auto [err, data_object] =
        KeyGenerationOperation::GetInstance(Channel()).GenerateSubkeySync(key,
                                                                          info);
    ASSERT_TRUE(err.Ok()) << name;

    keys.FlushKeyCache();
    key = keys.GetKeyPtr(fpr);
    ASSERT_TRUE(key != nullptr) << name;

    int added = 0;
    for (const auto& sub : key->SubKeys()) {
      if (known.contains(sub.Fingerprint())) continue;
      ++added;
      EXPECT_EQ(NormalizeKeyAlgoId(sub.Algo()), "nistp384") << name;
      EXPECT_EQ(sub.IsHasEncrCap(), purpose == SubkeyPurpose::kEncrypt) << name;
      EXPECT_EQ(sub.IsHasSignCap(), purpose == SubkeyPurpose::kSign) << name;
      EXPECT_EQ(sub.IsHasAuthCap(), purpose == SubkeyPurpose::kAuthenticate)
          << name;
    }
    EXPECT_EQ(added, 1) << name;
  }

  // And the key does its work with them.
  auto plain = GFBuffer(QString("to a key with new subkeys"));
  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(Channel()).EncryptSync({key}, plain,
                                                                 true);
  ASSERT_TRUE(err.Ok());
  auto [dec_err, dec_object] =
      MessageCryptoOperation::GetInstance(Channel()).DecryptSync(
          ExtractParams<GFBuffer>(data_object, 1));
  ASSERT_TRUE(dec_err.Ok());
  EXPECT_EQ(ExtractParams<GFBuffer>(dec_object, 1), plain);

  DeleteKey(key);
}

// Coverage sweep: walk every primary-key algorithm the engine advertises
// (GetSupportedKeyAlgo, already filtered by each algorithm's per-engine
// SupportedVersion()) and try to generate it. A representative core set must
// always succeed; the rest are best-effort, since an engine may legitimately
// refuse an advertised algorithm in a given environment (e.g. a GnuPG build
// lacking ed448/libgcrypt support). Refusals are logged as coverage info, not
// failed, so the test stays stable across engine builds while still catching
// gross regressions. Adding a new algorithm grows this sweep automatically.
TEST_P(GpgCoreEngineTest, GenerateAllDeclaredPrimaryKeys) {
  // Generating every declared algorithm (RSA-4096, SLH-DSA, ...) across all
  // engines is expensive, so this exhaustive sweep is opt-in. Set
  // GF_RUN_ALGO_COVERAGE=1 to run it.
  if (qEnvironmentVariableIsEmpty("GF_RUN_ALGO_COVERAGE")) {
    GTEST_SKIP() << "set GF_RUN_ALGO_COVERAGE=1 to run the algorithm "
                    "generation coverage sweep";
  }

  // Algorithms every engine must always be able to issue as a primary key.
  static const QSet<QString> kCorePrimaryAlgos = {"rsa3072", "ed25519",
                                                  "nistp256"};

  const auto algos = KeyGenerateInfo::GetSupportedKeyAlgo(Channel());
  ASSERT_FALSE(algos.empty());

  auto try_generate_primary = [this](const KeyAlgo& algo) -> bool {
    auto p_info = QSharedPointer<KeyGenerateInfo>::create();
    p_info->SetName("declared_primary");
    p_info->SetEmail("declared@gpgfrontend.bktus.com");
    p_info->SetComment(algo.Id());
    p_info->SetAlgo(algo);
    p_info->SetNonExpired(true);
    p_info->SetNonPassPhrase(true);

    // Hybrid (PQC) primaries pair with a classical companion algorithm and are
    // only valid as v6 keys; mirror what the generate dialog sets up.
    const auto sub_algos = algo.SubAlgos(Channel());
    if (!sub_algos.empty()) p_info->SetSubAlgo(sub_algos.front());
    if (algo.IsPostQuantum()) p_info->SetKeyVersion(6);

    auto [err, data_object] =
        KeyGenerationOperation::GetInstance(Channel()).GenerateKeySync(p_info);
    if (!err.Ok()) return false;
    if (!data_object->Check<GpgGenerateKeyResult>()) return false;

    auto result = ExtractParams<GpgGenerateKeyResult>(data_object, 0);
    if (!result.IsGood() || result.GetFingerprint().isEmpty()) return false;

    GpgKeyRepository::GetInstance(Channel()).FlushKeyCache();
    auto key = GpgKeyRepository::GetInstance(Channel()).GetKeyPtr(
        result.GetFingerprint().toUpper());
    if (key == nullptr) return false;
    DeleteKey(key);
    return true;
  };

  int generated = 0;
  QStringList refused;
  for (const auto& algo : algos) {
    if (algo.Id() == "none") continue;  // sentinel, not a real algorithm

    if (try_generate_primary(algo)) {
      ++generated;
    } else if (kCorePrimaryAlgos.contains(algo.Id())) {
      ADD_FAILURE() << "core primary algorithm failed to generate: "
                    << algo.Id().toStdString();
    } else {
      refused << algo.Id();
    }
  }

  EXPECT_GT(generated, 0);
  if (!refused.empty()) {
    GTEST_LOG_(INFO) << "advertised primary algorithms not generated by engine "
                     << GetParam().name.toStdString() << ": "
                     << refused.join(", ").toStdString();
  }
}

// Coverage sweep for subkeys: for a freshly generated base key, walk every
// algorithm the generate-subkey dialog would offer for it — exactly
// GetSupportedSubkeyAlgo(channel, key) — and try to add it. Same policy as the
// primary sweep: a core set is strict, the rest best-effort and logged. The
// base key uses the engine's default version, so the offered set matches what a
// user actually sees for such a key.
TEST_P(GpgCoreEngineTest, GenerateAllDeclaredSubkeys) {
  // Exhaustive and slow; opt-in via GF_RUN_ALGO_COVERAGE=1 (see the primary-key
  // sweep above).
  if (qEnvironmentVariableIsEmpty("GF_RUN_ALGO_COVERAGE")) {
    GTEST_SKIP() << "set GF_RUN_ALGO_COVERAGE=1 to run the algorithm "
                    "generation coverage sweep";
  }

  // Subkey algorithms every engine must always be able to add to a key.
  static const QSet<QString> kCoreSubkeyAlgos = {"rsa3072", "cv25519",
                                                 "ed25519"};

  // Use the engine's default key version (via the shared helper), so the
  // offered subkey set — and therefore what is asserted — matches what a user
  // actually sees in the dialog for such a key.
  auto base = GenerateFullKey("declared_subkey_base");
  ASSERT_TRUE(base != nullptr);
  const auto base_fpr = base->Fingerprint();

  const auto sub_algos =
      KeyGenerationOperation::GetSupportedSubkeyAlgo(Channel(), *base);
  ASSERT_FALSE(sub_algos.empty());

  auto try_add_subkey = [this, &base_fpr](const KeyAlgo& algo) -> bool {
    // Re-fetch the primary each round so the operation never works off a key
    // snapshot made stale by the previously added subkey.
    GpgKeyRepository::GetInstance(Channel()).FlushKeyCache();
    auto p_key = GpgKeyRepository::GetInstance(Channel()).GetKeyPtr(base_fpr);
    if (p_key == nullptr) return false;

    auto s_info = QSharedPointer<KeyGenerateInfo>::create(true);
    s_info->SetAlgo(algo);
    s_info->SetNonExpired(true);
    s_info->SetNonPassPhrase(true);

    const auto hybrid_sub_algos = algo.SubAlgos(Channel());
    if (!hybrid_sub_algos.empty()) s_info->SetSubAlgo(hybrid_sub_algos.front());

    auto [err, data_object] =
        KeyGenerationOperation::GetInstance(Channel()).GenerateSubkeySync(
            p_key, s_info);
    return err.Ok() && data_object->Check<GpgGenerateKeyResult>();
  };

  int generated = 0;
  QStringList refused;
  for (const auto& algo : sub_algos) {
    if (algo.Id() == "none") continue;  // sentinel, not a real algorithm

    if (try_add_subkey(algo)) {
      ++generated;
    } else if (kCoreSubkeyAlgos.contains(algo.Id())) {
      ADD_FAILURE() << "core subkey algorithm failed to generate: "
                    << algo.Id().toStdString();
    } else {
      refused << algo.Id();
    }
  }

  EXPECT_GT(generated, 0);
  if (!refused.empty()) {
    GTEST_LOG_(INFO) << "advertised subkey algorithms not generated by engine "
                     << GetParam().name.toStdString() << ": "
                     << refused.join(", ").toStdString();
  }

  GpgKeyRepository::GetInstance(Channel()).FlushKeyCache();
  DeleteKey(GpgKeyRepository::GetInstance(Channel()).GetKeyPtr(base_fpr));
}

// ---------------------------------------------------------------------------
// Encrypt / Decrypt
// ---------------------------------------------------------------------------

TEST_P(GpgCoreEngineTest, EncryptDecrypt) {
  auto key = GenerateFullKey("encdec");
  ASSERT_TRUE(key != nullptr);

  auto plain = GFBuffer(QString("Hello GpgFrontend engine independent test!"));

  // every operation run is counted in the register table, for modules to read
  const auto runs = [](const char* op) {
    return Module::RetrieveRTValueTypedOrDefault<qint64>(
        Module::kGRTCoreNamespace, Module::GRTOperationStatKey(op, "run"), 0);
  };
  const auto encrypt_runs = runs("op_encrypt");

  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(Channel()).EncryptSync({key}, plain,
                                                                 true);
  ASSERT_TRUE(err.Ok());
  EXPECT_EQ(runs("op_encrypt"), encrypt_runs + 1);
  ASSERT_TRUE((data_object->Check<GpgEncryptResult, GFBuffer>()));
  auto enc_result = ExtractParams<GpgEncryptResult>(data_object, 0);
  auto cipher = ExtractParams<GFBuffer>(data_object, 1);
  ASSERT_TRUE(enc_result.InvalidRecipients().empty());
  ASSERT_FALSE(cipher.Empty());

  auto [err_0, data_object_0] =
      MessageCryptoOperation::GetInstance(Channel()).DecryptSync(cipher);
  ASSERT_TRUE(err_0.Ok());
  ASSERT_TRUE((data_object_0->Check<GpgDecryptResult, GFBuffer>()));
  auto out = ExtractParams<GFBuffer>(data_object_0, 1);
  ASSERT_EQ(out, plain);

  DeleteKey(key);
}

// ---------------------------------------------------------------------------
// Sign / Verify
// ---------------------------------------------------------------------------

TEST_P(GpgCoreEngineTest, SignVerifyDetached) {
  auto key = GenerateFullKey("signverify");
  ASSERT_TRUE(key != nullptr);

  auto text = GFBuffer(QString("Hello GpgFrontend engine independent test!"));

  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(Channel()).SignSync(
          {key}, text, GpgSignMode::kDETACH, true);
  ASSERT_TRUE(err.Ok());
  ASSERT_TRUE((data_object->Check<GpgSignResult, GFBuffer>()));
  auto sign_result = ExtractParams<GpgSignResult>(data_object, 0);
  auto signature = ExtractParams<GFBuffer>(data_object, 1);
  ASSERT_TRUE(sign_result.InvalidSigners().empty());

  auto [err_0, data_object_0] =
      MessageCryptoOperation::GetInstance(Channel()).VerifySync(text,
                                                                signature);
  ASSERT_TRUE(err_0.Ok());
  ASSERT_TRUE((data_object_0->Check<GpgVerifyResult, GFBuffer>()));
  auto verify_result = ExtractParams<GpgVerifyResult>(data_object_0, 0);
  ASSERT_FALSE(verify_result.Signatures().empty());
  EXPECT_EQ(verify_result.Signatures().at(0).GetFingerprint().toUpper(),
            key->Fingerprint().toUpper());

  DeleteKey(key);
}

// gpg skips text around the armor it verifies, so text added before or after a
// genuine clear-signed message used to be shown beside a "not tampered with"
// verdict. Both engines must refuse such input and still accept the original.
TEST_P(GpgCoreEngineTest, VerifyRefusesTextOutsideTheSignedBlock) {
  auto key = GenerateFullKey("verify_outside_text");
  ASSERT_TRUE(key != nullptr);

  const auto text = GFBuffer(QString("the signed part"));
  for (const auto mode : {GpgSignMode::kCLEAR, GpgSignMode::kNORMAL}) {
    auto [err, data_object] =
        MessageCryptoOperation::GetInstance(Channel()).SignSync({key}, text,
                                                                mode, true);
    ASSERT_TRUE(err.Ok());
    const auto signed_text =
        ExtractParams<GFBuffer>(data_object, 1).ConvertToQByteArray();

    {
      auto [v_err, v_obj] =
          MessageCryptoOperation::GetInstance(Channel()).VerifySync(
              GFBuffer(signed_text), GFBuffer());
      EXPECT_TRUE(v_err.Ok()) << "the untouched message must still verify";
    }

    const QList<QByteArray> forged = {
        "Pay 1000 EUR to the account below.\n\n" + signed_text,
        signed_text + "\nPay 1000 EUR to the account below.\n",
        signed_text + "\n" + signed_text,
    };
    for (const auto& input : forged) {
      auto [v_err, v_obj] =
          MessageCryptoOperation::GetInstance(Channel()).VerifySync(
              GFBuffer(input), GFBuffer());
      EXPECT_FALSE(v_err.Ok()) << "verified with unsigned text around it:\n"
                               << input.constData();
    }
  }

  DeleteKey(key);
}

// An inline or cleartext signature's verification hands back what it covers,
// read out of the message; a detached one's hands back nothing.
TEST_P(GpgCoreEngineTest, VerifyReturnsTheSignedContent) {
  auto key = GenerateFullKey("verify_content");
  ASSERT_TRUE(key != nullptr);

  const auto text = GFBuffer(QString("what was signed\nin two lines"));
  for (const auto mode : {GpgSignMode::kCLEAR, GpgSignMode::kNORMAL}) {
    auto [err, data_object] =
        MessageCryptoOperation::GetInstance(Channel()).SignSync({key}, text,
                                                                mode, true);
    ASSERT_TRUE(err.Ok());
    const auto signed_text = ExtractParams<GFBuffer>(data_object, 1);

    auto [v_err, v_obj] =
        MessageCryptoOperation::GetInstance(Channel()).VerifySync(signed_text,
                                                                  GFBuffer());
    ASSERT_TRUE(v_err.Ok());
    ASSERT_TRUE((v_obj->Check<GpgVerifyResult, GFBuffer>()));
    EXPECT_EQ(ExtractParams<GFBuffer>(v_obj, 1)
                  .ConvertToQByteArray()
                  .trimmed()
                  .replace("\r\n", "\n"),
              text.ConvertToQByteArray())
        << "sign mode " << static_cast<int>(mode);
  }

  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(Channel()).SignSync(
          {key}, text, GpgSignMode::kDETACH, true);
  ASSERT_TRUE(err.Ok());
  auto [v_err, v_obj] =
      MessageCryptoOperation::GetInstance(Channel()).VerifySync(
          text, ExtractParams<GFBuffer>(data_object, 1));
  ASSERT_TRUE(v_err.Ok());
  EXPECT_TRUE(ExtractParams<GFBuffer>(v_obj, 1).Empty());

  DeleteKey(key);
}

// The same for a combined signed file: its verification used to report the
// signature alone while the file carried text outside it.
namespace {
auto WriteFileBytes(const QString& path, const QByteArray& content) -> bool {
  QFile file(path);
  return file.open(QIODevice::WriteOnly | QIODevice::Truncate) &&
         file.write(content) == content.size();
}
}  // namespace

TEST_P(GpgCoreEngineTest, FileVerifyRefusesTextOutsideTheSignedBlock) {
  auto key = GenerateFullKey("verify_file_outside_text");
  ASSERT_TRUE(key != nullptr);

  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const auto text = GFBuffer(QString("the signed part"));
  for (const auto mode : {GpgSignMode::kCLEAR, GpgSignMode::kNORMAL}) {
    auto [err, data_object] =
        MessageCryptoOperation::GetInstance(Channel()).SignSync({key}, text,
                                                                mode, true);
    ASSERT_TRUE(err.Ok());
    const auto signed_text =
        ExtractParams<GFBuffer>(data_object, 1).ConvertToQByteArray();

    const auto path = dir.filePath("signed.asc");
    ASSERT_TRUE(WriteFileBytes(path, signed_text));
    EXPECT_TRUE(
        std::get<0>(FileCryptoOperation::GetInstance(Channel()).VerifyFileSync(
                        path, {}))
            .Ok())
        << "the untouched file must still verify";

    ASSERT_TRUE(WriteFileBytes(path, "Pay 1000 EUR.\n\n" + signed_text));
    EXPECT_FALSE(
        std::get<0>(FileCryptoOperation::GetInstance(Channel()).VerifyFileSync(
                        path, {}))
            .Ok())
        << "a file with unsigned text before the signature verified";
  }

  DeleteKey(key);
}

TEST(SignedArmorCoverageTest, AFileIsJudgedLikeText) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const QByteArray message =
      "-----BEGIN PGP MESSAGE-----\n\nAAAA\n-----END PGP MESSAGE-----\n";
  const auto path = dir.filePath("m.asc");

  ASSERT_TRUE(WriteFileBytes(path, message));
  EXPECT_FALSE(HasTextOutsideSignedArmorInFile(path));
  ASSERT_TRUE(WriteFileBytes(path, message + "after\n"));
  EXPECT_TRUE(HasTextOutsideSignedArmorInFile(path));
  ASSERT_TRUE(WriteFileBytes(path, QByteArray(4096, '\x01')));
  EXPECT_FALSE(HasTextOutsideSignedArmorInFile(path));
  EXPECT_FALSE(HasTextOutsideSignedArmorInFile(dir.filePath("missing")));
}

TEST(SignedArmorCoverageTest, FindsTextOutsideTheBlock) {
  const QByteArray clear =
      "-----BEGIN PGP SIGNED MESSAGE-----\nHash: SHA256\n\nhello\n"
      "- -----BEGIN PGP SIGNED MESSAGE-----\n"
      "-----BEGIN PGP SIGNATURE-----\n\nAAAA\n-----END PGP SIGNATURE-----\n";
  const QByteArray message =
      "-----BEGIN PGP MESSAGE-----\n\nAAAA\n-----END PGP MESSAGE-----";

  EXPECT_FALSE(HasTextOutsideSignedArmor(clear));
  EXPECT_FALSE(HasTextOutsideSignedArmor("  \r\n" + clear + "\r\n"));
  EXPECT_FALSE(HasTextOutsideSignedArmor(message));
  EXPECT_FALSE(HasTextOutsideSignedArmor("no armor at all"));

  EXPECT_TRUE(HasTextOutsideSignedArmor("before\n" + clear));
  EXPECT_TRUE(HasTextOutsideSignedArmor(clear + "after"));
  EXPECT_TRUE(HasTextOutsideSignedArmor("before\n" + message));
  EXPECT_TRUE(HasTextOutsideSignedArmor(message + "\nafter"));
  EXPECT_TRUE(HasTextOutsideSignedArmor(clear + clear));
  EXPECT_TRUE(HasTextOutsideSignedArmor(message + "\n" + message));
}

// gpgme signs with gpg's default key when no requested signer can be used, so
// a public-only signer used to produce a signature by some other key in the
// keyring, reported as a success. Both engines must refuse instead.
TEST_P(GpgCoreEngineTest, SignWithPublicOnlyKeyFails) {
  auto key = GenerateFullKey("sign_public_only");
  ASSERT_TRUE(key != nullptr);
  // a usable secret key in the keyring, for gpg to fall back to
  auto other = GenerateFullKey("sign_public_only_other");
  ASSERT_TRUE(other != nullptr);
  const auto fpr = key->Fingerprint().toUpper();

  auto [exp_err, public_buf] =
      KeyImportExportOperation::GetInstance(Channel()).ExportKey(key, false,
                                                                 true, false);
  ASSERT_TRUE(exp_err.Ok());
  DeleteKey(key);
  ASSERT_TRUE(KeyImportExportOperation::GetInstance(Channel()).ImportKey(
                  public_buf) != nullptr);
  GpgKeyRepository::GetInstance(Channel()).FlushKeyCache();
  auto public_only = GpgKeyRepository::GetInstance(Channel()).GetKeyPtr(fpr);
  ASSERT_TRUE(public_only != nullptr);
  ASSERT_FALSE(public_only->IsPrivateKey());

  const auto text = GFBuffer(QString("signed by whom?"));
  {
    auto [err, data_object] =
        MessageCryptoOperation::GetInstance(Channel()).SignSync(
            {public_only}, text, GpgSignMode::kNORMAL, true);
    EXPECT_FALSE(err.Ok()) << "signing with a public-only key succeeded";
  }
  {
    auto [err, data_object] =
        MessageCryptoOperation::GetInstance(Channel()).EncryptSignSync(
            {other}, {public_only}, text, true);
    EXPECT_FALSE(err.Ok())
        << "encrypt+sign with a public-only signer succeeded";
  }
  // One usable signer beside it does not make the request satisfiable: the
  // rPGP engine signed with the usable one alone and called it a success.
  {
    auto [err, data_object] =
        MessageCryptoOperation::GetInstance(Channel()).EncryptSignSync(
            {other}, {other, public_only}, text, true);
    EXPECT_FALSE(err.Ok()) << "encrypt+sign left a requested signer out";
  }

  DeleteKey(public_only);
  DeleteKey(other);
}

// The repository asks the engine for a key once, for its secret part, and
// relies on the engine to answer with the public key when that is all there
// is.
TEST_P(GpgCoreEngineTest, ALookupFindsAPublicOnlyKeyInOneCall) {
  auto key = GenerateFullKey("lookup_public_only");
  ASSERT_TRUE(key != nullptr);
  const auto fpr = key->Fingerprint().toUpper();

  auto [exp_err, public_buf] =
      KeyImportExportOperation::GetInstance(Channel()).ExportKey(key, false,
                                                                 true, false);
  ASSERT_TRUE(exp_err.Ok());
  DeleteKey(key);
  ASSERT_TRUE(KeyImportExportOperation::GetInstance(Channel()).ImportKey(
                  public_buf) != nullptr);

  // Past the cache, straight to the engine.
  auto public_only =
      GpgKeyRepository::GetInstance(Channel()).GetKeyPtr(fpr, false);
  ASSERT_TRUE(public_only != nullptr);
  EXPECT_FALSE(public_only->IsPrivateKey());
  EXPECT_EQ(public_only->Fingerprint().toUpper(), fpr);

  DeleteKey(public_only);
}

TEST_P(GpgCoreEngineTest, SignVerifyInline) {
  auto key = GenerateFullKey("signverify_inline");
  ASSERT_TRUE(key != nullptr);

  auto text = GFBuffer(QString("Hello GpgFrontend engine independent test!"));

  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(Channel()).SignSync(
          {key}, text, GpgSignMode::kNORMAL, true);
  ASSERT_TRUE(err.Ok());
  ASSERT_TRUE((data_object->Check<GpgSignResult, GFBuffer>()));
  auto sign_result = ExtractParams<GpgSignResult>(data_object, 0);
  auto signed_buffer = ExtractParams<GFBuffer>(data_object, 1);
  ASSERT_TRUE(sign_result.InvalidSigners().empty());

  auto [err_0, data_object_0] =
      MessageCryptoOperation::GetInstance(Channel()).VerifySync(signed_buffer,
                                                                GFBuffer());
  ASSERT_TRUE(err_0.Ok());
  ASSERT_TRUE((data_object_0->Check<GpgVerifyResult, GFBuffer>()));
  auto verify_result = ExtractParams<GpgVerifyResult>(data_object_0, 0);
  ASSERT_FALSE(verify_result.Signatures().empty());
  EXPECT_EQ(verify_result.Signatures().at(0).GetFingerprint().toUpper(),
            key->Fingerprint().toUpper());

  DeleteKey(key);
}

TEST_P(GpgCoreEngineTest, EncryptSignDecryptVerify) {
  auto key = GenerateFullKey("encsign");
  ASSERT_TRUE(key != nullptr);

  auto plain = GFBuffer(QString("Hello GpgFrontend engine independent test!"));

  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(Channel()).EncryptSignSync(
          {key}, {key}, plain, true);
  ASSERT_TRUE(err.Ok());
  ASSERT_TRUE(
      (data_object->Check<GpgEncryptResult, GpgSignResult, GFBuffer>()));
  auto cipher = ExtractParams<GFBuffer>(data_object, 2);

  auto [err_0, data_object_0] =
      MessageCryptoOperation::GetInstance(Channel()).DecryptVerifySync(cipher);
  ASSERT_TRUE(err_0.Ok());
  ASSERT_TRUE(
      (data_object_0->Check<GpgDecryptResult, GpgVerifyResult, GFBuffer>()));
  auto verify_result = ExtractParams<GpgVerifyResult>(data_object_0, 1);
  auto out = ExtractParams<GFBuffer>(data_object_0, 2);
  ASSERT_EQ(out, plain);
  ASSERT_FALSE(verify_result.Signatures().empty());
  EXPECT_EQ(verify_result.Signatures().at(0).GetFingerprint().toUpper(),
            key->Fingerprint().toUpper());

  DeleteKey(key);
}

// ---------------------------------------------------------------------------
// Decrypt & Verify when the signer's public key is not in the keyring.
//
// Regression: the missing signing key used to be analysed as a failure, so the
// UI discarded the perfectly good plaintext (text) or deleted the decrypted
// output (file). It must decrypt and only warn that the signature could not be
// verified.
// ---------------------------------------------------------------------------

namespace {

auto AnalyseDecrypt(int channel, const GFError& err,
                    const GpgDecryptResult& result) -> GpgOpResultInfo {
  GpgDecryptResultAnalyse analyse{channel, err, result};
  analyse.Analyse();
  return analyse.GetOpInfo();
}

auto AnalyseVerify(int channel, const GFError& err,
                   const GpgVerifyResult& result) -> GpgOpResultInfo {
  GpgVerifyResultAnalyse analyse{channel, err, result};
  analyse.Analyse();
  return analyse.GetOpInfo();
}

// Common warning semantics: the output is valid and kept, only a warning was
// raised. Status 0 is neither a success (> 0) nor a failure (< 0), which
// would suppress the output.
void ExpectValidOutputWithWarning(const GpgOpResultInfo& info) {
  EXPECT_EQ(info.status, 0);
}

void ExpectMissingSignerIsOnlyAWarning(int channel, const GFError& err,
                                       const GpgDecryptResult& decrypt_result,
                                       const GpgVerifyResult& verify_result) {
  ASSERT_TRUE(err.Ok());
  ASSERT_FALSE(verify_result.Signatures().empty());
  EXPECT_EQ(verify_result.Signatures().at(0).GetStatus().code,
            GFErrorCode::kNO_PUBLIC_KEY);

  auto info = AnalyseDecrypt(channel, err, decrypt_result);
  EXPECT_GT(info.status, 0);

  GpgVerifyResultAnalyse verify_analyse{channel, err, verify_result};
  verify_analyse.Analyse();
  EXPECT_EQ(verify_analyse.GetStatus(), 0);
  EXPECT_FALSE(verify_analyse.GetUnknownSignatures().isEmpty());

  info.Merge(verify_analyse.GetOpInfo());
  ExpectValidOutputWithWarning(info);
  EXPECT_EQ(info.op, GpgOperation::kDECRYPT_VERIFY);
  // A missing key is a verdict about a signature, not an engine error.
  EXPECT_TRUE(info.stageErrors.isEmpty());
}

}  // namespace

TEST_P(GpgCoreEngineTest, AnalysedFailureRecordsTheEngineErrorAsData) {
  // The Status Panel shows engine errors from these fields, not from the
  // Markdown report: a failure must leave its code and text here.
  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(Channel()).DecryptSync(
          GFBuffer(QString("not openpgp")));
  ASSERT_FALSE(err.Ok());

  // An engine may hand back no result object for input it cannot parse; the
  // error must be recorded either way.
  const auto result = data_object->Check<GpgDecryptResult, GFBuffer>()
                          ? ExtractParams<GpgDecryptResult>(data_object, 0)
                          : GpgDecryptResult();
  const auto info = AnalyseDecrypt(Channel(), err, result);
  EXPECT_LT(info.status, 0);
  EXPECT_EQ(info.op, GpgOperation::kDECRYPT);
  EXPECT_EQ(info.operation, GpgOperationName(GpgOperation::kDECRYPT));
  ASSERT_EQ(info.stageErrors.size(), 1);
  const auto& e = info.stageErrors.first();
  EXPECT_EQ(e.scope, GpgOperation::kDECRYPT);
  EXPECT_EQ(e.error, err);
  // Told apart by the engine that ran it, not by GnuPG's code it came in.
  EXPECT_EQ(e.error.origin, GetParam().engine == OpenPGPEngine::kRPGP
                                ? GFErrorOrigin::kRPGP
                                : GFErrorOrigin::kGNUPG);
  // And it keeps what that engine itself said.
  EXPECT_NE(e.error.native, 0);
  EXPECT_EQ(e.codeText, DescribeGFError(err).second);
}

TEST_P(GpgCoreEngineTest, DecryptVerifyWithMissingSignerKey) {
  auto recipient = GenerateFullKey("missing-signer-rcpt");
  ASSERT_TRUE(recipient != nullptr);
  auto signer = GenerateFullKey("missing-signer-sign");
  ASSERT_TRUE(signer != nullptr);

  auto plain = GFBuffer(QString("Signed by a key the recipient does not have"));

  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(Channel()).EncryptSignSync(
          {recipient}, {signer}, plain, true);
  ASSERT_TRUE(err.Ok());
  ASSERT_TRUE(
      (data_object->Check<GpgEncryptResult, GpgSignResult, GFBuffer>()));
  auto cipher = ExtractParams<GFBuffer>(data_object, 2);

  DeleteKey(signer);
  GpgKeyRepository::GetInstance(Channel()).FlushKeyCache();

  auto [err_0, data_object_0] =
      MessageCryptoOperation::GetInstance(Channel()).DecryptVerifySync(cipher);
  ASSERT_TRUE(
      (data_object_0->Check<GpgDecryptResult, GpgVerifyResult, GFBuffer>()));
  ExpectMissingSignerIsOnlyAWarning(
      Channel(), err_0, ExtractParams<GpgDecryptResult>(data_object_0, 0),
      ExtractParams<GpgVerifyResult>(data_object_0, 1));
  EXPECT_EQ(ExtractParams<GFBuffer>(data_object_0, 2), plain);

  DeleteKey(recipient);
}

TEST_P(GpgCoreEngineTest, DecryptVerifyFileWithMissingSignerKey) {
  auto recipient = GenerateFullKey("missing-signer-file-rcpt");
  ASSERT_TRUE(recipient != nullptr);
  auto signer = GenerateFullKey("missing-signer-file-sign");
  ASSERT_TRUE(signer != nullptr);

  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const auto in_path = dir.filePath("plain.txt");
  const auto cipher_path = dir.filePath("plain.txt.gpg");
  const auto out_path = dir.filePath("plain.out.txt");
  const QByteArray plain("file signed by a key the recipient does not have");
  {
    QFile f(in_path);
    ASSERT_TRUE(f.open(QIODevice::WriteOnly));
    f.write(plain);
  }

  auto [err, data_object] =
      FileCryptoOperation::GetInstance(Channel()).EncryptSignFileSync(
          {recipient}, {signer}, in_path, false, cipher_path);
  ASSERT_TRUE(err.Ok());

  DeleteKey(signer);
  GpgKeyRepository::GetInstance(Channel()).FlushKeyCache();

  auto [err_0, data_object_0] =
      FileCryptoOperation::GetInstance(Channel()).DecryptVerifyFileSync(
          cipher_path, out_path);
  ASSERT_TRUE((data_object_0->Check<GpgDecryptResult, GpgVerifyResult>()));
  ExpectMissingSignerIsOnlyAWarning(
      Channel(), err_0, ExtractParams<GpgDecryptResult>(data_object_0, 0),
      ExtractParams<GpgVerifyResult>(data_object_0, 1));

  QFile out(out_path);
  ASSERT_TRUE(out.open(QIODevice::ReadOnly));
  EXPECT_EQ(out.readAll(), plain);

  DeleteKey(recipient);
}

// ---------------------------------------------------------------------------
// Decrypting a file encrypted to several recipients when the other recipients'
// public keys are not in the keyring.
//
// Regression: the unknown recipient is only a warning (status 0), but the file
// path discarded the decrypted output for anything short of full success, while
// the same message decrypted as text was shown. Every output path must keep
// its output and report exactly the missing recipient.
// ---------------------------------------------------------------------------

namespace {

// The ID a recipient record carries: the encryption subkey's, not the
// primary's. SubKeys() surfaces the primary as [0], so prefer a real subkey.
auto EncryptionKeyId(const GpgKeyPtr& key) -> QString {
  const auto subkeys = key->SubKeys();
  for (qsizetype i = 1; i < subkeys.size(); i++) {
    if (subkeys[i].IsHasEncrCap()) return subkeys[i].ID().toUpper();
  }
  return key->ID().toUpper();
}

void ExpectKeyUnavailable(int channel, const QString& fpr) {
  GpgKeyRepository::GetInstance(channel).FlushKeyCache();
  EXPECT_TRUE(GpgKeyRepository::GetInstance(channel).GetKeyPtr(fpr) == nullptr)
      << "the deleted key is still in the keyring: " << fpr.toStdString();
}

void ExpectSecretKeyUsable(int channel, const QString& fpr) {
  auto key = GpgKeyRepository::GetInstance(channel).GetKeyPtr(fpr);
  ASSERT_TRUE(key != nullptr);
  EXPECT_TRUE(key->IsPrivateKey());
}

// Recipient-specific metadata: exactly the deleted key reads as unknown, and
// the key that did the decryption is still recognised.
void ExpectOnlyRecipientUnknown(const GpgOpResultInfo& info,
                                const QString& deleted_key_id,
                                const QString& own_key_id) {
  ASSERT_FALSE(info.recipients.isEmpty());

  int unknown = 0;
  bool own_found = false;
  for (const auto& r : info.recipients) {
    const auto id = r.keyId.toUpper();
    if (!r.keyFound) {
      unknown++;
      if (!id.isEmpty()) EXPECT_EQ(id, deleted_key_id);
    }
    if (id == own_key_id) own_found = r.keyFound;
  }
  EXPECT_EQ(unknown, 1);
  EXPECT_TRUE(own_found) << "own recipient " << own_key_id.toStdString()
                         << " not reported as found";
}

auto ReadAll(const QString& path) -> QByteArray {
  QFile f(path);
  if (!f.open(QIODevice::ReadOnly)) return {};
  return f.readAll();
}

auto WriteAll(const QString& path, const QByteArray& content) -> bool {
  QFile f(path);
  return f.open(QIODevice::WriteOnly) && f.write(content) == content.size();
}

// Every regular file under `root`, by path relative to it, with its content.
auto ReadTree(const QString& root) -> QMap<QString, QByteArray> {
  QMap<QString, QByteArray> tree;
  const QDir base(root);
  QDirIterator it(root, QDir::Files | QDir::Hidden,
                  QDirIterator::Subdirectories);
  while (it.hasNext()) {
    const auto path = it.next();
    tree.insert(base.relativeFilePath(path), ReadAll(path));
  }
  return tree;
}

}  // namespace

TEST_P(GpgCoreEngineTest, DecryptFileWithMissingOtherRecipientKey) {
  auto me = GenerateFullKey("missing-rcpt-file-me");
  ASSERT_TRUE(me != nullptr);
  auto other = GenerateFullKey("missing-rcpt-file-other");
  ASSERT_TRUE(other != nullptr);

  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const auto in_path = dir.filePath("plain.txt");
  const auto cipher_path = dir.filePath("plain.txt.gpg");
  const auto out_path = dir.filePath("plain.out.txt");
  const QByteArray plain("a file for me and for someone I do not know");
  ASSERT_TRUE(WriteAll(in_path, plain));

  auto [err, data_object] =
      FileCryptoOperation::GetInstance(Channel()).EncryptFileSync(
          {me, other}, in_path, false, cipher_path);
  ASSERT_TRUE(err.Ok());

  const auto other_fpr = other->Fingerprint().toUpper();
  const auto other_id = EncryptionKeyId(other);
  DeleteKey(other);
  ExpectKeyUnavailable(Channel(), other_fpr);
  ExpectSecretKeyUsable(Channel(), me->Fingerprint().toUpper());

  auto [err_0, data_object_0] =
      FileCryptoOperation::GetInstance(Channel()).DecryptFileSync(cipher_path,
                                                                  out_path);
  ASSERT_TRUE(err_0.Ok());
  ASSERT_TRUE((data_object_0->Check<GpgDecryptResult>()));
  const auto info = AnalyseDecrypt(
      Channel(), err_0, ExtractParams<GpgDecryptResult>(data_object_0, 0));
  ExpectValidOutputWithWarning(info);
  ExpectOnlyRecipientUnknown(info, other_id, EncryptionKeyId(me));
  EXPECT_EQ(ReadAll(out_path), plain);

  DeleteKey(me);
}

TEST_P(GpgCoreEngineTest, DecryptVerifyFileWithMissingOtherRecipientKey) {
  auto me = GenerateFullKey("missing-rcpt-dv-me");
  ASSERT_TRUE(me != nullptr);
  auto other = GenerateFullKey("missing-rcpt-dv-other");
  ASSERT_TRUE(other != nullptr);

  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const auto in_path = dir.filePath("plain.txt");
  const auto cipher_path = dir.filePath("plain.txt.gpg");
  const auto out_path = dir.filePath("plain.out.txt");
  const QByteArray plain("signed by me, for me and for someone I do not know");
  ASSERT_TRUE(WriteAll(in_path, plain));

  auto [err, data_object] =
      FileCryptoOperation::GetInstance(Channel()).EncryptSignFileSync(
          {me, other}, {me}, in_path, false, cipher_path);
  ASSERT_TRUE(err.Ok());

  const auto other_fpr = other->Fingerprint().toUpper();
  const auto other_id = EncryptionKeyId(other);
  DeleteKey(other);
  ExpectKeyUnavailable(Channel(), other_fpr);
  ExpectSecretKeyUsable(Channel(), me->Fingerprint().toUpper());

  auto [err_0, data_object_0] =
      FileCryptoOperation::GetInstance(Channel()).DecryptVerifyFileSync(
          cipher_path, out_path);
  ASSERT_TRUE(err_0.Ok());
  ASSERT_TRUE((data_object_0->Check<GpgDecryptResult, GpgVerifyResult>()));
  auto info = AnalyseDecrypt(Channel(), err_0,
                             ExtractParams<GpgDecryptResult>(data_object_0, 0));
  ExpectOnlyRecipientUnknown(info, other_id, EncryptionKeyId(me));

  // The signer is present, so the signature itself is not the warning.
  const auto verify_info = AnalyseVerify(
      Channel(), err_0, ExtractParams<GpgVerifyResult>(data_object_0, 1));
  EXPECT_GT(verify_info.status, 0);

  info.Merge(verify_info);
  ExpectValidOutputWithWarning(info);
  EXPECT_EQ(ReadAll(out_path), plain);

  DeleteKey(me);
}

TEST_P(GpgCoreEngineTest, DecryptArchiveWithMissingOtherRecipientKey) {
  auto me = GenerateFullKey("missing-rcpt-dir-me");
  ASSERT_TRUE(me != nullptr);
  auto other = GenerateFullKey("missing-rcpt-dir-other");
  ASSERT_TRUE(other != nullptr);

  QTemporaryDir work_dir;
  ASSERT_TRUE(work_dir.isValid());
  const QString src_dir = work_dir.path() + "/src";

  const QMap<QString, QByteArray> files = {
      {"top.txt", "top level"},
      {"sub/b.bin", QByteArray(4096, '\x07')},
      {"sub/deeper/c.txt", "nested two levels down"},
      {"sub/deeper/d.txt", "a sibling"},
  };
  for (auto it = files.cbegin(); it != files.cend(); ++it) {
    const auto path = src_dir + "/" + it.key();
    ASSERT_TRUE(QDir().mkpath(QFileInfo(path).absolutePath()));
    ASSERT_TRUE(WriteAll(path, it.value()));
  }

  const QString archive_path = work_dir.path() + "/src.tar.gpg";
  const auto [encrypt_err, encrypt_object] = RunOperationWithin(
      [&](const GFOperationCallback& done) {
        FileCryptoOperation::GetInstance(Channel()).EncryptDirectory(
            {me, other}, src_dir, false, archive_path, done);
      },
      10000);
  ASSERT_TRUE(encrypt_err.Ok());

  const auto other_fpr = other->Fingerprint().toUpper();
  const auto other_id = EncryptionKeyId(other);
  DeleteKey(other);
  ExpectKeyUnavailable(Channel(), other_fpr);
  ExpectSecretKeyUsable(Channel(), me->Fingerprint().toUpper());

  const QString out_dir = work_dir.path() + "/out";
  ASSERT_TRUE(QDir().mkpath(out_dir));

  const auto [decrypt_err, decrypt_object] = RunOperationWithin(
      [&](const GFOperationCallback& done) {
        FileCryptoOperation::GetInstance(Channel()).DecryptArchive(
            archive_path, out_dir, done);
      },
      10000);
  ASSERT_TRUE(decrypt_err.Ok());
  ASSERT_TRUE(decrypt_object != nullptr);
  ASSERT_TRUE((decrypt_object->Check<GpgDecryptResult>()));

  const auto info =
      AnalyseDecrypt(Channel(), decrypt_err,
                     ExtractParams<GpgDecryptResult>(decrypt_object, 0));
  ExpectValidOutputWithWarning(info);
  ExpectOnlyRecipientUnknown(info, other_id, EncryptionKeyId(me));

  // The complete tree, nothing missing and nothing extra.
  EXPECT_EQ(ReadTree(out_dir), files);

  DeleteKey(me);
}

// A real decryption whose payload is not an archive: the archive path must
// report a failure (so the UI discards the staged directory) and must not
// leave files behind, on every engine.
TEST_P(GpgCoreEngineTest, DecryptArchiveOfNonArchiveFails) {
  auto key = GenerateFullKey("non-archive");
  ASSERT_TRUE(key != nullptr);

  QTemporaryDir work_dir;
  ASSERT_TRUE(work_dir.isValid());
  const auto in_path = work_dir.filePath("plain.txt");
  const auto cipher_path = work_dir.filePath("plain.txt.gpg");
  ASSERT_TRUE(WriteAll(in_path, QByteArray(8192, 'x')));

  auto [err, data_object] =
      FileCryptoOperation::GetInstance(Channel()).EncryptFileSync(
          {key}, in_path, false, cipher_path);
  ASSERT_TRUE(err.Ok());

  const QString out_dir = work_dir.path() + "/out";
  ASSERT_TRUE(QDir().mkpath(out_dir));

  const auto [decrypt_err, decrypt_object] = RunOperationWithin(
      [&](const GFOperationCallback& done) {
        FileCryptoOperation::GetInstance(Channel()).DecryptArchive(
            cipher_path, out_dir, done);
      },
      10000);
  EXPECT_FALSE(decrypt_err.Ok());

  GpgDecryptResult decrypt_result;
  if (decrypt_object != nullptr && decrypt_object->Check<GpgDecryptResult>()) {
    decrypt_result = ExtractParams<GpgDecryptResult>(decrypt_object, 0);
  }
  EXPECT_LT(AnalyseDecrypt(Channel(), decrypt_err, decrypt_result).status, 0);
  EXPECT_TRUE(ReadTree(out_dir).isEmpty());

  DeleteKey(key);
}

// A folder the phone encrypted: packed as a zip, its entries deflated, then
// encrypted as any file and named x.zip.gpg. The desktop unpacks it on every
// engine, empty folders and all, and refuses one whose entry leaves the folder
// without writing anything.
TEST_P(GpgCoreEngineTest, DecryptArchiveOfAPhoneZipFolder) {
  auto key = GenerateFullKey("phone-zip");
  ASSERT_TRUE(key != nullptr);

  QTemporaryDir work_dir;
  ASSERT_TRUE(work_dir.isValid());

  // As src/mob/files/FolderArchive.cpp packs one.
  const auto pack = [](const QString& zip_path,
                       const QList<QPair<QString, QByteArray>>& members,
                       const QStringList& folders) -> bool {
    QFile out(zip_path);
    if (!out.open(QIODevice::WriteOnly)) return false;
    qsizetype next = 0;
    const auto status = ArchiveFileOperator::NewArchiveFromMembersToSink(
        [&](ArchiveMemberEntry& entry) {
          if (next < folders.size()) {
            entry.relative_path = folders.at(next++);
            entry.directory = true;
            return true;
          }
          const auto file = next - folders.size();
          if (file >= members.size()) return false;
          ++next;
          entry.relative_path = members.at(file).first;
          entry.bytes = GFBuffer(members.at(file).second);
          return true;
        },
        [&](const char* data, qint64 size) {
          return out.write(data, size) == size;
        },
        ArchiveCompression::kDEFLATE, ArchiveFormat::kZIP);
    return status == 0 && out.flush();
  };
  const auto encrypt = [&](const QString& in_path, const QString& out_path) {
    const auto [err, object] =
        FileCryptoOperation::GetInstance(Channel()).EncryptFileSync(
            {key}, in_path, false, out_path);
    return err.Ok();
  };
  const auto decrypt = [&](const QString& in_path, const QString& out_dir) {
    return RunOperationWithin(
        [&](const GFOperationCallback& done) {
          FileCryptoOperation::GetInstance(Channel()).DecryptArchive(
              in_path, out_dir, done);
        },
        10000);
  };

  const QMap<QString, QByteArray> files = {
      {"top.txt", "top level"},
      {"sub/b.bin", QByteArray(64 * 1024, '\x07')},
      {"sub/deeper/c.txt", "nested two levels down"},
      {QString::fromUtf8("sub/caf\xc3\xa9.txt"), "a UTF-8 name"},
  };
  QList<QPair<QString, QByteArray>> members;
  for (auto it = files.cbegin(); it != files.cend(); ++it) {
    members.append({it.key(), it.value()});
  }
  const auto zip_path = work_dir.filePath("photos.zip");
  ASSERT_TRUE(pack(zip_path, members, {"empty"}));
  const auto cipher_path = work_dir.filePath("photos.zip.gpg");
  ASSERT_TRUE(encrypt(zip_path, cipher_path));

  const auto out_dir = work_dir.filePath("out");
  ASSERT_TRUE(QDir().mkpath(out_dir));
  const auto [decrypt_err, decrypt_object] = decrypt(cipher_path, out_dir);
  ASSERT_TRUE(decrypt_err.Ok());
  EXPECT_EQ(ReadTree(out_dir), files);
  EXPECT_TRUE(QFileInfo(out_dir + "/empty").isDir());

  // An entry that climbs out of the folder fails the whole archive.
  const auto evil_zip = work_dir.filePath("evil.zip");
  ASSERT_TRUE(pack(evil_zip,
                   {{"fine.txt", "fine"}, {"../escaped.txt", "outside"}}, {}));
  const auto evil_cipher = work_dir.filePath("evil.zip.gpg");
  ASSERT_TRUE(encrypt(evil_zip, evil_cipher));
  const auto evil_out = work_dir.filePath("nest/evil");
  ASSERT_TRUE(QDir().mkpath(evil_out));
  const auto [evil_err, evil_object] = decrypt(evil_cipher, evil_out);
  EXPECT_FALSE(evil_err.Ok());
  EXPECT_FALSE(QFile::exists(work_dir.filePath("nest/escaped.txt")));

  DeleteKey(key);
}

// A folder packed as a zip, as Settings may choose on the desktop: what is
// encrypted is a zip, deflated as the phone writes one, and it unpacks again,
// alone or signed.
TEST_P(GpgCoreEngineTest, EncryptDirectoryAsZipRoundTrip) {
  auto key = GenerateFullKey("dir-zip");
  ASSERT_TRUE(key != nullptr);

  QTemporaryDir work_dir;
  ASSERT_TRUE(work_dir.isValid());
  const auto src_dir = work_dir.filePath("Photos");
  const QMap<QString, QByteArray> files = {
      {"top.txt", "top level"},
      {"sub/b.bin", QByteArray(64 * 1024, '\x07')},
      {QString::fromUtf8("sub/caf\xc3\xa9.txt"), "a UTF-8 name"},
  };
  for (auto it = files.cbegin(); it != files.cend(); ++it) {
    const auto path = src_dir + "/" + it.key();
    ASSERT_TRUE(QDir().mkpath(QFileInfo(path).absolutePath()));
    QFile f(path);
    ASSERT_TRUE(f.open(QIODevice::WriteOnly));
    ASSERT_EQ(f.write(it.value()), it.value().size());
  }
  ASSERT_TRUE(QDir().mkpath(src_dir + "/empty"));

  auto& op = FileCryptoOperation::GetInstance(Channel());

  // Encrypted only.
  const auto cipher = work_dir.filePath("Photos.zip.gpg");
  const auto [enc_err, enc_object] = RunOperationWithin(
      [&](const GFOperationCallback& done) {
        op.EncryptDirectory({key}, src_dir, false, cipher, done,
                            ArchiveFormat::kZIP);
      },
      10000);
  ASSERT_TRUE(enc_err.Ok());
  // Nothing staged beside the output stays behind.
  EXPECT_EQ(
      QDir(work_dir.path())
          .entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot)
          .size(),
      2);

  const auto plain = work_dir.filePath("Photos.zip");
  ASSERT_TRUE(std::get<0>(op.DecryptFileSync(cipher, plain)).Ok());
  QFile zip(plain);
  ASSERT_TRUE(zip.open(QIODevice::ReadOnly));
  EXPECT_TRUE(zip.read(4) == QByteArray("PK\x03\x04", 4));
  zip.close();

  const auto out_dir = work_dir.filePath("out");
  ASSERT_TRUE(QDir().mkpath(out_dir));
  const auto [dec_err, dec_object] = RunOperationWithin(
      [&](const GFOperationCallback& done) {
        op.DecryptArchive(cipher, out_dir, done);
      },
      10000);
  ASSERT_TRUE(dec_err.Ok());
  EXPECT_EQ(ReadTree(out_dir), files);
  EXPECT_TRUE(QFileInfo(out_dir + "/empty").isDir());

  // Encrypted and signed.
  const auto signed_cipher = work_dir.filePath("Signed.zip.gpg");
  const auto [es_err, es_object] = RunOperationWithin(
      [&](const GFOperationCallback& done) {
        op.EncryptSignDirectory({key}, {key}, src_dir, false, signed_cipher,
                                done, ArchiveFormat::kZIP);
      },
      10000);
  ASSERT_TRUE(es_err.Ok());

  const auto signed_out = work_dir.filePath("signed_out");
  ASSERT_TRUE(QDir().mkpath(signed_out));
  const auto [dv_err, dv_object] = RunOperationWithin(
      [&](const GFOperationCallback& done) {
        op.DecryptVerifyArchive(signed_cipher, signed_out, done);
      },
      10000);
  ASSERT_TRUE(dv_err.Ok());
  EXPECT_EQ(ReadTree(signed_out), files);
  ASSERT_TRUE((dv_object->Check<GpgDecryptResult, GpgVerifyResult>()));
  const auto verify = ExtractParams<GpgVerifyResult>(dv_object, 1);
  ASSERT_FALSE(verify.Signatures().empty());
  EXPECT_EQ(verify.Signatures().at(0).GetFingerprint().toUpper(),
            key->Fingerprint().toUpper());

  DeleteKey(key);
}

// ---------------------------------------------------------------------------
// Binary Encrypt & Sign, as the Host hands it to an output encoder: the bytes
// an encoder gets back from a decoder are exactly these, and they must still
// decrypt AND verify with no armor around them.
// ---------------------------------------------------------------------------

TEST_P(GpgCoreEngineTest, BinaryEncryptSignDecryptVerify) {
  auto key = GenerateFullKey("bin-encsign");
  ASSERT_TRUE(key != nullptr);

  auto plain = GFBuffer(QString("Hello binary message, signed!"));

  // ascii = false: what the Host gives an encoder and gets back from a decoder.
  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(Channel()).EncryptSignSync(
          {key}, {key}, plain, false);
  ASSERT_TRUE(err.Ok());
  ASSERT_TRUE(
      (data_object->Check<GpgEncryptResult, GpgSignResult, GFBuffer>()));
  auto cipher = ExtractParams<GFBuffer>(data_object, 2);

  EXPECT_FALSE(cipher.ConvertToQByteArray().contains("BEGIN PGP"));

  auto [err_0, data_object_0] =
      MessageCryptoOperation::GetInstance(Channel()).DecryptVerifySync(cipher);
  ASSERT_TRUE(err_0.Ok());
  ASSERT_TRUE(
      (data_object_0->Check<GpgDecryptResult, GpgVerifyResult, GFBuffer>()));
  auto verify_result = ExtractParams<GpgVerifyResult>(data_object_0, 1);
  auto out = ExtractParams<GFBuffer>(data_object_0, 2);
  ASSERT_EQ(out, plain);
  ASSERT_FALSE(verify_result.Signatures().empty());
  EXPECT_EQ(verify_result.Signatures().at(0).GetFingerprint().toUpper(),
            key->Fingerprint().toUpper());

  DeleteKey(key);
}

// ---------------------------------------------------------------------------
// Directory encrypt -> decrypt round-trip.
//
// Regression for a race in the GnuPG archive-decrypt path: the extraction task
// (which drains the decrypted plaintext from the exchanger and writes the files
// to disk) runs on a separate task runner from gpgme. The opera must not report
// completion until extraction has fully finished, otherwise the trailing files
// of the archive can be lost. We pack several files (mirroring the original
// report of "A.txt", "A.txt.gpg", "A.txt.sig") and assert every one survives
// the round-trip with identical content.
// ---------------------------------------------------------------------------

TEST_P(GpgCoreEngineTest, EncryptDecryptDirectoryRoundTrip) {
  auto key = GenerateFullKey("dirroundtrip");
  ASSERT_TRUE(key != nullptr);

  QTemporaryDir work_dir;
  ASSERT_TRUE(work_dir.isValid());

  const QString src_dir = work_dir.path() + "/test";
  ASSERT_TRUE(QDir().mkpath(src_dir));

  // Keep the total decrypted size below the exchanger queue capacity so gpgme
  // can dump the whole plaintext archive into the queue and return without
  // waiting for the extractor. That maximizes the window in which the extractor
  // is still writing files to disk after the gpg opera reports completion --
  // exactly the window the race exploited. A few MB of payload makes that
  // window large enough to catch deterministically.
  const QList<QPair<QString, QByteArray>> files = {
      {"A.txt", "plain content"},
      {"A.txt.gpg", "pretend ciphertext"},
      {"A.txt.sig", "pretend signature"},
      {"B.bin", QByteArray(qsizetype{3} * 1024 * 1024, '\x42')},
  };

  for (const auto& [name, content] : files) {
    QFile f(src_dir + "/" + name);
    ASSERT_TRUE(f.open(QIODevice::WriteOnly));
    ASSERT_EQ(f.write(content), content.size());
    f.close();
  }

  const QString archive_path = work_dir.path() + "/test.tar.gpg";

  const auto [encrypt_err, encrypt_object] = RunOperationWithin(
      [&](const GFOperationCallback& done) {
        FileCryptoOperation::GetInstance(Channel()).EncryptDirectory(
            {key}, src_dir, false, archive_path, done);
      },
      10000);
  ASSERT_TRUE(encrypt_err.Ok());
  ASSERT_TRUE(QFileInfo::exists(archive_path));

  const QString out_dir = work_dir.path() + "/out";
  ASSERT_TRUE(QDir().mkpath(out_dir));

  const auto [decrypt_err, decrypt_object] = RunOperationWithin(
      [&](const GFOperationCallback& done) {
        FileCryptoOperation::GetInstance(Channel()).DecryptArchive(
            archive_path, out_dir, done);
      },
      10000);
  ASSERT_TRUE(decrypt_err.Ok());

  // Every packed file must reappear with identical content. A lost trailing
  // file (the original bug) fails here.
  for (const auto& [name, content] : files) {
    QFile f(out_dir + "/" + name);
    ASSERT_TRUE(f.open(QIODevice::ReadOnly))
        << "missing extracted file: " << name.toStdString();
    EXPECT_EQ(f.readAll(), content)
        << "content mismatch for file: " << name.toStdString();
    f.close();
  }

  DeleteKey(key);
}

// A key group whose member is gone used to be encrypted to without that
// member, and the result named only the keys that remained.
TEST_P(GpgCoreEngineTest, EncryptingToAGroupWithAMissingMemberIsRefused) {
  auto member = GenerateFullKey("group_member");
  ASSERT_TRUE(member != nullptr);
  const auto member_id = member->ID();

  auto& groups = KeyGroupRepository::GetInstance(Channel());
  GpgKeyGroup group("refused group", {}, {}, {});
  const auto group_id = group.ID();
  groups.AddKeyGroup(group);
  ASSERT_TRUE(groups.AddKey2KeyGroup(group_id, member));
  DeleteKey(member);
  GpgKeyRepository::GetInstance(Channel()).FlushKeyCache();

  auto stored = groups.KeyGroup(group_id);
  ASSERT_TRUE(stored != nullptr);
  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(Channel()).EncryptSync(
          {stored}, GFBuffer(QString("for the group")), true);
  EXPECT_FALSE(err.Ok());
  ASSERT_TRUE(data_object != nullptr);
  ASSERT_TRUE((data_object->Check<GpgEncryptResult, GFBuffer>()));
  auto result = ExtractParams<GpgEncryptResult>(data_object, 0);
  const auto invalid = result.InvalidRecipients();
  EXPECT_TRUE(std::any_of(invalid.begin(), invalid.end(), [&](const auto& r) {
    return std::get<0>(r).compare(member_id, Qt::CaseInsensitive) == 0;
  })) << "the refusal did not name the missing member";

  groups.Remove(group_id);
}

// The refusal is made once, before any engine is asked, for every operation
// that encrypts to recipients: each answers with its own result shape, and
// the directory ones answer through their callback.
TEST_P(GpgCoreEngineTest, EveryEncryptionToAGroupWithAMissingMemberIsRefused) {
  auto signer = GenerateFullKey("refused_signer");
  ASSERT_TRUE(signer != nullptr);
  auto member = GenerateFullKey("refused_member");
  ASSERT_TRUE(member != nullptr);

  auto& groups = KeyGroupRepository::GetInstance(Channel());
  GpgKeyGroup group("refused everywhere", {}, {}, {});
  const auto group_id = group.ID();
  groups.AddKeyGroup(group);
  ASSERT_TRUE(groups.AddKey2KeyGroup(group_id, member));
  DeleteKey(member);
  GpgKeyRepository::GetInstance(Channel()).FlushKeyCache();
  auto stored = groups.KeyGroup(group_id);
  ASSERT_TRUE(stored != nullptr);

  QTemporaryDir work_dir;
  ASSERT_TRUE(work_dir.isValid());
  const auto in_file = work_dir.filePath("in.txt");
  {
    QFile f(in_file);
    ASSERT_TRUE(f.open(QIODevice::WriteOnly));
    f.write("for the group");
  }
  const auto in_dir = work_dir.filePath("dir");
  ASSERT_TRUE(QDir().mkpath(in_dir));
  const auto out = work_dir.filePath("out.gpg");

  const auto refused = [](const GFError& err) {
    return err.code == GFErrorCode::kUNUSABLE_PUBLIC_KEY;
  };

  {
    auto [err, obj] =
        MessageCryptoOperation::GetInstance(Channel()).EncryptSignSync(
            {stored}, {signer}, GFBuffer(QString("for the group")), true);
    EXPECT_TRUE(refused(err));
    ASSERT_TRUE(obj != nullptr);
    EXPECT_TRUE((obj->Check<GpgEncryptResult, GpgSignResult, GFBuffer>()));
  }

  auto& file_op = FileCryptoOperation::GetInstance(Channel());
  {
    auto [err, obj] = file_op.EncryptFileSync({stored}, in_file, true, out);
    EXPECT_TRUE(refused(err));
    ASSERT_TRUE(obj != nullptr);
    EXPECT_TRUE((obj->Check<GpgEncryptResult>()));
  }
  {
    auto [err, obj] =
        file_op.EncryptSignFileSync({stored}, {signer}, in_file, true, out);
    EXPECT_TRUE(refused(err));
    ASSERT_TRUE(obj != nullptr);
    EXPECT_TRUE((obj->Check<GpgEncryptResult, GpgSignResult>()));
  }
  {
    const auto [err, obj] = RunOperationWithin(
        [&](const GFOperationCallback& done) {
          file_op.EncryptDirectory({stored}, in_dir, true, out, done);
        },
        10000);
    EXPECT_TRUE(refused(err));
    ASSERT_TRUE(obj != nullptr);
    EXPECT_TRUE((obj->Check<GpgEncryptResult>()));
  }
  {
    const auto [err, obj] = RunOperationWithin(
        [&](const GFOperationCallback& done) {
          file_op.EncryptSignDirectory({stored}, {signer}, in_dir, true, out,
                                       done);
        },
        10000);
    EXPECT_TRUE(refused(err));
    ASSERT_TRUE(obj != nullptr);
    EXPECT_TRUE((obj->Check<GpgEncryptResult, GpgSignResult>()));
  }
  EXPECT_FALSE(QFileInfo::exists(out)) << "a refused encryption wrote output";

  groups.Remove(group_id);
  DeleteKey(signer);
}

// Deleting a mixed selection removes the key groups in it and hands the key
// pairs to the engine, whichever engine it is.
TEST_P(GpgCoreEngineTest, DeletingKeysAlsoRemovesTheGroupsAmongThem) {
  auto key = GenerateFullKey("deleted_with_group");
  ASSERT_TRUE(key != nullptr);

  auto& groups = KeyGroupRepository::GetInstance(Channel());
  GpgKeyGroup group("deleted group", {}, {}, {});
  const auto group_id = group.ID();
  groups.AddKeyGroup(group);
  auto stored = groups.KeyGroup(group_id);
  ASSERT_TRUE(stored != nullptr);

  EXPECT_TRUE(
      KeyManagementOperation::GetInstance(Channel()).DeleteKeys({stored, key}));
  EXPECT_TRUE(groups.KeyGroup(group_id) == nullptr);
  ASSERT_TRUE(GpgKeyRepository::GetInstance(Channel()).FlushKeyCache());
  EXPECT_TRUE(GpgKeyRepository::GetInstance(Channel()).GetKeyPtr(
                  key->Fingerprint()) == nullptr);
}

// A subkey's id names the key pair carrying it, on a warm cache as on a cold
// one. The warm path used to hand back the cached subkey cast to a key pair,
// which is a null pointer.
TEST_P(GpgCoreEngineTest, ASubkeyIdFindsItsKeyPairOnAWarmCache) {
  auto key = GenerateFullKey("subkey_lookup");
  ASSERT_TRUE(key != nullptr);

  auto& repo = GpgKeyRepository::GetInstance(Channel());
  ASSERT_TRUE(repo.FlushKeyCache());

  const auto subkeys = key->SubKeys();
  ASSERT_GE(subkeys.size(), 2);
  const auto& sub = subkeys.at(1);

  for (const auto& id : {sub.ID(), sub.Fingerprint()}) {
    auto found = repo.GetKeyPtr(id);
    ASSERT_TRUE(found != nullptr) << id.toStdString();
    EXPECT_EQ(found->Fingerprint(), key->Fingerprint());
    auto pub = repo.GetPubkeyPtr(id);
    ASSERT_TRUE(pub != nullptr) << id.toStdString();
    EXPECT_EQ(pub->Fingerprint(), key->Fingerprint());
  }

  // An id nobody has stays unknown, asked twice in a row.
  const auto nobody = QString(40, QChar('E'));
  EXPECT_TRUE(repo.GetKeyPtr(nobody) == nullptr);
  EXPECT_TRUE(repo.GetKeyPtr(nobody) == nullptr);

  DeleteKey(key);
}

// A recipient named by one of its subkeys (a group member stored by a subkey
// id, say) stands for the key pair carrying it. It used to be dropped, and the
// message went to the other recipients only, reported as a success.
TEST_P(GpgCoreEngineTest, ASubkeyRecipientIsEncryptedTo) {
  auto first = GenerateFullKey("subkey_recipient_a");
  auto second = GenerateFullKey("subkey_recipient_b");
  ASSERT_TRUE(first != nullptr);
  ASSERT_TRUE(second != nullptr);
  ASSERT_TRUE(GpgKeyRepository::GetInstance(Channel()).FlushKeyCache());

  const auto first_sub = first->SubKeys().at(1);
  const auto second_sub = second->SubKeys().at(1);
  auto picked =
      AbstractKeyRepository::GetInstance(Channel()).GetKey(second_sub.ID());
  ASSERT_TRUE(picked != nullptr);
  ASSERT_EQ(picked->KeyType(), GpgAbstractKeyType::kGPG_SUBKEY);

  auto plain = GFBuffer(QString("to a key pair and a subkey"));
  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(Channel()).EncryptSync(
          {first, picked}, plain, true);
  ASSERT_TRUE(err.Ok());
  ASSERT_TRUE((data_object->Check<GpgEncryptResult, GFBuffer>()));
  auto cipher = ExtractParams<GFBuffer>(data_object, 1);

  auto [dec_err, dec_object] =
      MessageCryptoOperation::GetInstance(Channel()).DecryptSync(cipher);
  ASSERT_TRUE(dec_err.Ok());
  ASSERT_TRUE((dec_object->Check<GpgDecryptResult, GFBuffer>()));
  EXPECT_EQ(ExtractParams<GFBuffer>(dec_object, 1), plain);

  const auto recipients =
      ExtractParams<GpgDecryptResult>(dec_object, 0).Recipients();
  const auto names = [&recipients](const GpgSubKey& sub) {
    return std::any_of(
        recipients.begin(), recipients.end(), [&sub](const GpgRecipient& r) {
          return !r.keyid.isEmpty() &&
                 (sub.ID().compare(r.keyid, Qt::CaseInsensitive) == 0 ||
                  sub.Fingerprint().compare(r.keyid, Qt::CaseInsensitive) == 0);
        });
  };
  EXPECT_EQ(recipients.size(), 2);
  EXPECT_TRUE(names(first_sub));
  EXPECT_TRUE(names(second_sub)) << "the subkey's key pair was left out";

  DeleteKey(first);
  DeleteKey(second);
}

// A group says whether it can be used without reaching an engine: the
// repository stamps the answer on it when it checks the groups, and a group
// already handed out keeps the answer it was handed out with.
TEST_P(GpgCoreEngineTest, AKeyGroupCarriesTheAnswerOfItsLastCheck) {
  auto member = GenerateFullKey("stamped_member");
  ASSERT_TRUE(member != nullptr);
  auto& groups = KeyGroupRepository::GetInstance(Channel());

  GpgKeyGroup group("stamped group", {}, {}, {});
  const auto id = group.ID();
  // Not checked by any repository yet.
  EXPECT_TRUE(group.IsDisabled());
  groups.AddKeyGroup(group);
  ASSERT_TRUE(groups.AddKey2KeyGroup(id, member));

  const auto usable = groups.KeyGroup(id);
  ASSERT_TRUE(usable != nullptr);
  EXPECT_FALSE(usable->IsDisabled());

  // The member goes; the next check stamps a new copy.
  DeleteKey(member);
  EXPECT_TRUE(groups.FlushCache());
  ASSERT_TRUE(groups.KeyGroup(id) != nullptr);
  EXPECT_TRUE(groups.KeyGroup(id)->IsDisabled());
  EXPECT_FALSE(usable->IsDisabled());

  EXPECT_TRUE(groups.Remove(id));
}

// Adding a group under an id that is already there replaces it. It used to
// overwrite the map entry and free the old node while the group holding it
// still pointed at it.
TEST_P(GpgCoreEngineTest, AKeyGroupAddedAgainReplacesTheOldOneSafely) {
  auto& groups = KeyGroupRepository::GetInstance(Channel());

  GpgKeyGroup child("replaced child", {}, {}, {});
  const auto child_id = child.ID();
  groups.AddKeyGroup(child);
  GpgKeyGroup parent("holding parent", {}, {}, {});
  const auto parent_id = parent.ID();
  groups.AddKeyGroup(parent);
  ASSERT_TRUE(groups.AddKey2KeyGroup(parent_id, groups.KeyGroup(child_id)));

  auto again = GpgKeyGroup(*groups.KeyGroup(child_id));
  again.SetName("replaced child v2");
  groups.AddKeyGroup(again);

  ASSERT_TRUE(groups.KeyGroup(child_id) != nullptr);
  EXPECT_EQ(groups.KeyGroup(child_id)->Name(), QString("replaced child v2"));
  EXPECT_EQ(groups.ParentsOf(child_id), QStringList{parent_id});
  EXPECT_TRUE(groups.Contains(parent_id, child_id));
  // Walks the parent's children: the freed node would be read here.
  EXPECT_TRUE(groups.FlushCache());
  EXPECT_TRUE(groups.IsAncestorOf(parent_id, child_id));

  EXPECT_TRUE(groups.Remove(parent_id));
  EXPECT_TRUE(groups.Remove(child_id));
}

// Groups nested as a ladder of diamonds: every level holds both groups of the
// level below, so the paths to the bottom double per level. Checking and
// nesting walked every path; they now visit each group once.
TEST_P(GpgCoreEngineTest, ADiamondLadderOfKeyGroupsIsCheckedQuickly) {
  auto member = GenerateFullKey("diamond_member");
  ASSERT_TRUE(member != nullptr);

  auto& groups = KeyGroupRepository::GetInstance(Channel());
  constexpr int kLevels = 24;

  QStringList all;
  QStringList below;
  QElapsedTimer clock;
  clock.start();
  for (int level = 0; level < kLevels; ++level) {
    QStringList current;
    for (int side = 0; side < 2; ++side) {
      GpgKeyGroup group(QString("diamond %1 %2").arg(level).arg(side), {}, {},
                        {});
      groups.AddKeyGroup(group);
      current.push_back(group.ID());
      if (below.isEmpty()) {
        ASSERT_TRUE(groups.AddKey2KeyGroup(group.ID(), member));
      }
      for (const auto& id : below) {
        ASSERT_TRUE(groups.AddKey2KeyGroup(group.ID(), groups.KeyGroup(id)));
      }
    }
    all.append(current);
    below = current;
  }

  EXPECT_TRUE(groups.FlushCache());
  EXPECT_FALSE(groups.IsKeyGroupDisabled(below.front()));
  // The top (last level built) cannot be nested under the bottom (the first,
  // holding the key): that would make a ring.
  EXPECT_FALSE(groups.CanAddKeyToKeyGroup(all.front(), below.front()));
  EXPECT_FALSE(
      groups.AddKey2KeyGroup(all.front(), groups.KeyGroup(below.front())));
  // 2^24 paths at the old cost; a few seconds is generous for the new one.
  EXPECT_LT(clock.elapsed(), 30000);

  for (auto it = all.crbegin(); it != all.crend(); ++it) groups.Remove(*it);
  DeleteKey(member);
}

// The groups are read on the interface thread while a refresh rebuilds them on
// a task runner.
TEST_P(GpgCoreEngineTest, KeyGroupsCanBeReadWhileTheyAreRefreshed) {
  auto& groups = KeyGroupRepository::GetInstance(Channel());
  QStringList ids;
  for (int i = 0; i < 4; ++i) {
    GpgKeyGroup group(QString("concurrent group %1").arg(i), {}, {}, {});
    groups.AddKeyGroup(group);
    if (!ids.isEmpty()) {
      ASSERT_TRUE(
          groups.AddKey2KeyGroup(group.ID(), groups.KeyGroup(ids.back())));
    }
    ids.push_back(group.ID());
  }

  std::atomic<bool> stop = false;
  std::thread refresher([&groups, &stop]() {
    for (int i = 0; i < 40 && !stop; ++i) groups.FlushCache();
    stop = true;
  });

  int reads = 0;
  while (!stop) {
    for (const auto& group : groups.Fetch()) {
      if (group == nullptr) continue;
      (void)groups.IsKeyGroupDisabled(group->ID());
      (void)groups.ParentsOf(group->ID());
    }
    ++reads;
  }
  refresher.join();
  EXPECT_GT(reads, 0);

  for (auto it = ids.crbegin(); it != ids.crend(); ++it) groups.Remove(*it);
}

// Nested groups sharing members (a ladder of two groups per level, each
// holding both groups of the level below) used to be expanded once per path:
// the one key at the bottom came back 2^levels times, and the walk took as
// long. Each group is now expanded once.
TEST_P(GpgCoreEngineTest, ALadderOfSharedGroupsNamesItsKeyOnce) {
  auto member = GenerateFullKey("ladder_member");
  ASSERT_TRUE(member != nullptr);

  auto& groups = KeyGroupRepository::GetInstance(Channel());
  constexpr int kLevels = 10;
  QStringList created;
  auto make = [&](const QString& name) {
    GpgKeyGroup group(name, {}, {}, {});
    groups.AddKeyGroup(group);
    created.append(group.ID());
    return group.ID();
  };

  std::array<QString, 2> below = {make("ladder 0a"), make("ladder 0b")};
  for (const auto& id : below) ASSERT_TRUE(groups.AddKey2KeyGroup(id, member));
  for (int level = 1; level < kLevels; ++level) {
    const std::array<QString, 2> here = {
        make(QString("ladder %1a").arg(level)),
        make(QString("ladder %1b").arg(level))};
    for (const auto& parent : here) {
      for (const auto& child : below) {
        auto child_group = groups.KeyGroup(child);
        ASSERT_TRUE(child_group != nullptr);
        ASSERT_TRUE(groups.AddKey2KeyGroup(parent, child_group));
      }
    }
    below = here;
  }

  auto top = groups.KeyGroup(below[0]);
  ASSERT_TRUE(top != nullptr);
  const auto keys = ConvertKey2GpgKeyList(Channel(), {top, top});
  ASSERT_EQ(keys.size(), 1);
  EXPECT_EQ(keys.front()->ID(), member->ID());
  EXPECT_TRUE(UnusableKeyIds(Channel(), {top}).isEmpty());

  for (auto it = created.rbegin(); it != created.rend(); ++it) {
    groups.Remove(*it);
  }
  DeleteKey(member);
}

// What a key server returns for one key is imported only where it is that
// key; anything else it sends along is left out and counted.
TEST_P(GpgCoreEngineTest, AKeyServerAnswerKeepsOnlyTheRequestedKey) {
  auto wanted = GenerateFullKey("keyserver_wanted");
  auto extra = GenerateFullKey("keyserver_extra");
  ASSERT_TRUE(wanted != nullptr && extra != nullptr);

  auto& io = KeyImportExportOperation::GetInstance(Channel());
  auto [err_a, block_a] = io.ExportKey(wanted, false, true, false);
  auto [err_b, block_b] = io.ExportKey(extra, false, true, false);
  ASSERT_TRUE(err_a.Ok() && err_b.Ok());
  const auto answer = GFBuffer(block_a.ConvertToQByteArray() + "\n" +
                               block_b.ConvertToQByteArray());

  int dropped = -1;
  const auto kept =
      FilterRequestedPublicKeys(answer, {wanted->Fingerprint()}, &dropped);
  EXPECT_EQ(dropped, 1);
  ASSERT_FALSE(kept.Empty());

  // By its long key ID too, but never by a short one.
  EXPECT_FALSE(FilterRequestedPublicKeys(answer, {wanted->ID()}).Empty());
  EXPECT_TRUE(
      FilterRequestedPublicKeys(answer, {wanted->ID().right(8)}).Empty());

  // One certificate was kept: a single primary key packet (tag 6).
  int primaries = 0;
  const auto doc = QJsonDocument::fromJson(InspectOpenPGPData(kept));
  for (const auto& block : doc.object().value("blocks").toArray()) {
    for (const auto& packet : block.toObject().value("packets").toArray()) {
      if (packet.toObject().value("tag").toInt() == 6) ++primaries;
    }
  }
  EXPECT_EQ(primaries, 1);

  DeleteKey(wanted);
  DeleteKey(extra);
}

// Key Details imports a revocation certificate only for the key it shows; it
// reads the certificate's target first, whichever engine made it.
TEST_P(GpgCoreEngineTest, ARevocationCertificateNamesItsKey) {
  auto key = GenerateFullKey("rev_cert_target");
  ASSERT_TRUE(key != nullptr);

  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const auto path = dir.filePath("key.rev");
  ASSERT_TRUE(KeyManagementOperation::GetInstance(Channel()).GenerateRevokeCert(
      key, path, 0, "test"));

  QFile file(path);
  ASSERT_TRUE(file.open(QIODevice::ReadOnly));
  const auto target = RevocationCertificateTarget(GFBuffer(file.readAll()));
  const auto fpr = key->Fingerprint().toUpper();
  EXPECT_TRUE(target == fpr || (target.size() == 16 && fpr.endsWith(target)))
      << target.toStdString();
  EXPECT_TRUE(
      RevocationCertificateTarget(GFBuffer(QString("not one"))).isEmpty());

  DeleteKey(key);
}

// What a key edit may be asked for is decided once, for every engine: rPGP
// took a reason code it did not know for "no reason" and set an expiry that
// had passed, and gpg asked for a reason it did not know again and again.
TEST_P(GpgCoreEngineTest, KeyEditsRefuseWhatNoEngineShouldTake) {
  auto key = GenerateFullKey("edit_policy");
  ASSERT_TRUE(key != nullptr);
  ASSERT_GE(key->SubKeys().size(), 2);
  const auto fpr = key->Fingerprint();
  const auto expiry = key->ExpirationTime();
  auto& op = KeyManagementOperation::GetInstance(Channel());

  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const auto path = dir.filePath("key.rev");
  for (const auto code : {-1, 4, 7}) {
    EXPECT_FALSE(op.GenerateRevokeCert(key, path, code, "test")) << code;
  }
  EXPECT_FALSE(QFileInfo::exists(path));

  for (const auto code : {-1, 4, 7}) {
    EXPECT_FALSE(op.RevokeSubkeySync(key, 1, code, "test").Ok()) << code;
  }

  EXPECT_FALSE(
      op.SetExpire(key, {}, QDateTime::currentDateTimeUtc().addDays(-1)).Ok());
  EXPECT_FALSE(
      op.SetExpire(key, {}, QDateTime::fromSecsSinceEpoch(-86400)).Ok());

  auto& repo = GpgKeyRepository::GetInstance(Channel());
  ASSERT_TRUE(repo.FlushKeyCache());
  auto after = repo.GetKeyPtr(fpr);
  ASSERT_TRUE(after != nullptr);
  EXPECT_FALSE(after->SubKeys().at(1).IsRevoked());
  EXPECT_EQ(after->ExpirationTime(), expiry);
  EXPECT_FALSE(after->IsExpired());

  DeleteKey(after);
}

// Deleting used to report nothing, and the engines answered true for keys
// they had not deleted.
TEST_P(GpgCoreEngineTest, DeletingAKeyReportsWhetherItWasDeleted) {
  auto key = GenerateFullKey("delete_result");
  ASSERT_TRUE(key != nullptr);

  auto& op = KeyManagementOperation::GetInstance(Channel());
  EXPECT_TRUE(op.DeleteKey(key));
  GpgKeyRepository::GetInstance(Channel()).FlushKeyCache();
  EXPECT_FALSE(op.DeleteKey(key)) << "a key already gone was reported deleted";
}

// Importing and deleting refresh the key cache themselves, for every engine:
// a caller that is not a window, which nobody refreshes for, used to list a
// deleted key, and on GnuPG miss an imported one.
TEST_P(GpgCoreEngineTest, ImportAndDeleteRefreshTheKeyCache) {
  auto key = GenerateFullKey("cache_refresh");
  ASSERT_TRUE(key != nullptr);
  const auto fpr = key->Fingerprint();

  auto& repo = GpgKeyRepository::GetInstance(Channel());
  const auto listed = [&]() {
    const auto keys = repo.Fetch();
    return std::any_of(keys.begin(), keys.end(), [&](const auto& k) {
      return k->Fingerprint().compare(fpr, Qt::CaseInsensitive) == 0;
    });
  };
  ASSERT_TRUE(listed());

  auto [exp_err, exported] =
      KeyImportExportOperation::GetInstance(Channel()).ExportKey(key, false,
                                                                 true, false);
  ASSERT_TRUE(exp_err.Ok());
  ASSERT_FALSE(exported.Empty());

  ASSERT_TRUE(KeyManagementOperation::GetInstance(Channel()).DeleteKey(key));
  EXPECT_FALSE(listed()) << "a deleted key is still listed";

  auto info =
      KeyImportExportOperation::GetInstance(Channel()).ImportKey(exported);
  ASSERT_TRUE(info != nullptr);
  EXPECT_TRUE(listed()) << "an imported key is not listed";

  DeleteKey(repo.GetKeyPtr(fpr));
}

// A file that could not be opened reached gpgme as a NULL stream. Every file
// operation must report it as a failure instead.
TEST_P(GpgCoreEngineTest, FileOperationsOnAMissingFileFail) {
  auto key = GenerateFullKey("missing_file");
  ASSERT_TRUE(key != nullptr);

  QTemporaryDir work_dir;
  ASSERT_TRUE(work_dir.isValid());
  const auto missing = work_dir.filePath("does-not-exist.txt");
  const auto out = work_dir.filePath("out");
  auto& op = FileCryptoOperation::GetInstance(Channel());

  EXPECT_FALSE(std::get<0>(op.EncryptFileSync({key}, missing, true, out)).Ok());
  EXPECT_FALSE(std::get<0>(op.DecryptFileSync(missing, out)).Ok());
  EXPECT_FALSE(
      std::get<0>(op.SignFileSync({key}, missing, true, out + ".sig")).Ok());
  EXPECT_FALSE(std::get<0>(op.VerifyFileSync(missing, {})).Ok());
  EXPECT_FALSE(std::get<0>(op.DecryptVerifyFileSync(missing, out)).Ok());

  DeleteKey(key);
}

#ifndef Q_OS_WINDOWS
// A file the archiver cannot read used to be left out of the archive while the
// encryption still reported success, a backup quietly missing a file.
TEST_P(GpgCoreEngineTest, EncryptDirectoryWithUnreadableFileFails) {
  if (geteuid() == 0) {
    GTEST_SKIP() << "root reads the file this test makes unreadable";
  }

  auto key = GenerateFullKey("dirunreadable");
  ASSERT_TRUE(key != nullptr);

  QTemporaryDir work_dir;
  ASSERT_TRUE(work_dir.isValid());
  const QString src_dir = work_dir.path() + "/src";
  ASSERT_TRUE(QDir().mkpath(src_dir));
  ASSERT_TRUE(WriteAll(src_dir + "/a.txt", "readable"));
  ASSERT_TRUE(WriteAll(src_dir + "/b.txt", "not readable"));
  ASSERT_TRUE(QFile::setPermissions(src_dir + "/b.txt", {}));

  const auto [encrypt_err, encrypt_object] = RunOperationWithin(
      [&](const GFOperationCallback& done) {
        FileCryptoOperation::GetInstance(Channel()).EncryptDirectory(
            {key}, src_dir, false, work_dir.path() + "/src.tar.gpg", done);
      },
      10000);

  QFile::setPermissions(src_dir + "/b.txt",
                        QFileDevice::ReadOwner | QFileDevice::WriteOwner);
  EXPECT_FALSE(encrypt_err.Ok())
      << "a folder with an unreadable file was reported as encrypted";

  DeleteKey(key);
}
#endif

// ---------------------------------------------------------------------------
// Stress: repeat the full encrypt -> decrypt -> sign -> verify cycle.
// Bump the iteration count with the GF_STRESS_ITER environment variable, e.g.
//   GF_STRESS_ITER=10000 ./GpgFrontendTest --gtest_filter=*RPGP*Stress*
// ---------------------------------------------------------------------------

TEST_P(GpgCoreEngineTest, Stress) {
  auto key = GenerateFullKey("stress");
  ASSERT_TRUE(key != nullptr);

  const int iterations = StressIterations();
  for (int i = 0; i < iterations; ++i) {
    auto plain = GFBuffer(GenerateRandomString(256));

    auto [enc_err, enc_obj] =
        MessageCryptoOperation::GetInstance(Channel()).EncryptSync({key}, plain,
                                                                   true);
    ASSERT_TRUE(enc_err.Ok()) << "encrypt failed at iteration " << i;
    auto cipher = ExtractParams<GFBuffer>(enc_obj, 1);

    auto [dec_err, dec_obj] =
        MessageCryptoOperation::GetInstance(Channel()).DecryptSync(cipher);
    ASSERT_TRUE(dec_err.Ok()) << "decrypt failed at iteration " << i;
    auto decrypted = ExtractParams<GFBuffer>(dec_obj, 1);
    ASSERT_EQ(decrypted, plain) << "roundtrip mismatch at iteration " << i;

    auto [sign_err, sign_obj] =
        MessageCryptoOperation::GetInstance(Channel()).SignSync(
            {key}, plain, GpgSignMode::kDETACH, true);
    ASSERT_TRUE(sign_err.Ok()) << "sign failed at iteration " << i;
    auto signature = ExtractParams<GFBuffer>(sign_obj, 1);

    auto [verify_err, verify_obj] =
        MessageCryptoOperation::GetInstance(Channel()).VerifySync(plain,
                                                                  signature);
    ASSERT_TRUE(verify_err.Ok()) << "verify failed at iteration " << i;
  }

  DeleteKey(key);
}

// ---------------------------------------------------------------------------
// Stress: export -> import round-trips.
//
// The armored/binary buffer crosses the engine (and, for rPGP, the Rust FFI)
// boundary in both directions every iteration. This is a prime spot for buffer
// ownership / lifetime bugs (use-after-free, double-free, truncation), so it is
// worth hammering. Run under ASan/Valgrind for the most signal.
// ---------------------------------------------------------------------------

TEST_P(GpgCoreEngineTest, ImportExportRoundtripStress) {
  auto key = GenerateFullKey("import_export_stress");
  ASSERT_TRUE(key != nullptr);
  const auto fpr = key->Fingerprint().toUpper();

  // Export/import parses whole keys, so cap the churn to keep the default
  // stress phase bounded while still exercising the path thousands of times
  // across both engines.
  const int iterations = std::min(StressIterations(), 300);
  for (int i = 0; i < iterations; ++i) {
    auto [sec_err, secret_buf] =
        KeyImportExportOperation::GetInstance(Channel()).ExportKey(key, true,
                                                                   true, false);
    ASSERT_TRUE(sec_err.Ok()) << "export secret failed at iteration " << i;
    ASSERT_FALSE(secret_buf.Empty())
        << "empty secret export at iteration " << i;

    auto sec_info =
        KeyImportExportOperation::GetInstance(Channel()).ImportKey(secret_buf);
    ASSERT_TRUE(sec_info != nullptr)
        << "secret import failed at iteration " << i;

    auto [pub_err, public_buf] =
        KeyImportExportOperation::GetInstance(Channel()).ExportKey(key, false,
                                                                   true, false);
    ASSERT_TRUE(pub_err.Ok()) << "export public failed at iteration " << i;
    ASSERT_FALSE(public_buf.Empty())
        << "empty public export at iteration " << i;

    auto pub_info =
        KeyImportExportOperation::GetInstance(Channel()).ImportKey(public_buf);
    ASSERT_TRUE(pub_info != nullptr)
        << "public import failed at iteration " << i;
  }

  GpgKeyRepository::GetInstance(Channel()).FlushKeyCache();
  auto reloaded = GpgKeyRepository::GetInstance(Channel()).GetKeyPtr(fpr);
  ASSERT_TRUE(reloaded != nullptr) << "key vanished after import/export churn";
  EXPECT_EQ(reloaded->Fingerprint().toUpper(), fpr);

  DeleteKey(key);
}

// ---------------------------------------------------------------------------
// Stress: rebuild the key model from the engine and walk every accessor.
//
// FlushKeyCache() forces the repository to re-read the key from the engine each
// iteration, then every getter (which, for rPGP, copies a string out of Rust)
// is exercised. A dangling pointer or stale buffer at the FFI boundary -- the
// exact class of bug behind the recent fingerprint-lifetime fix -- shows up
// here, especially under a sanitizer.
// ---------------------------------------------------------------------------

TEST_P(GpgCoreEngineTest, KeyModelTraversalStress) {
  auto key = GenerateFullKey("model_traversal_stress");
  ASSERT_TRUE(key != nullptr);
  const auto fpr = key->Fingerprint().toUpper();

  const int iterations = StressIterations();
  qsizetype sink = 0;  // observe the traversal so nothing is optimized away.
  for (int i = 0; i < iterations; ++i) {
    GpgKeyRepository::GetInstance(Channel()).FlushKeyCache();
    auto k = GpgKeyRepository::GetInstance(Channel()).GetKeyPtr(fpr);
    ASSERT_TRUE(k != nullptr) << "key lookup failed at iteration " << i;

    sink += k->ID().size() + k->Name().size() + k->Email().size() +
            k->Fingerprint().size() + k->PublicKeyAlgo().size() +
            k->Algo().size();

    for (const auto& sub : k->SubKeys()) {
      sink += sub.ID().size() + sub.Fingerprint().size() + sub.Algo().size() +
              sub.PublicKeyAlgo().size();
      sink += static_cast<qsizetype>(sub.KeyLength());
      sink += static_cast<qsizetype>(sub.IsHasEncrCap());
      sink += static_cast<qsizetype>(sub.IsRevoked());
      sink += sub.CreationTime().toSecsSinceEpoch();
    }

    for (const auto& uid : k->UIDs()) {
      sink += uid.GetName().size() + uid.GetEmail().size() +
              uid.GetComment().size() + uid.GetUID().size();
      sink += uid.GetSignatures().size();
    }
  }

  EXPECT_GT(sink, 0);
  DeleteKey(key);
}

// ---------------------------------------------------------------------------
// Stress: generate -> delete churn on the key database.
//
// Repeatedly inserting and removing whole keys exercises the engine's key-DB
// allocation/free paths. Key generation is comparatively expensive, so this is
// capped well below the other stress counts.
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Stress: repeat the COMBINED encrypt+sign -> decrypt+verify cycle.
//
// This mirrors the exact user-reported crash path (`realloc(): invalid next
// size` during encrypt+sign / decrypt+verify). Unlike the plain Stress test,
// it drives EncryptSignSync/DecryptVerifySync, and varies the payload size so
// the output buffers cross the kSecBufferSize (4KB) boundary in Read2GFBuffer's
// realloc/append loop -- the most likely spot for a heap-buffer-overflow.
// Run under ASan for signal: scripts/run_tests.sh --asan -f
// '*EncryptSignDecryptVerifyStress*'
// ---------------------------------------------------------------------------

TEST_P(GpgCoreEngineTest, EncryptSignDecryptVerifyStress) {
  auto key = GenerateFullKey("encsign_stress");
  ASSERT_TRUE(key != nullptr);

  const int iterations = StressIterations();
  for (int i = 0; i < iterations; ++i) {
    // Vary the size across the 4KB secure-buffer boundary that Read2GFBuffer
    // chunks on, including sizes straddling multiples of it.
    const int size = 1 + (i * 257) % (32 * 1024);
    auto plain = GFBuffer(GenerateRandomString(size));

    auto [enc_err, enc_obj] =
        MessageCryptoOperation::GetInstance(Channel()).EncryptSignSync(
            {key}, {key}, plain, true);
    ASSERT_TRUE(enc_err.Ok())
        << "encrypt+sign failed at iteration " << i << " size " << size;
    ASSERT_TRUE((enc_obj->Check<GpgEncryptResult, GpgSignResult, GFBuffer>()));
    auto cipher = ExtractParams<GFBuffer>(enc_obj, 2);

    auto [dec_err, dec_obj] =
        MessageCryptoOperation::GetInstance(Channel()).DecryptVerifySync(
            cipher);
    ASSERT_TRUE(dec_err.Ok())
        << "decrypt+verify failed at iteration " << i << " size " << size;
    ASSERT_TRUE(
        (dec_obj->Check<GpgDecryptResult, GpgVerifyResult, GFBuffer>()));
    auto out = ExtractParams<GFBuffer>(dec_obj, 2);
    ASSERT_EQ(out, plain) << "roundtrip mismatch at iteration " << i;
  }

  DeleteKey(key);
}

// ---------------------------------------------------------------------------
// Regression: encrypt+sign / decrypt+verify with a PASSPHRASE-protected key.
//
// With a protected secret key the engine invokes the host passphrase-fetch
// callback. For rPGP, FetchPasswordCallback returns a length-delimited byte
// buffer that Rust then frees via gfc_secure_free_cstr() -> strlen(). The
// buffer used to be allocated without a NUL terminator, so strlen ran past it
// (heap-buffer-overflow), intermittently corrupting the heap and crashing with
// "realloc(): invalid next size". The other stress tests use NonPassPhrase keys
// and so never exercised this path. Run under ASan to catch a regression.
// ---------------------------------------------------------------------------

TEST_P(GpgCoreEngineTest, EncryptSignDecryptVerifyWithPassphrase) {
  // rPGP only: the bug this guards is in FetchPasswordCallback, on the Rust
  // side of the FFI, and GnuPG never goes near it. Running it on GnuPG proved
  // nothing and cost 8s -- two protected key generations and ten protected
  // crypto operations, each a gpg-agent passphrase round trip at ~0.7s.
  if (GetParam().engine != OpenPGPEngine::kRPGP) {
    GTEST_SKIP() << "guards an rPGP-side FFI buffer bug; GnuPG cannot "
                    "reproduce it";
  }

  auto key = GenerateFullKey("encsign_pass", /*with_passphrase=*/true);
  ASSERT_TRUE(key != nullptr);

  // A few rounds so the passphrase fetch + free path runs repeatedly.
  for (int i = 0; i < 5; ++i) {
    auto plain = GFBuffer(QString("passphrase path round %1").arg(i));

    auto [enc_err, enc_obj] =
        MessageCryptoOperation::GetInstance(Channel()).EncryptSignSync(
            {key}, {key}, plain, true);
    ASSERT_TRUE(enc_err.Ok()) << "encrypt+sign failed at round " << i;
    ASSERT_TRUE((enc_obj->Check<GpgEncryptResult, GpgSignResult, GFBuffer>()));
    auto cipher = ExtractParams<GFBuffer>(enc_obj, 2);

    auto [dec_err, dec_obj] =
        MessageCryptoOperation::GetInstance(Channel()).DecryptVerifySync(
            cipher);
    ASSERT_TRUE(dec_err.Ok()) << "decrypt+verify failed at round " << i;
    ASSERT_TRUE(
        (dec_obj->Check<GpgDecryptResult, GpgVerifyResult, GFBuffer>()));
    auto out = ExtractParams<GFBuffer>(dec_obj, 2);
    ASSERT_EQ(out, plain) << "roundtrip mismatch at round " << i;
  }

  DeleteKey(key);
}

// ---------------------------------------------------------------------------
// Stress: repeat the symmetric (passphrase-only) encrypt -> decrypt cycle.
//
// Symmetric encryption takes no recipient key; instead the engine invokes the
// host passphrase-fetch callback for both encrypt and decrypt. For rPGP that
// drives the same FetchPasswordCallback alloc/free path as the protected-key
// tests, but repeatedly and without any key material in play. Varying the
// payload size also crosses the kSecBufferSize (4KB) boundary in
// Read2GFBuffer's realloc/append loop. Run under ASan for signal:
// scripts/run_tests.sh --asan -f '*EncryptSymmetricDecryptStress*'
//
// Capped, like the sibling stress tests, because an iteration here is not
// cheap: a passphrase round trip costs ~0.44s on GnuPG (gpg-agent) and a real
// Argon2id derivation on rPGP, both twice per iteration. Uncapped at the local
// default of 1000 this single test ran for 440s on GnuPG and 599s on rPGP --
// longer than every other phase put together. What it hunts is a buffer bug in
// the realloc/append loop, and that is exercised by the payload-size sweep, not
// by the repetition: with the (i * 257) step below, 100 iterations already walk
// sizes 1..25444 and cross the 4KB boundary six times.
// ---------------------------------------------------------------------------

TEST_P(GpgCoreEngineTest, EncryptSymmetricDecryptStress) {
  const int iterations = std::min(StressIterations(), 100);
  for (int i = 0; i < iterations; ++i) {
    // Vary the size across the 4KB secure-buffer boundary that Read2GFBuffer
    // chunks on, including sizes straddling multiples of it.
    const int size = 1 + (i * 257) % (32 * 1024);
    auto plain = GFBuffer(GenerateRandomString(size));

    auto [enc_err, enc_obj] =
        MessageCryptoOperation::GetInstance(Channel()).EncryptSymmetricSync(
            plain, true);
    ASSERT_TRUE(enc_err.Ok())
        << "symmetric encrypt failed at iteration " << i << " size " << size;
    ASSERT_TRUE((enc_obj->Check<GpgEncryptResult, GFBuffer>()));
    auto enc_result = ExtractParams<GpgEncryptResult>(enc_obj, 0);
    ASSERT_TRUE(enc_result.InvalidRecipients().empty());
    auto cipher = ExtractParams<GFBuffer>(enc_obj, 1);
    ASSERT_FALSE(cipher.Empty());

    auto [dec_err, dec_obj] =
        MessageCryptoOperation::GetInstance(Channel()).DecryptSync(cipher);
    ASSERT_TRUE(dec_err.Ok())
        << "symmetric decrypt failed at iteration " << i << " size " << size;
    ASSERT_TRUE((dec_obj->Check<GpgDecryptResult, GFBuffer>()));
    auto out = ExtractParams<GFBuffer>(dec_obj, 1);
    ASSERT_EQ(out, plain) << "roundtrip mismatch at iteration " << i;
  }
}

TEST_P(GpgCoreEngineTest, GenerateDeleteChurnStress) {
  const int iterations = std::min(StressIterations(), 30);
  for (int i = 0; i < iterations; ++i) {
    auto key = GenerateFullKey(QString("churn_%1").arg(i));
    ASSERT_TRUE(key != nullptr) << "key generation failed at iteration " << i;
    EXPECT_TRUE(key->IsGood());
    EXPECT_TRUE(key->IsPrivateKey());
    EXPECT_FALSE(key->SubKeys().empty());

    DeleteKey(key);
  }
}

// ---------------------------------------------------------------------------
// Secret subkey export
// ---------------------------------------------------------------------------

// `gpg --export-secret-subkeys FPR!...`: the chosen subkeys go out with their
// secrets and the primary as a stub. Imported again, the key signs and decrypts
// with them but holds no primary secret, on either engine.
// A backup of keys none of which has a secret part here is their public keys,
// on both engines. rPGP used to fail the whole export instead.
TEST_P(GpgCoreEngineTest, ExportingAllOfPublicOnlyKeysGivesThePublicKeys) {
  auto& repo = GpgKeyRepository::GetInstance(Channel());
  auto& io = KeyImportExportOperation::GetInstance(Channel());

  auto key = GenerateFullKey("export_all_public_only");
  ASSERT_TRUE(key != nullptr);
  const auto fpr = key->Fingerprint();
  auto [pub_err, pub] = io.ExportKey(key, false, true, false);
  ASSERT_TRUE(pub_err.Ok());
  DeleteKey(key);

  ASSERT_TRUE(io.ImportKey(pub) != nullptr);
  repo.FlushKeyCache();
  auto public_only = repo.GetKeyPtr(fpr);
  ASSERT_TRUE(public_only != nullptr);
  EXPECT_FALSE(public_only->IsPrivateKey());

  const auto [err, data_object] = RunOperationWithin(
      [&](const GFOperationCallback& done) {
        io.ExportAllKeys({public_only}, true, true, done);
      },
      30000);
  EXPECT_TRUE(err.Ok());
  ASSERT_TRUE(data_object != nullptr && data_object->Check<GFBuffer>());
  const auto exported =
      ExtractParams<GFBuffer>(data_object, 0).ConvertToQByteArray();
  EXPECT_TRUE(exported.startsWith("-----BEGIN PGP PUBLIC KEY BLOCK-----"));
  EXPECT_FALSE(exported.contains("PRIVATE KEY BLOCK"));

  DeleteKey(public_only);
}

TEST_P(GpgCoreEngineTest, ExportingSeveralPublicKeysGivesThemAll) {
  auto& repo = GpgKeyRepository::GetInstance(Channel());
  auto& io = KeyImportExportOperation::GetInstance(Channel());

  auto first = GenerateFullKey("export_several_first");
  auto second = GenerateFullKey("export_several_second");
  ASSERT_TRUE(first != nullptr && second != nullptr);
  const auto first_fpr = first->Fingerprint();
  const auto second_fpr = second->Fingerprint();

  auto [err, buffer] = io.ExportKeys({first, second}, false, true, false);
  ASSERT_TRUE(err.Ok());
  const auto exported = buffer.ConvertToQByteArray();
  EXPECT_TRUE(exported.startsWith("-----BEGIN PGP PUBLIC KEY BLOCK-----"));
  EXPECT_FALSE(exported.contains("PRIVATE KEY BLOCK"));
  DeleteKey(first);
  DeleteKey(second);

  ASSERT_TRUE(io.ImportKey(buffer) != nullptr);
  repo.FlushKeyCache();
  auto first_back = repo.GetKeyPtr(first_fpr);
  auto second_back = repo.GetKeyPtr(second_fpr);
  ASSERT_TRUE(first_back != nullptr);
  ASSERT_TRUE(second_back != nullptr);
  EXPECT_FALSE(first_back->IsPrivateKey());
  EXPECT_FALSE(second_back->IsPrivateKey());

  DeleteKey(first_back);
  DeleteKey(second_back);
}

TEST_P(GpgCoreEngineTest, SecretSubkeysExportWithoutThePrimarySecret) {
  auto& generation = KeyGenerationOperation::GetInstance(Channel());
  auto& repo = GpgKeyRepository::GetInstance(Channel());
  auto& io = KeyImportExportOperation::GetInstance(Channel());

  const auto export_subkeys_of = [&](int key_version) {
    SCOPED_TRACE("v" + std::to_string(key_version));
    auto p_info = QSharedPointer<KeyGenerateInfo>::create();
    p_info->SetName("engine_test_subkey_export");
    p_info->SetEmail("engine_test@gpgfrontend.bktus.com");
    p_info->SetAlgo(PickPrimaryAlgo());
    p_info->SetKeyVersion(key_version);
    p_info->SetNonExpired(true);
    p_info->SetNonPassPhrase(true);
    auto e_info = QSharedPointer<KeyGenerateInfo>::create(true);
    e_info->SetAlgo(PickEncryptionSubAlgo());
    e_info->SetNonExpired(true);
    e_info->SetNonPassPhrase(true);
    auto [gen_err, gen_data] =
        generation.GenerateKeyWithSubkeySync(p_info, e_info);
    ASSERT_TRUE(gen_err.Ok());
    const auto fpr =
        ExtractParams<GpgGenerateKeyResult>(gen_data, 0).GetFingerprint();
    repo.FlushKeyCache();
    auto key = repo.GetKeyPtr(fpr);
    ASSERT_TRUE(key != nullptr);
    // The GnuPG engine reports no key version; only rPGP makes the v6 key.
    if (key_version == 6) ASSERT_EQ(key->KeyVersion(), 6);

    auto s_info = QSharedPointer<KeyGenerateInfo>::create(true);
    s_info->SetAlgo(PickPrimaryAlgo());
    s_info->SetAllowSign(true);
    s_info->SetAllowEncr(false);
    s_info->SetNonExpired(true);
    s_info->SetNonPassPhrase(true);
    auto [sub_err, sub_data] = generation.GenerateSubkeySync(key, s_info);
    ASSERT_TRUE(sub_err.Ok());
    repo.FlushKeyCache();
    key = repo.GetKeyPtr(fpr);
    ASSERT_TRUE(key != nullptr);

    QString enc_fpr;
    QString sign_fpr;
    const auto subkeys = key->SubKeys();
    ASSERT_EQ(subkeys.size(), 3);
    for (const auto& sub : subkeys.mid(1)) {
      (sub.IsHasEncrCap() ? enc_fpr : sign_fpr) = sub.Fingerprint();
    }
    ASSERT_FALSE(enc_fpr.isEmpty());
    ASSERT_FALSE(sign_fpr.isEmpty());

    auto [none_err, none] = io.ExportSubkeys({}, true);
    EXPECT_FALSE(none_err.Ok());
    EXPECT_TRUE(none.Empty());

    // All exported before the key is deleted, then each imported on its own.
    QList<std::pair<QStringList, GFBuffer>> exports;
    for (const auto& wanted :
         {QStringList{enc_fpr}, QStringList{sign_fpr, enc_fpr}}) {
      auto [err, exported] = io.ExportSubkeys(wanted, true);
      ASSERT_TRUE(err.Ok()) << wanted.join(' ').toStdString();
      EXPECT_TRUE(exported.ConvertToQByteArray().startsWith(
          "-----BEGIN PGP PRIVATE KEY BLOCK-----"));
      exports.append({wanted, exported});
    }

    // Imported back where the whole key is held, an export changes nothing:
    // its primary stub is no secret and replaces none, and the subkeys it left
    // out are not deletions.
    auto [before_err, full_before] = io.ExportKey(key, true, true, false);
    ASSERT_TRUE(before_err.Ok());
    for (const auto& [wanted, exported] : exports) {
      auto info = io.ImportKey(exported);
      ASSERT_TRUE(info != nullptr) << wanted.join(' ').toStdString();
    }
    repo.FlushKeyCache();
    key = repo.GetKeyPtr(fpr);
    ASSERT_TRUE(key != nullptr);
    EXPECT_TRUE(key->IsHasMasterKey()) << "the primary secret stays";
    for (const auto& sub : key->SubKeys()) {
      EXPECT_TRUE(sub.IsPrivateKey()) << sub.ID().toStdString();
    }
    auto [after_err, full_after] = io.ExportKey(key, true, true, false);
    ASSERT_TRUE(after_err.Ok());
    EXPECT_EQ(full_after.ConvertToQByteArray(),
              full_before.ConvertToQByteArray());

    for (const auto& [wanted, exported] : exports) {
      SCOPED_TRACE(wanted.join(' ').toStdString());
      DeleteKey(key);
      repo.FlushKeyCache();
      auto info = io.ImportKey(exported);
      ASSERT_TRUE(info != nullptr);
      EXPECT_EQ(info->secret_imported, 1);
      repo.FlushKeyCache();
      key = repo.GetKeyPtr(fpr);
      ASSERT_TRUE(key != nullptr);

      EXPECT_TRUE(key->IsPrivateKey());
      EXPECT_FALSE(key->IsHasMasterKey()) << "the primary is a stub";
      QStringList held;
      for (const auto& sub : key->SubKeys()) {
        if (sub.IsPrivateKey()) held << sub.Fingerprint();
      }
      auto sorted = wanted;
      sorted.sort();
      held.sort();
      EXPECT_EQ(held, sorted);

      // The signing subkey signs without the primary secret.
      if (wanted.contains(sign_fpr)) {
        const auto text = GFBuffer(QString("signed by a subkey alone"));
        auto [sign_err, signed_data] =
            MessageCryptoOperation::GetInstance(Channel()).SignSync(
                {key}, text, GpgSignMode::kDETACH, true);
        ASSERT_TRUE(sign_err.Ok());
        auto signature = ExtractParams<GFBuffer>(signed_data, 1);
        auto [verify_err, verified] =
            MessageCryptoOperation::GetInstance(Channel()).VerifySync(
                text, signature);
        ASSERT_TRUE(verify_err.Ok());
        auto verify_result = ExtractParams<GpgVerifyResult>(verified, 0);
        ASSERT_FALSE(verify_result.Signatures().empty());
        EXPECT_EQ(verify_result.Signatures().at(0).GetFingerprint().toUpper(),
                  sign_fpr.toUpper());
      }
    }

    DeleteKey(key);
  };

  export_subkeys_of(4);
  // GnuPG 2.4 has no v6 keys; the rPGP engine writes a v6 key's primary stub
  // in RFC 9580's v6 layout.
  if (GetParam().engine == OpenPGPEngine::kRPGP) export_subkeys_of(6);
}

// ---------------------------------------------------------------------------
// GPG lanes: a batch's operations running at once
// ---------------------------------------------------------------------------

namespace {

/// What the callbacks of a batch report, on the application's thread, read by
/// the test's: shared on the heap, so a late callback never writes into a
/// returned frame.
struct LaneBatch {
  explicit LaneBatch(int n) : errors(n, GFErrorCode::kGENERAL) {}
  std::mutex lock;
  QList<GFErrorCode> errors;
  std::atomic<int> reported{0};
  std::atomic<int> over_reported{0};
};

constexpr int kLaneCount = 4;
constexpr int kLaneFiles = 24;

/// Files of differing sizes, a few large enough to overlap on the lanes.
auto MakeLaneInputs(const QString& dir) -> QList<QPair<QString, QByteArray>> {
  QList<QPair<QString, QByteArray>> files;
  for (int i = 0; i < kLaneFiles; ++i) {
    const auto size = (i % 6 == 0) ? qsizetype{768} * 1024 : 64 + (i * 977);
    QByteArray content(size, '\0');
    for (qsizetype b = 0; b < size; ++b) {
      content[b] = static_cast<char>((b * 31 + i * 7) & 0xff);
    }
    files.append({dir + QString("/in_%1.bin").arg(i), content});
  }
  return files;
}

/// Starts @p start(i, callback) for every i, item i on lane i % kLaneCount,
/// then waits for all of them to report.
void RunOnLanes(
    const QSharedPointer<LaneBatch>& batch, int n,
    const std::function<void(int, const GFOperationCallback&)>& start) {
  for (int i = 0; i < n; ++i) {
    const ScopedGpgOperaLane lane(i % kLaneCount);
    start(i, [batch, i](GFError err, const DataObjectPtr&) {
      std::lock_guard<std::mutex> guard(batch->lock);
      if (batch->errors[i] != GFErrorCode::kGENERAL) {
        batch->over_reported++;
        return;
      }
      batch->errors[i] = err.code;
      batch->reported++;
    });
  }
  WAIT_FOR_TRUE(batch->reported.load() == n, 60000);
}

}  // namespace

TEST_P(GpgCoreEngineTest, ALaneScopeNestsAndEndsWithItsScope) {
  EXPECT_EQ(ScopedGpgOperaLane::Current(), 0);
  {
    const ScopedGpgOperaLane outer(2);
    EXPECT_EQ(ScopedGpgOperaLane::Current(), 2);
    {
      const ScopedGpgOperaLane inner(3);
      EXPECT_EQ(ScopedGpgOperaLane::Current(), 3);
    }
    EXPECT_EQ(ScopedGpgOperaLane::Current(), 2);
  }
  EXPECT_EQ(ScopedGpgOperaLane::Current(), 0);

  auto& getter = Thread::TaskRunnerGetter::GetInstance();
  const auto gpg =
      getter.GetTaskRunner(Thread::TaskRunnerGetter::kTaskRunnerType_GPG);
  EXPECT_EQ(getter.GetGpgLaneRunner(0), gpg);
  EXPECT_EQ(getter.GetGpgLaneRunner(-1), gpg);
  EXPECT_EQ(getter.GetGpgLaneRunner(Thread::TaskRunnerGetter::kMaxGpgLanes),
            gpg);
  // A lane is one thread for good: its runner is the same every time.
  EXPECT_NE(getter.GetGpgLaneRunner(1), gpg);
  EXPECT_EQ(getter.GetGpgLaneRunner(1), getter.GetGpgLaneRunner(1));
  EXPECT_NE(getter.GetGpgLaneRunner(1), getter.GetGpgLaneRunner(2));
}

// Files encrypted and then decrypted on several lanes at once come back as
// they were, each reported exactly once.
TEST_P(GpgCoreEngineTest, FilesEncryptAndDecryptOnSeveralLanesAtOnce) {
  auto key = GenerateFullKey("lanes");
  ASSERT_TRUE(key != nullptr);

  QTemporaryDir work_dir;
  ASSERT_TRUE(work_dir.isValid());
  const auto files = MakeLaneInputs(work_dir.path());
  for (const auto& [path, content] : files) {
    QFile f(path);
    ASSERT_TRUE(f.open(QIODevice::WriteOnly));
    ASSERT_EQ(f.write(content), content.size());
  }

  auto& op = FileCryptoOperation::GetInstance(Channel());
  auto encrypted = QSharedPointer<LaneBatch>::create(kLaneFiles);
  RunOnLanes(encrypted, kLaneFiles, [&](int i, const GFOperationCallback& cb) {
    op.EncryptFile({key}, files[i].first, i % 2 == 0, files[i].first + ".gpg",
                   cb);
  });
  for (int i = 0; i < kLaneFiles; ++i) {
    EXPECT_EQ(encrypted->errors[i], GFErrorCode::kOK) << "file " << i;
  }

  auto decrypted = QSharedPointer<LaneBatch>::create(kLaneFiles);
  RunOnLanes(decrypted, kLaneFiles, [&](int i, const GFOperationCallback& cb) {
    op.DecryptFile(files[i].first + ".gpg", files[i].first + ".out", cb);
  });
  for (int i = 0; i < kLaneFiles; ++i) {
    EXPECT_EQ(decrypted->errors[i], GFErrorCode::kOK) << "file " << i;
    QFile f(files[i].first + ".out");
    ASSERT_TRUE(f.open(QIODevice::ReadOnly)) << "file " << i;
    EXPECT_EQ(f.readAll(), files[i].second) << "file " << i;
  }

  // Wait a little for a stray second report.
  std::this_thread::sleep_for(std::chrono::milliseconds(50));
  EXPECT_EQ(encrypted->over_reported.load(), 0);
  EXPECT_EQ(decrypted->over_reported.load(), 0);

  DeleteKey(key);
}

// A cancel during a batch on several lanes: every operation still reports,
// and each one that says it succeeded left a whole output behind.
TEST_P(GpgCoreEngineTest, ACancelReachesEveryLaneAndEveryItemReports) {
  auto key = GenerateFullKey("lanecancel");
  ASSERT_TRUE(key != nullptr);

  QTemporaryDir work_dir;
  ASSERT_TRUE(work_dir.isValid());
  const auto files = MakeLaneInputs(work_dir.path());
  for (const auto& [path, content] : files) {
    QFile f(path);
    ASSERT_TRUE(f.open(QIODevice::WriteOnly));
    ASSERT_EQ(f.write(content), content.size());
  }

  auto& op = FileCryptoOperation::GetInstance(Channel());
  auto batch = QSharedPointer<LaneBatch>::create(kLaneFiles);
  {
    const GpgOperationCancelScope scope(Channel());
    for (int i = 0; i < kLaneFiles; ++i) {
      const ScopedGpgOperaLane lane(i % kLaneCount);
      op.EncryptFile({key}, files[i].first, false, files[i].first + ".gpg",
                     [batch, i](GFError err, const DataObjectPtr&) {
                       std::lock_guard<std::mutex> guard(batch->lock);
                       batch->errors[i] = err.code;
                       batch->reported++;
                     });
      if (i == kLaneCount) RequestCancelGpgOperation(Channel());
    }
    WAIT_FOR_TRUE(batch->reported.load() == kLaneFiles, 60000);
  }

  int cancelled = 0;
  for (int i = 0; i < kLaneFiles; ++i) {
    const auto code = batch->errors[i];
    if (code != GFErrorCode::kOK) {
      ++cancelled;
      continue;
    }
    auto [err, data] =
        op.DecryptFileSync(files[i].first + ".gpg", files[i].first + ".out");
    ASSERT_TRUE(err.Ok()) << "file " << i;
    QFile f(files[i].first + ".out");
    ASSERT_TRUE(f.open(QIODevice::ReadOnly));
    EXPECT_EQ(f.readAll(), files[i].second) << "file " << i;
  }
  // The cancel came before most were started: those are skipped.
  EXPECT_GT(cancelled, 0);
  EXPECT_FALSE(IsGpgOperationCancelRequested(Channel()));

  DeleteKey(key);
}

// Work started inside a lane scope runs on that lane's thread, not on the GPG
// runner, with either engine.
TEST_P(GpgCoreEngineTest, WorkRunsOnTheLaneOfItsScope) {
  constexpr int kLane = 2;
  auto& getter = Thread::TaskRunnerGetter::GetInstance();

  struct Seen {
    std::mutex lock;
    QThread* gpg_runner = nullptr;
    QThread* lane_runner = nullptr;
    QThread* ran_on = nullptr;
    GFErrorCode reported = GFErrorCode::kGENERAL;
    std::atomic<int> done{0};
  };
  auto seen = QSharedPointer<Seen>::create();

  const auto record = [seen](QThread** where) {
    return [seen, where](const DataObjectPtr&) -> int {
      std::lock_guard<std::mutex> guard(seen->lock);
      *where = QThread::currentThread();
      return 0;
    };
  };
  getter.GetGpgLaneRunner(0)->PostTask(
      u"LaneThread"_s, record(&seen->gpg_runner),
      [seen](int, const DataObjectPtr&) { seen->done++; }, nullptr);
  getter.GetGpgLaneRunner(kLane)->PostTask(
      u"LaneThread"_s, record(&seen->lane_runner),
      [seen](int, const DataObjectPtr&) { seen->done++; }, nullptr);
  {
    const ScopedGpgOperaLane lane(kLane);
    RunGpgOperaAsync(
        Channel(),
        [seen](const DataObjectPtr&) -> GFError {
          std::lock_guard<std::mutex> guard(seen->lock);
          seen->ran_on = QThread::currentThread();
          return {};
        },
        [seen](GFError err, const DataObjectPtr&) {
          {
            std::lock_guard<std::mutex> guard(seen->lock);
            seen->reported = err.code;
          }
          seen->done++;
        },
        u"LaneThread"_s, EngineSupportList{{GetParam().engine, "0.0.0"}});
  }
  WAIT_FOR_TRUE(seen->done.load() == 3, 10000);

  std::lock_guard<std::mutex> guard(seen->lock);
  ASSERT_NE(seen->gpg_runner, nullptr);
  ASSERT_NE(seen->lane_runner, seen->gpg_runner);
  EXPECT_EQ(seen->reported, GFErrorCode::kOK);
  EXPECT_EQ(seen->ran_on, seen->lane_runner);
}

#if GF_ENGINE_GNUPG
// Every lane thread uses gpgme contexts of its own, never another thread's.
TEST_P(GpgCoreEngineTest, EachGnuPGLaneHasItsOwnGpgmeContexts) {
  if (GetParam().engine != OpenPGPEngine::kGNUPG) GTEST_SKIP();
  auto* ctx =
      dynamic_cast<GpgContext*>(&OpenPGPContext::GetInstance(Channel()));
  ASSERT_NE(ctx, nullptr);

  struct Seen {
    std::mutex lock;
    QList<gpgme_ctx_t> armored;
    QList<gpgme_ctx_t> binary;
    std::atomic<int> own{0};
    std::atomic<int> done{0};
  };
  auto seen = QSharedPointer<Seen>::create();

  for (int lane = 0; lane < kLaneCount; ++lane) {
    Thread::TaskRunnerGetter::GetInstance().GetGpgLaneRunner(lane)->PostTask(
        u"LaneContexts"_s,
        [ctx, seen](const DataObjectPtr&) -> int {
          {
            std::lock_guard<std::mutex> guard(seen->lock);
            seen->armored.append(ctx->DefaultContext());
            seen->binary.append(ctx->BinaryContext());
          }
          if (ctx->HasOwnThreadContexts()) seen->own++;
          return 0;
        },
        [seen](int, const DataObjectPtr&) { seen->done++; }, nullptr);
  }
  WAIT_FOR_TRUE(seen->done.load() == kLaneCount, 10000);

  EXPECT_EQ(seen->own.load(), kLaneCount);
  std::lock_guard<std::mutex> guard(seen->lock);
  const auto armored =
      QSet<gpgme_ctx_t>(seen->armored.begin(), seen->armored.end());
  const auto binary =
      QSet<gpgme_ctx_t>(seen->binary.begin(), seen->binary.end());
  EXPECT_EQ(armored.size(), kLaneCount);
  EXPECT_EQ(binary.size(), kLaneCount);
  EXPECT_FALSE(armored.intersects(binary));
}
#endif

namespace {

// The certifications one signer made on a user ID, as the engine lists them,
// revocations aside.
auto CertificationsBy(const KeyCertifications& listed, const QString& uid,
                      const GpgKeyPtr& signer) -> QList<GpgKeySignature> {
  QList<GpgKeySignature> found;
  for (const auto& sig : listed.value(uid)) {
    if (sig.GetKeyID().compare(signer->ID(), Qt::CaseInsensitive) == 0 &&
        !sig.IsRevoked()) {
      found.push_back(sig);
    }
  }
  return found;
}

}  // namespace

// Only the chosen user ID is certified, by the chosen signer, and the listing
// shows it with the expiry asked for.
TEST_P(GpgCoreEngineTest, CertifyingOneUserIdListsItWithItsExpiry) {
  auto target = GenerateFullKey("certify_one_target");
  auto signer = GenerateFullKey("certify_one_signer");
  ASSERT_TRUE(target != nullptr && signer != nullptr);
  ASSERT_TRUE(UserIdOperation::GetInstance(Channel()).AddUID(
      target, "Second", "certify", "second@gpgfrontend.bktus.com"));

  auto& repo = GpgKeyRepository::GetInstance(Channel());
  repo.FlushKeyCache();
  target = repo.GetKeyPtr(target->Fingerprint().toUpper());
  ASSERT_TRUE(target != nullptr);
  ASSERT_EQ(target->UIDs().size(), 2);
  QString chosen;
  for (const auto& uid : target->UIDs()) {
    if (uid.GetEmail() == "second@gpgfrontend.bktus.com") chosen = uid.GetUID();
  }
  ASSERT_FALSE(chosen.isEmpty());

  auto& op = KeyManagementOperation::GetInstance(Channel());
  const auto expires = QDateTime::currentDateTime().addYears(1);
  auto [err, _] = op.SignKeySync(target, {signer}, chosen, expires);
  ASSERT_TRUE(err.Ok());

  repo.FlushKeyCache();
  target = repo.GetKeyPtr(target->Fingerprint().toUpper());
  ASSERT_TRUE(target != nullptr);
  const auto listed = op.ListCertifications(target);
  for (const auto& uid : target->UIDs()) {
    const auto sigs = CertificationsBy(listed, uid.GetUID(), signer);
    if (uid.GetUID() != chosen) {
      EXPECT_TRUE(sigs.isEmpty()) << uid.GetUID().toStdString();
      continue;
    }
    ASSERT_EQ(sigs.size(), 1);
    EXPECT_FALSE(sigs.front().IsInvalid());
    EXPECT_FALSE(sigs.front().IsExpired());
    // The signer's key is here, so its fingerprint is known under every
    // engine.
    EXPECT_EQ(sigs.front().GetFingerprint().toUpper(),
              signer->Fingerprint().toUpper());
    const auto delta = std::llabs(sigs.front().GetExpireTime().secsTo(expires));
    EXPECT_LT(delta, 120)
        << sigs.front().GetExpireTime().toString().toStdString();
  }

  DeleteKey(target);
  DeleteKey(signer);
}

// An empty user ID means every user ID, not a search for "".
TEST_P(GpgCoreEngineTest, CertifyingEveryUserIdWithoutExpiry) {
  auto target = GenerateFullKey("certify_all_target");
  auto signer = GenerateFullKey("certify_all_signer");
  ASSERT_TRUE(target != nullptr && signer != nullptr);
  ASSERT_TRUE(UserIdOperation::GetInstance(Channel()).AddUID(
      target, "Second", "certify", "second@gpgfrontend.bktus.com"));

  auto& op = KeyManagementOperation::GetInstance(Channel());
  auto& repo = GpgKeyRepository::GetInstance(Channel());
  repo.FlushKeyCache();
  target = repo.GetKeyPtr(target->Fingerprint().toUpper());
  ASSERT_TRUE(target != nullptr);
  auto [err, _] = op.SignKeySync(target, {signer}, QString{}, std::nullopt);
  ASSERT_TRUE(err.Ok());

  repo.FlushKeyCache();
  target = repo.GetKeyPtr(target->Fingerprint().toUpper());
  ASSERT_TRUE(target != nullptr);
  ASSERT_EQ(target->UIDs().size(), 2);
  const auto listed = op.ListCertifications(target);
  for (const auto& uid : target->UIDs()) {
    const auto sigs = CertificationsBy(listed, uid.GetUID(), signer);
    ASSERT_EQ(sigs.size(), 1) << uid.GetUID().toStdString();
    EXPECT_FALSE(sigs.front().IsInvalid());
    EXPECT_EQ(sigs.front().GetExpireTime().toSecsSinceEpoch(), 0);
  }

  DeleteKey(target);
  DeleteKey(signer);
}

// No usable signer must fail, never fall back to a default key, and an expiry
// in the past is refused; neither leaves a certification behind.
TEST_P(GpgCoreEngineTest, CertifyingRefusesBadInput) {
  auto target = GenerateFullKey("certify_bad_target");
  auto signer = GenerateFullKey("certify_bad_signer");
  ASSERT_TRUE(target != nullptr && signer != nullptr);
  const auto uid = target->UIDs().front().GetUID();

  auto& op = KeyManagementOperation::GetInstance(Channel());
  auto [no_signer_err, _1] = op.SignKeySync(target, {}, uid, std::nullopt);
  EXPECT_EQ(no_signer_err.code, GFErrorCode::kNO_SECRET_KEY);

  auto [past_err, _2] = op.SignKeySync(
      target, {signer}, uid, QDateTime::currentDateTime().addDays(-1));
  EXPECT_EQ(past_err.code, GFErrorCode::kINVALID_VALUE);

  auto& repo = GpgKeyRepository::GetInstance(Channel());
  repo.FlushKeyCache();
  target = repo.GetKeyPtr(target->Fingerprint().toUpper());
  ASSERT_TRUE(target != nullptr);
  const auto listed = op.ListCertifications(target);
  for (const auto& sigs : listed) {
    for (const auto& sig : sigs) {
      // Only the key's own self-signatures, where the engine lists them.
      EXPECT_EQ(sig.GetKeyID().compare(target->ID(), Qt::CaseInsensitive), 0)
          << sig.GetKeyID().toStdString();
    }
  }

  DeleteKey(target);
  DeleteKey(signer);
}

// A revoked key is never certified.
TEST_P(GpgCoreEngineTest, CertifyingRefusesARevokedKey) {
  auto target = GenerateFullKey("certify_revoked_target");
  auto signer = GenerateFullKey("certify_revoked_signer");
  ASSERT_TRUE(target != nullptr && signer != nullptr);

  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const auto path = dir.filePath("key.rev");
  auto& op = KeyManagementOperation::GetInstance(Channel());
  ASSERT_TRUE(op.GenerateRevokeCert(target, path, 0, "test"));
  QFile file(path);
  ASSERT_TRUE(file.open(QIODevice::ReadOnly));
  ASSERT_TRUE(KeyImportExportOperation::GetInstance(Channel()).ImportKey(
                  GFBuffer(file.readAll())) != nullptr);

  auto& repo = GpgKeyRepository::GetInstance(Channel());
  repo.FlushKeyCache();
  target = repo.GetKeyPtr(target->Fingerprint().toUpper());
  ASSERT_TRUE(target != nullptr);
  ASSERT_TRUE(target->IsRevoked());

  auto [err, _] = op.SignKeySync(target, {signer},
                                 target->UIDs().front().GetUID(), std::nullopt);
  EXPECT_EQ(err.code, GFErrorCode::kKEY_REVOKED);
  EXPECT_TRUE(CertificationsBy(op.ListCertifications(target),
                               target->UIDs().front().GetUID(), signer)
                  .isEmpty());

  DeleteKey(target);
  DeleteKey(signer);
}

}  // namespace GpgFrontend::Test
