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

#include "GpgFrontendTestOperation.h"
#include "RpgpCoreTest.h"
#include "core/function/openpgp/AbstractKeyRepository.h"
#include "core/function/openpgp/FileCryptoOperation.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/KeyGenerationOperation.h"
#include "core/function/openpgp/MessageCryptoOperation.h"
#include "core/function/rpgp/PasswordFetcher.h"
#include "core/model/GpgDecryptResult.h"
#include "core/model/GpgEncryptResult.h"
#include "core/model/GpgKeyGenerateInfo.h"
#include "core/model/GpgSignResult.h"
#include "core/model/GpgVerifyResult.h"
#include "core/utils/GpgUtils.h"
#include "core/utils/IOUtils.h"

namespace GpgFrontend::Test {

TEST_F(RpgpCoreTest, CoreFileEncryptDecryptTest) {
  auto encrypt_key =
      GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
          .GetPubkeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(encrypt_key != nullptr);

  auto buffer = GFBuffer(QString("Hello RPGP File!"));
  auto input_file = CreateTempFileAndWriteData(buffer);
  auto output_file = GetTempFilePath();

  auto [err, data_object] =
      FileCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptFileSync({encrypt_key}, input_file, true, output_file);

  ASSERT_TRUE(err.Ok());
  ASSERT_TRUE((data_object->Check<GpgEncryptResult>()));
  auto result = ExtractParams<GpgEncryptResult>(data_object, 0);
  ASSERT_TRUE(result.InvalidRecipients().empty());

  auto decrypt_output_file = GetTempFilePath();
  auto [err_0, data_object_0] =
      FileCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .DecryptFileSync(output_file, decrypt_output_file);

  auto decr_result = ExtractParams<GpgDecryptResult>(data_object_0, 0);
  ASSERT_TRUE(err_0.Ok());
  ASSERT_FALSE(decr_result.Recipients().empty());

  const auto [read_success, out_buffer] = ReadFileGFBuffer(decrypt_output_file);
  ASSERT_TRUE(read_success);
  ASSERT_EQ(buffer, out_buffer);
}

TEST_F(RpgpCoreTest, CoreFileEncryptDecryptBinaryTest) {
  auto encrypt_key =
      GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
          .GetPubkeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(encrypt_key != nullptr);

  auto buffer = GFBuffer(QString("Hello RPGP File Binary!"));
  auto input_file = CreateTempFileAndWriteData(buffer);
  auto output_file = GetTempFilePath();

  auto [err, data_object] =
      FileCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptFileSync({encrypt_key}, input_file, false, output_file);

  ASSERT_TRUE(err.Ok());
  ASSERT_TRUE((data_object->Check<GpgEncryptResult>()));
  auto result = ExtractParams<GpgEncryptResult>(data_object, 0);
  ASSERT_TRUE(result.InvalidRecipients().empty());

  auto decrypt_output_file = GetTempFilePath();
  auto [err_0, data_object_0] =
      FileCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .DecryptFileSync(output_file, decrypt_output_file);

  ASSERT_TRUE(err_0.Ok());
  ASSERT_TRUE((data_object_0->Check<GpgDecryptResult>()));
  auto decr_result = ExtractParams<GpgDecryptResult>(data_object_0, 0);
  ASSERT_FALSE(decr_result.Recipients().empty());

  const auto [read_success, out_buffer] = ReadFileGFBuffer(decrypt_output_file);
  ASSERT_TRUE(read_success);
  ASSERT_EQ(buffer, out_buffer);
}

// A batch asks for its symmetric password once and hands it to every file and
// folder; the engine must then not ask again for any of them.
TEST_F(RpgpCoreTest, CoreFileEncryptSymmetricGivenPassphraseTest) {
  const GFBuffer passphrase(QString("batch-pass"));
  std::atomic<int> asked{0};
  // Put the suite's fetcher back however the test ends; this one refers to a
  // local.
  struct RestoreFetcher {
    ~RestoreFetcher() {
      SetChannelPasswordFetcher(kRpgpChannelForUnitTest,
                                [](const PassphraseState&) -> GFBuffer {
                                  return GFBuffer(QString("123456"));
                                });
    }
  } restore_fetcher;
  SetChannelPasswordFetcher(kRpgpChannelForUnitTest,
                            [&](const PassphraseState&) -> GFBuffer {
                              asked++;
                              return GFBuffer(QString("batch-pass"));
                            });

  auto& opera = FileCryptoOperation::GetInstance(kRpgpChannelForUnitTest);

  const auto buffer_a = GFBuffer(QString("Batch file A"));
  const auto buffer_b = GFBuffer(QString("Batch file B"));
  const auto input_a = CreateTempFileAndWriteData(buffer_a);
  const auto input_b = CreateTempFileAndWriteData(buffer_b);
  const auto output_a = GetTempFilePath();
  const auto output_b = GetTempFilePath();

  auto [err_a, data_a] =
      opera.EncryptFileSymmetricSync(input_a, true, output_a, passphrase);
  ASSERT_TRUE(err_a.Ok());
  auto [err_b, data_b] =
      opera.EncryptFileSymmetricSync(input_b, false, output_b, passphrase);
  ASSERT_TRUE(err_b.Ok());

  QTemporaryDir work_dir;
  ASSERT_TRUE(work_dir.isValid());
  const QString src_dir = work_dir.path() + "/src";
  ASSERT_TRUE(QDir().mkpath(src_dir));
  {
    QFile f(src_dir + "/C.txt");
    ASSERT_TRUE(f.open(QIODevice::WriteOnly));
    f.write("Batch folder C");
  }
  const QString archive_path = work_dir.path() + "/src.tar.gpg";
  const auto [dir_err, dir_object] = RunOperationWithin(
      [&](const GFOperationCallback& done) {
        opera.EncryptDirectorySymmetric(src_dir, false, archive_path,
                                        passphrase, done);
      },
      10000);
  ASSERT_TRUE(dir_err.Ok());

  EXPECT_EQ(asked.load(), 0);

  // Each output opens with the given password, served by the fetcher.
  for (const auto& [cipher, plain] :
       {std::pair{output_a, buffer_a}, std::pair{output_b, buffer_b}}) {
    const auto decrypted = GetTempFilePath();
    auto [err, data] = opera.DecryptFileSync(cipher, decrypted);
    ASSERT_TRUE(err.Ok());
    const auto [read_success, out_buffer] = ReadFileGFBuffer(decrypted);
    ASSERT_TRUE(read_success);
    EXPECT_EQ(plain, out_buffer);
  }

  const QString out_dir = work_dir.path() + "/out";
  ASSERT_TRUE(QDir().mkpath(out_dir));
  const auto [archive_err, archive_object] = RunOperationWithin(
      [&](const GFOperationCallback& done) {
        opera.DecryptArchive(archive_path, out_dir, done);
      },
      10000);
  ASSERT_TRUE(archive_err.Ok());
  {
    QFile f(out_dir + "/C.txt");
    ASSERT_TRUE(f.open(QIODevice::ReadOnly));
    EXPECT_EQ(f.readAll(), QByteArray("Batch folder C"));
  }

  // Packed as a zip instead, as Settings may choose: it opens the same way.
  const QString zip_path = work_dir.path() + "/src.zip.gpg";
  const auto [zip_err, zip_object] = RunOperationWithin(
      [&](const GFOperationCallback& done) {
        opera.EncryptDirectorySymmetric(src_dir, false, zip_path, passphrase,
                                        done, ArchiveFormat::kZIP);
      },
      10000);
  ASSERT_TRUE(zip_err.Ok());
  const QString zip_out = work_dir.path() + "/zip_out";
  ASSERT_TRUE(QDir().mkpath(zip_out));
  const auto [unzip_err, unzip_object] = RunOperationWithin(
      [&](const GFOperationCallback& done) {
        opera.DecryptArchive(zip_path, zip_out, done);
      },
      10000);
  ASSERT_TRUE(unzip_err.Ok());
  {
    QFile f(zip_out + "/C.txt");
    ASSERT_TRUE(f.open(QIODevice::ReadOnly));
    EXPECT_EQ(f.readAll(), QByteArray("Batch folder C"));
  }

  // The given password does not outlive its operation: the next one without
  // it asks again.
  asked = 0;
  auto [err_c, data_c] =
      opera.EncryptFileSymmetricSync(input_a, true, GetTempFilePath());
  ASSERT_TRUE(err_c.Ok());
  EXPECT_EQ(asked.load(), 1);
}

TEST_F(RpgpCoreTest, CoreFileEncryptSymmetricDecryptTest) {
  auto buffer = GFBuffer(QString("Hello RPGP Symmetric File!"));
  auto input_file = CreateTempFileAndWriteData(buffer);
  auto output_file = GetTempFilePath();

  auto [err, data_object] =
      FileCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptFileSymmetricSync(input_file, true, output_file);

  ASSERT_TRUE(err.Ok());
  ASSERT_TRUE((data_object->Check<GpgEncryptResult>()));
  auto result = ExtractParams<GpgEncryptResult>(data_object, 0);
  ASSERT_TRUE(result.InvalidRecipients().empty());

  auto decrypt_output_file = GetTempFilePath();
  auto [err_0, data_object_0] =
      FileCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .DecryptFileSync(output_file, decrypt_output_file);

  ASSERT_TRUE((data_object_0->Check<GpgDecryptResult>()));
  ASSERT_TRUE(err_0.Ok());
  auto decrypt_result = ExtractParams<GpgDecryptResult>(data_object_0, 0);
  ASSERT_TRUE(decrypt_result.Recipients().empty());

  const auto [read_success, out_buffer] = ReadFileGFBuffer(decrypt_output_file);
  ASSERT_TRUE(read_success);
  ASSERT_EQ(buffer, out_buffer);
}

TEST_F(RpgpCoreTest, CoreFileSignVerifyNormalTest) {
  auto sign_key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                      .GetPubkeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(sign_key != nullptr);

  auto input_file = CreateTempFileAndWriteData("Hello RPGP File Sign!");
  auto output_file = GetTempFilePath();

  auto [err, data_object] =
      FileCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .SignFileSync({sign_key}, input_file, true, output_file);

  ASSERT_TRUE(err.Ok());
  ASSERT_TRUE((data_object->Check<GpgSignResult>()));
  auto result = ExtractParams<GpgSignResult>(data_object, 0);
  ASSERT_TRUE(result.InvalidSigners().empty());

  auto [err_0, data_object_0] =
      FileCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .VerifyFileSync(input_file, output_file);

  ASSERT_TRUE(err_0.Ok());
  ASSERT_TRUE((data_object_0->Check<GpgVerifyResult>()));
  auto verify_result = ExtractParams<GpgVerifyResult>(data_object_0, 0);
  ASSERT_EQ(verify_result.Signatures().size(), 1);
  ASSERT_EQ(verify_result.Signatures().at(0).GetFingerprint(),
            "575572EF0DF799AB884EC6C114C6B0B1596A2755");
  EXPECT_TRUE(verify_result.Signatures().at(0).GetStatus().Ok());
}

// Signing with no signer is one error on every rPGP path: an invalid
// argument, with an empty sign result where the path has one to give.
TEST_F(RpgpCoreTest, NoSignerIsAnInvalidArgumentOnEverySigningPath) {
  auto encrypt_key =
      GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
          .GetPubkeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(encrypt_key != nullptr);

  auto input_file = CreateTempFileAndWriteData("Nobody signs this.");

  auto [file_err, file_object] =
      FileCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .SignFileSync({}, input_file, true, GetTempFilePath());
  EXPECT_EQ(file_err.code, GFErrorCode::kINVALID_ARGUMENT);
  EXPECT_TRUE((file_object->Check<GpgSignResult>()));

  auto [text_err, text_object] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .SignSync({}, GFBuffer(u"Nobody signs this."_s), GpgSignMode::kNORMAL,
                    true);
  EXPECT_EQ(text_err.code, GFErrorCode::kINVALID_ARGUMENT);
  EXPECT_TRUE((text_object->Check<GpgSignResult, GFBuffer>()));

  auto [both_err, both_object] =
      FileCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptSignFileSync({encrypt_key}, {}, input_file, true,
                               GetTempFilePath());
  EXPECT_EQ(both_err.code, GFErrorCode::kINVALID_ARGUMENT);
}

TEST_F(RpgpCoreTest, CoreFileEncryptSignDecryptVerifyTest) {
  auto encrypt_key =
      GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
          .GetPubkeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(encrypt_key != nullptr);

  auto sign_key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                      .GetKeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(sign_key != nullptr);

  auto buffer = GFBuffer(QString("Hello RPGP File Encrypt Sign!"));
  auto input_file = CreateTempFileAndWriteData(buffer);
  auto output_file = GetTempFilePath();

  ASSERT_TRUE(sign_key->IsPrivateKey());
  ASSERT_TRUE(sign_key->IsHasSignCap());

  auto [err, data_object] =
      FileCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptSignFileSync({encrypt_key}, {sign_key}, input_file, true,
                               output_file);

  ASSERT_TRUE((data_object->Check<GpgEncryptResult, GpgSignResult>()));
  auto encr_result = ExtractParams<GpgEncryptResult>(data_object, 0);
  auto sign_result = ExtractParams<GpgSignResult>(data_object, 1);
  ASSERT_TRUE(encr_result.InvalidRecipients().empty());
  ASSERT_TRUE(sign_result.InvalidSigners().empty());
  ASSERT_TRUE(err.Ok());

  auto decrypt_output_file = GetTempFilePath();
  auto [err_0, data_object_0] =
      FileCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .DecryptVerifyFileSync(output_file, decrypt_output_file);

  ASSERT_TRUE(err_0.Ok());
  ASSERT_TRUE((data_object_0->Check<GpgDecryptResult, GpgVerifyResult>()));
  auto decrypt_result = ExtractParams<GpgDecryptResult>(data_object_0, 0);
  auto verify_result = ExtractParams<GpgVerifyResult>(data_object_0, 1);

  ASSERT_FALSE(decrypt_result.Recipients().empty());
  ASSERT_EQ(verify_result.Signatures().size(), 1);
  ASSERT_EQ(verify_result.Signatures().at(0).GetFingerprint(),
            "575572EF0DF799AB884EC6C114C6B0B1596A2755");
  EXPECT_TRUE(verify_result.Signatures().at(0).GetStatus().Ok());

  const auto [read_success, out_buffer] = ReadFileGFBuffer(decrypt_output_file);
  ASSERT_TRUE(read_success);
  ASSERT_EQ(buffer, out_buffer);
}

// A cleartext-signed file ("BEGIN PGP SIGNED MESSAGE") carries its signature,
// so verifying it as a file without a separate signature must take the
// cleartext path, not the inline one that cannot parse it.
TEST_F(RpgpCoreTest, CoreFileVerifyCleartextSignedFileTest) {
  auto sign_key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                      .GetKeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(sign_key != nullptr);

  for (const auto mode : {GpgSignMode::kCLEAR, GpgSignMode::kNORMAL}) {
    auto [err, data_object] =
        MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
            .SignSync({sign_key}, GFBuffer(QString("Hello RPGP Clear File!")),
                      mode, true);
    ASSERT_TRUE(err.Ok());
    auto signed_file =
        CreateTempFileAndWriteData(ExtractParams<GFBuffer>(data_object, 1));

    auto [err_0, data_object_0] =
        FileCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
            .VerifyFileSync(signed_file, QString());

    ASSERT_TRUE(err_0.Ok()) << static_cast<int>(mode);
    auto verify_result = ExtractParams<GpgVerifyResult>(data_object_0, 0);
    ASSERT_EQ(verify_result.Signatures().size(), 1) << static_cast<int>(mode);
    EXPECT_EQ(verify_result.Signatures().at(0).GetFingerprint(),
              "575572EF0DF799AB884EC6C114C6B0B1596A2755");
    EXPECT_TRUE(verify_result.Signatures().at(0).GetStatus().Ok());
    QFile::remove(signed_file);
  }
}

// A self-contained signed file is read as a stream; a cut one fails, and a
// changed one is a bad signature, in both of its forms.
TEST_F(RpgpCoreTest, CoreFileVerifyDamagedSelfContainedFileTest) {
  auto sign_key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                      .GetKeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(sign_key != nullptr);

  for (const auto mode : {GpgSignMode::kCLEAR, GpgSignMode::kNORMAL}) {
    auto [err, data_object] =
        MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
            .SignSync({sign_key}, GFBuffer(QString("Hello RPGP Damaged File!")),
                      mode, true);
    ASSERT_TRUE(err.Ok());
    const auto signed_data =
        ExtractParams<GFBuffer>(data_object, 1).ConvertToQByteArray();

    auto cut_file = CreateTempFileAndWriteData(
        GFBuffer(signed_data.left(signed_data.size() - 40)));
    auto [cut_err, cut_object] =
        FileCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
            .VerifyFileSync(cut_file, QString());
    EXPECT_FALSE(cut_err.Ok()) << static_cast<int>(mode);
    QFile::remove(cut_file);

    if (mode != GpgSignMode::kCLEAR) continue;
    auto changed = signed_data;
    changed.replace("Damaged", "Changed");
    auto changed_file = CreateTempFileAndWriteData(GFBuffer(changed));
    auto [changed_err, changed_object] =
        FileCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
            .VerifyFileSync(changed_file, QString());
    if (changed_err.Ok()) {
      auto verify_result = ExtractParams<GpgVerifyResult>(changed_object, 0);
      ASSERT_EQ(verify_result.Signatures().size(), 1);
      EXPECT_FALSE(verify_result.Signatures().at(0).GetStatus().Ok());
    }
    QFile::remove(changed_file);
  }
}

namespace {

// The fixture key's default signing subkey, the one the engine picks when the
// user pins none.
constexpr auto kDefaultSigningSubkeyFpr =
    "575572EF0DF799AB884EC6C114C6B0B1596A2755";

// Give the fixture key a second signing subkey, then return every signing
// subkey of it (primary excluded), each pinned the way the GUI pins it:
// "<fpr>!". Whichever one the engine would pick by itself, the other one
// shows whether a pin is honored.
auto PinEachSigningSubkey() -> QList<std::pair<GpgAbstractKeyPtr, QString>> {
  auto key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                 .GetKeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  if (key == nullptr) return {};

  auto params = QSharedPointer<KeyGenerateInfo>::create();
  params->SetIsSubKey(true);
  auto [found, algo] = KeyGenerationOperation::SearchSubKeyAlgo(
      "ed25519", kRpgpChannelForUnitTest);
  if (!found) return {};
  params->SetAlgo(algo);
  params->SetAllowSign(true);
  params->SetAllowEncr(false);
  params->SetNonExpired(true);
  params->SetNonPassPhrase(true);
  auto [err, data_object] =
      KeyGenerationOperation::GetInstance(kRpgpChannelForUnitTest)
          .GenerateSubkeySync(key, params);
  if (!err.Ok()) return {};

  GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest).FlushKeyCache();
  key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
            .GetKeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  if (key == nullptr) return {};

  QList<std::pair<GpgAbstractKeyPtr, QString>> pinned;
  for (const auto& s : key->SubKeys()) {
    if (s.IsHasCertCap() || !s.IsHasSignCap() || s.IsRevoked()) continue;
    pinned.push_back(
        {AbstractKeyRepository::GetInstance(kRpgpChannelForUnitTest)
             .GetKey(s.Fingerprint() + "!"),
         s.Fingerprint()});
  }
  return pinned;
}

}  // namespace

// A signing subkey the user picked must be the one that signs a file, not the
// key's default signing subkey.
TEST_F(RpgpCoreTest, CoreFileSignHonorsPinnedSigningSubkeyTest) {
  const auto pinned_list = PinEachSigningSubkey();
  ASSERT_GE(pinned_list.size(), 2);

  for (const auto& [pinned, pinned_fpr] : pinned_list) {
    ASSERT_TRUE(pinned != nullptr) << pinned_fpr.toStdString();
    auto input_file = CreateTempFileAndWriteData("Hello RPGP Pinned Sign!");
    auto output_file = GetTempFilePath();

    auto [err, data_object] =
        FileCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
            .SignFileSync({pinned}, input_file, true, output_file);
    ASSERT_TRUE(err.Ok());

    auto [err_0, data_object_0] =
        FileCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
            .VerifyFileSync(input_file, output_file);
    ASSERT_TRUE(err_0.Ok());
    auto verify_result = ExtractParams<GpgVerifyResult>(data_object_0, 0);
    ASSERT_EQ(verify_result.Signatures().size(), 1);
    EXPECT_EQ(verify_result.Signatures().at(0).GetFingerprint(), pinned_fpr);
  }
}

// The same for encrypt+sign, of a file and of a message.
TEST_F(RpgpCoreTest, CoreEncryptSignHonorsPinnedSigningSubkeyTest) {
  const auto pinned_list = PinEachSigningSubkey();
  ASSERT_GE(pinned_list.size(), 2);
  auto encrypt_key =
      GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
          .GetPubkeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(encrypt_key != nullptr);

  for (const auto& [pinned, pinned_fpr] : pinned_list) {
    ASSERT_TRUE(pinned != nullptr) << pinned_fpr.toStdString();
    auto input_file = CreateTempFileAndWriteData("Hello RPGP Pinned EncSign!");
    auto output_file = GetTempFilePath();
    auto [err, data_object] =
        FileCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
            .EncryptSignFileSync({encrypt_key}, {pinned}, input_file, true,
                                 output_file);
    ASSERT_TRUE(err.Ok());

    auto decrypt_output_file = GetTempFilePath();
    auto [err_0, data_object_0] =
        FileCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
            .DecryptVerifyFileSync(output_file, decrypt_output_file);
    ASSERT_TRUE(err_0.Ok());
    auto file_verify = ExtractParams<GpgVerifyResult>(data_object_0, 1);
    ASSERT_EQ(file_verify.Signatures().size(), 1);
    EXPECT_EQ(file_verify.Signatures().at(0).GetFingerprint(), pinned_fpr);

    auto [err_1, data_object_1] =
        MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
            .EncryptSignSync({encrypt_key}, {pinned},
                             GFBuffer(QString("Hello RPGP Pinned!")), true);
    ASSERT_TRUE(err_1.Ok());
    auto [err_2, data_object_2] =
        MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
            .DecryptVerifySync(ExtractParams<GFBuffer>(data_object_1, 2));
    ASSERT_TRUE(err_2.Ok());
    auto msg_verify = ExtractParams<GpgVerifyResult>(data_object_2, 1);
    ASSERT_EQ(msg_verify.Signatures().size(), 1);
    EXPECT_EQ(msg_verify.Signatures().at(0).GetFingerprint(), pinned_fpr);
  }
}

// The "!" pin is matched whatever the case of the key id or fingerprint, and
// marks exactly the subkey it names.
TEST_F(RpgpCoreTest, CorePinSubkeyIsCaseInsensitiveTest) {
  auto key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                 .GetKeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(key != nullptr);

  for (const auto& id :
       {QString(kDefaultSigningSubkeyFpr).toLower(),
        QString(kDefaultSigningSubkeyFpr).right(16).toLower()}) {
    auto pinned = qSharedPointerDynamicCast<GpgKey>(
        AbstractKeyRepository::GetInstance(kRpgpChannelForUnitTest)
            .GetKey(id + "!"));
    ASSERT_TRUE(pinned != nullptr) << id.toStdString();
    QStringList marked;
    for (const auto& s : pinned->SubKeys()) {
      if (s.IsMarked()) marked << s.Fingerprint();
    }
    EXPECT_EQ(marked, QStringList{kDefaultSigningSubkeyFpr})
        << id.toStdString();
  }
}

// A key picked as a whole comes back with its primary marked. That is the key
// itself, not a pin on the primary: it signs with the subkey the engine picks,
// as the key does unpicked. A pinned primary failed on a key whose primary may
// not sign.
TEST_F(RpgpCoreTest, CoreMarkedPrimarySignsAsTheWholeKeyTest) {
  constexpr auto kPrimaryFpr = "3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497";
  auto& repo = AbstractKeyRepository::GetInstance(kRpgpChannelForUnitTest);

  auto sign_with = [](const GpgAbstractKeyPtr& signer) -> QString {
    auto [err, data_object] =
        MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
            .SignSync({signer}, GFBuffer(QString("Hello RPGP Whole Key!")),
                      GpgSignMode::kNORMAL, true);
    if (!err.Ok()) return {};
    auto [err_0, data_object_0] =
        MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
            .VerifySync(ExtractParams<GFBuffer>(data_object, 1), GFBuffer());
    if (!err_0.Ok()) return {};
    auto result = ExtractParams<GpgVerifyResult>(data_object_0, 0);
    if (result.Signatures().size() != 1) return {};
    return result.Signatures().at(0).GetFingerprint();
  };

  const auto whole = repo.GetKey(kPrimaryFpr);
  const auto picked = repo.GetKey(QString(kPrimaryFpr) + "!");
  ASSERT_TRUE(whole != nullptr);
  ASSERT_TRUE(picked != nullptr);

  const auto by_whole = sign_with(whole);
  ASSERT_FALSE(by_whole.isEmpty());
  EXPECT_NE(by_whole, kPrimaryFpr);
  EXPECT_EQ(sign_with(picked), by_whole);
}

namespace {

constexpr auto kLargeFileEnv = "GF_RUN_LARGE_FILE_TESTS";

// Flip the last byte of `path`: inside the SEIPD v1 MDC, or the final SEIPD v2
// authentication tag.
void FlipLastByte(const QString& path) {
  QFile f(path);
  ASSERT_TRUE(f.open(QIODevice::ReadWrite));
  ASSERT_TRUE(f.seek(f.size() - 1));
  char c = 0;
  ASSERT_TRUE(f.getChar(&c));
  ASSERT_TRUE(f.seek(f.size() - 1));
  ASSERT_TRUE(f.putChar(static_cast<char>(c ^ 0xFF)));
}

auto EncryptForTest(const GFBuffer& plain, bool sign) -> QString {
  auto key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                 .GetKeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  EXPECT_TRUE(key != nullptr);
  auto input_file = CreateTempFileAndWriteData(plain);
  auto output_file = GetTempFilePath();
  auto& op = FileCryptoOperation::GetInstance(kRpgpChannelForUnitTest);
  auto [err, data_object] =
      sign
          ? op.EncryptSignFileSync({key}, {key}, input_file, false, output_file)
          : op.EncryptFileSync({key}, input_file, false, output_file);
  EXPECT_TRUE(err.Ok());
  return output_file;
}

}  // namespace

// A tampered file fails as an integrity problem through the same API the GUI
// uses, and the engine keeps no output: neither a new file nor a change to an
// existing one.
TEST_F(RpgpCoreTest, CoreFileDecryptTamperedFileCommitsNothingTest) {
  for (const bool verify : {false, true}) {
    auto cipher =
        EncryptForTest(GFBuffer(QString("tamper me").repeated(4096)), verify);
    FlipLastByte(cipher);

    auto& op = FileCryptoOperation::GetInstance(kRpgpChannelForUnitTest);
    auto fresh = GetTempFilePath();
    auto [err, data_object] = verify ? op.DecryptVerifyFileSync(cipher, fresh)
                                     : op.DecryptFileSync(cipher, fresh);
    EXPECT_EQ(err.code, GFErrorCode::kBAD_DATA) << "verify=" << verify;
    EXPECT_FALSE(QFileInfo::exists(fresh)) << "verify=" << verify;

    auto existing = CreateTempFileAndWriteData(GFBuffer(QString("previous")));
    auto [err_1, data_object_1] =
        verify ? op.DecryptVerifyFileSync(cipher, existing)
               : op.DecryptFileSync(cipher, existing);
    EXPECT_EQ(err_1.code, GFErrorCode::kBAD_DATA);
    const auto [ok, kept] = ReadFileGFBuffer(existing);
    ASSERT_TRUE(ok);
    EXPECT_EQ(kept, GFBuffer(QString("previous")));
  }
}

// The large-file tier (GF_RUN_LARGE_FILE_TESTS=1, run by
// scripts/run_tests.sh --large-file-only): a SEIPD file over the former 1 GiB
// limit, encrypted, signed, decrypted and verified end to end through the C++
// engine API, compared by hash, with bounded peak memory on Linux.
TEST_F(RpgpCoreTest, LargeFileEncryptSignDecryptVerifyAboveFormerLimitTest) {
  if (qEnvironmentVariable(kLargeFileEnv) != "1") {
    GTEST_SKIP() << "large-file tier: set " << kLargeFileEnv << "=1";
  }
  constexpr qint64 kSize = (qint64{1} << 30) + (qint64{1} << 20);

  auto input_file = GetTempFilePath();
  QCryptographicHash want(QCryptographicHash::Sha256);
  {
    QFile f(input_file);
    ASSERT_TRUE(f.open(QIODevice::WriteOnly));
    QByteArray chunk(1 << 20, Qt::Uninitialized);
    quint64 state = 0x5E1D0001;
    for (qint64 written = 0; written < kSize; written += chunk.size()) {
      for (auto& byte : chunk) {
        state = state * 6364136223846793005ULL + 1442695040888963407ULL;
        byte = static_cast<char>(state >> 56);
      }
      want.addData(chunk);
      ASSERT_EQ(f.write(chunk), chunk.size());
    }
  }

  auto key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                 .GetKeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(key != nullptr);
  auto& op = FileCryptoOperation::GetInstance(kRpgpChannelForUnitTest);
  auto cipher = GetTempFilePath();
  auto [err, data_object] =
      op.EncryptSignFileSync({key}, {key}, input_file, false, cipher);
  ASSERT_TRUE(err.Ok());
  QFile::remove(input_file);

#if defined(__linux__)
  // Reset the peak-RSS mark so only the decryption is measured.
  QFile clear_refs("/proc/self/clear_refs");
  if (clear_refs.open(QIODevice::WriteOnly)) clear_refs.write("5");
  auto status_kib = [](const char* field) -> qint64 {
    QFile status("/proc/self/status");
    if (!status.open(QIODevice::ReadOnly)) return -1;
    for (const auto& line : status.readAll().split('\n')) {
      if (line.startsWith(field)) {
        return line.mid(qstrlen(field))
            .trimmed()
            .split(' ')
            .front()
            .toLongLong();
      }
    }
    return -1;
  };
  const auto baseline_kib = status_kib("VmRSS:");
#endif

  auto output = GetTempFilePath();
  auto [err_0, data_object_0] = op.DecryptVerifyFileSync(cipher, output);
  ASSERT_TRUE(err_0.Ok());
  auto verify_result = ExtractParams<GpgVerifyResult>(data_object_0, 1);
  ASSERT_EQ(verify_result.Signatures().size(), 1);
  EXPECT_EQ(verify_result.Signatures().at(0).GetFingerprint(),
            "575572EF0DF799AB884EC6C114C6B0B1596A2755");
  EXPECT_TRUE(verify_result.Signatures().at(0).GetStatus().Ok());

#if defined(__linux__)
  const auto growth_mib = (status_kib("VmHWM:") - baseline_kib) / 1024;
  EXPECT_LT(growth_mib, 256)
      << "peak RSS grew by " << growth_mib << " MiB decrypting a 1 GiB file";
#endif

  QFile out(output);
  ASSERT_TRUE(out.open(QIODevice::ReadOnly));
  QCryptographicHash got(QCryptographicHash::Sha256);
  ASSERT_TRUE(got.addData(&out));
  EXPECT_EQ(out.size(), kSize);
  EXPECT_EQ(got.result(), want.result());
  out.close();
  QFile::remove(output);

  FlipLastByte(cipher);
  auto [err_1, data_object_1] = op.DecryptVerifyFileSync(cipher, output);
  EXPECT_EQ(err_1.code, GFErrorCode::kBAD_DATA);
  EXPECT_FALSE(QFileInfo::exists(output));
  QFile::remove(cipher);
}

}  // namespace GpgFrontend::Test
