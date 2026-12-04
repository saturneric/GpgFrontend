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

#include "GpgCoreTest.h"
#include "GpgFrontendTest.h"
#include "core/function/gpg/GpgContext.h"
#include "core/function/openpgp/FileCryptoOperation.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/model/DataObject.h"
#include "core/model/GpgDecryptResult.h"
#include "core/model/GpgEncryptResult.h"
#include "core/model/GpgSignResult.h"
#include "core/model/GpgVerifyResult.h"
#include "core/utils/GpgUtils.h"
#include "core/utils/IOUtils.h"

namespace GpgFrontend::Test {

namespace {

std::atomic<int> g_fixture_prompts{0};

auto WritePassphrase(int fd, const QByteArray& passphrase) -> gpgme_error_t {
  const auto line = passphrase + "\n";
  return gpgme_io_writen(fd, line.constData(), line.size()) == 0
             ? GPG_ERR_NO_ERROR
             : GPG_ERR_CANCELED;
}

/// Answers as the suite's own callback does, and counts the prompts.
auto CountingFixturePassphraseCb(void*, const char*, const char*, int, int fd)
    -> gpgme_error_t {
  g_fixture_prompts++;
  return WritePassphrase(fd, "abcdefg");
}

auto BatchPassphraseCb(void*, const char*, const char*, int, int fd)
    -> gpgme_error_t {
  return WritePassphrase(fd, "batch-pass");
}

void SetTestPassphraseCb(gpgme_passphrase_cb_t cb) {
  auto& ctx = GpgCtx(OpenPGPContext::GetInstance(kGpgChannelForUnitTest));
  ctx.SetPassphraseCb(ctx.DefaultContext(), cb);
  ctx.SetPassphraseCb(ctx.BinaryContext(), cb);
}

}  // namespace

// A batch asks for its symmetric password once and hands it to every file and
// folder: gpg must take it from there, not from the context's own callback
// (pinentry in the application), and the context must be left as it was.
TEST_F(GpgCoreTest, CoreFileEncryptSymmetricGivenPassphraseTest) {
  // Put a callback that answers like the suite's back however the test ends.
  struct RestoreCb {
    ~RestoreCb() { SetTestPassphraseCb(CountingFixturePassphraseCb); }
  } restore_cb;

  SetTestPassphraseCb(CountingFixturePassphraseCb);
  g_fixture_prompts = 0;

  const GFBuffer passphrase(QString("batch-pass"));
  auto& opera = FileCryptoOperation::GetInstance();

  const auto buffer_a = GFBuffer(QString("Batch file A"));
  const auto buffer_b = GFBuffer(QString("Batch file B"));
  const auto input_a = CreateTempFileAndWriteData(buffer_a);
  const auto input_b = CreateTempFileAndWriteData(buffer_b);
  const auto output_a = GetTempFilePath();
  const auto output_b = GetTempFilePath();

  auto [err_a, data_a] =
      opera.EncryptFileSymmetricSync(input_a, true, output_a, passphrase);
  ASSERT_EQ(CheckGpgError(err_a), GPG_ERR_NO_ERROR);
  auto [err_b, data_b] =
      opera.EncryptFileSymmetricSync(input_b, false, output_b, passphrase);
  ASSERT_EQ(CheckGpgError(err_b), GPG_ERR_NO_ERROR);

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
  bool dir_done = false;
  GpgError dir_err = GPG_ERR_GENERAL;
  opera.EncryptDirectorySymmetric(src_dir, false, archive_path, passphrase,
                                  [&](GpgError err, const DataObjectPtr&) {
                                    dir_err = err;
                                    dir_done = true;
                                  });
  WAIT_FOR_TRUE(dir_done, 10000);
  ASSERT_EQ(CheckGpgError(dir_err), GPG_ERR_NO_ERROR);

  EXPECT_EQ(g_fixture_prompts.load(), 0);

  // Each output opens with the given password.
  SetTestPassphraseCb(BatchPassphraseCb);
  for (const auto& [cipher, plain] :
       {std::pair{output_a, buffer_a}, std::pair{output_b, buffer_b}}) {
    const auto decrypted = GetTempFilePath();
    auto [err, data] = opera.DecryptFileSync(cipher, decrypted);
    ASSERT_EQ(CheckGpgError(err), GPG_ERR_NO_ERROR);
    const auto [read_success, out_buffer] = ReadFileGFBuffer(decrypted);
    ASSERT_TRUE(read_success);
    EXPECT_EQ(plain, out_buffer);
  }

  const QString out_dir = work_dir.path() + "/out";
  ASSERT_TRUE(QDir().mkpath(out_dir));
  bool archive_done = false;
  GpgError archive_err = GPG_ERR_GENERAL;
  opera.DecryptArchive(archive_path, out_dir,
                       [&](GpgError err, const DataObjectPtr&) {
                         archive_err = err;
                         archive_done = true;
                       });
  WAIT_FOR_TRUE(archive_done, 10000);
  ASSERT_EQ(CheckGpgError(archive_err), GPG_ERR_NO_ERROR);
  {
    QFile f(out_dir + "/C.txt");
    ASSERT_TRUE(f.open(QIODevice::ReadOnly));
    EXPECT_EQ(f.readAll(), QByteArray("Batch folder C"));
  }

  // The context's own callback is back: the next encryption without a given
  // password asks it.
  SetTestPassphraseCb(CountingFixturePassphraseCb);
  g_fixture_prompts = 0;
  auto [err_c, data_c] =
      opera.EncryptFileSymmetricSync(input_a, true, GetTempFilePath());
  ASSERT_EQ(CheckGpgError(err_c), GPG_ERR_NO_ERROR);
  EXPECT_GE(g_fixture_prompts.load(), 1);
}

// A folder someone encrypted may keep its links, but not one leading out of
// it: decrypted into the user's directory, a link to their keys is a door the
// sender chose.
TEST_F(GpgCoreTest, CoreDecryptArchiveRefusesEscapingSymlinkTest) {
#ifdef Q_OS_WINDOWS
  GTEST_SKIP() << "symbolic links need a privilege on Windows";
#endif
  auto key = GpgKeyRepository::GetInstance().GetPubkeyPtr(
      "E87C6A2D8D95C818DE93B3AE6A2764F8298DEB29");
  ASSERT_TRUE(key != nullptr);
  auto& opera = FileCryptoOperation::GetInstance();

  QTemporaryDir work_dir;
  ASSERT_TRUE(work_dir.isValid());
  const QString src_dir = work_dir.path() + "/src";
  ASSERT_TRUE(QDir().mkpath(src_dir));
  {
    QFile f(src_dir + "/note.txt");
    ASSERT_TRUE(f.open(QIODevice::WriteOnly));
    f.write("inside");
  }
  ASSERT_TRUE(QFile::link("/etc/hostname", src_dir + "/escape"));

  const QString archive_path = work_dir.path() + "/src.tar.gpg";
  std::atomic<bool> enc_done{false};
  GpgError enc_err = GPG_ERR_GENERAL;
  opera.EncryptDirectory({key}, src_dir, false, archive_path,
                         [&](GpgError err, const DataObjectPtr&) {
                           enc_err = err;
                           enc_done = true;
                         });
  WAIT_FOR_TRUE(enc_done.load(), 10000);
  ASSERT_EQ(CheckGpgError(enc_err), GPG_ERR_NO_ERROR);

  const QString out_dir = work_dir.path() + "/out";
  ASSERT_TRUE(QDir().mkpath(out_dir));
  std::atomic<bool> dec_done{false};
  GpgError dec_err = GPG_ERR_NO_ERROR;
  opera.DecryptArchive(archive_path, out_dir,
                       [&](GpgError err, const DataObjectPtr&) {
                         dec_err = err;
                         dec_done = true;
                       });
  WAIT_FOR_TRUE(dec_done.load(), 10000);
  EXPECT_NE(CheckGpgError(dec_err), GPG_ERR_NO_ERROR);
  EXPECT_FALSE(QFileInfo(out_dir + "/escape").isSymLink());
}

#ifdef Q_OS_LINUX
// gpg's output reaches the file through a stdio buffer, and a full disk shows
// only when that is flushed. A small output fits the buffer entirely, so the
// encryption "succeeded" and left an empty file.
TEST_F(GpgCoreTest, CoreFileEncryptToFullDiskFailsTest) {
  if (!QFileInfo::exists("/dev/full")) GTEST_SKIP() << "no /dev/full";

  auto encrypt_key = GpgKeyRepository::GetInstance().GetPubkeyPtr(
      "E87C6A2D8D95C818DE93B3AE6A2764F8298DEB29");
  ASSERT_TRUE(encrypt_key != nullptr);

  const auto input = CreateTempFileAndWriteData(GFBuffer(QString("small")));
  auto [err, data_object] = FileCryptoOperation::GetInstance().EncryptFileSync(
      {encrypt_key}, input, true, "/dev/full");
  EXPECT_NE(CheckGpgError(err), GPG_ERR_NO_ERROR);
}
#endif

TEST_F(GpgCoreTest, CoreFileEncryptDecrTest) {
  auto encrypt_key = GpgKeyRepository::GetInstance().GetPubkeyPtr(
      "E87C6A2D8D95C818DE93B3AE6A2764F8298DEB29");
  ASSERT_TRUE(encrypt_key != nullptr);

  auto buffer = GFBuffer(QString("Hello GpgFrontend!"));
  auto input_file = CreateTempFileAndWriteData(buffer);
  auto output_file = GetTempFilePath();

  auto [err, data_object] = FileCryptoOperation::GetInstance().EncryptFileSync(
      {encrypt_key}, input_file, true, output_file);

  ASSERT_EQ(CheckGpgError(err), GPG_ERR_NO_ERROR);
  ASSERT_TRUE((data_object->Check<GpgEncryptResult>()));
  auto result = ExtractParams<GpgEncryptResult>(data_object, 0);
  ASSERT_TRUE(result.InvalidRecipients().empty());

  auto decrpypt_output_file = GetTempFilePath();
  auto [err_0, data_object_0] =
      FileCryptoOperation::GetInstance().DecryptFileSync(output_file,
                                                         decrpypt_output_file);

  auto decr_result = ExtractParams<GpgDecryptResult>(data_object_0, 0);
  ASSERT_EQ(CheckGpgError(err_0), GPG_ERR_NO_ERROR);
  ASSERT_FALSE(decr_result.Recipients().empty());
  ASSERT_EQ(decr_result.Recipients()[0].keyid, "6A2764F8298DEB29");

  const auto [read_success, out_buffer] =
      ReadFileGFBuffer(decrpypt_output_file);
  ASSERT_TRUE(read_success);
  ASSERT_EQ(buffer, out_buffer);
}

TEST_F(GpgCoreTest, CoreFileEncryptDecrBinaryTest) {
  auto encrypt_key = GpgKeyRepository::GetInstance().GetPubkeyPtr(
      "E87C6A2D8D95C818DE93B3AE6A2764F8298DEB29");
  ASSERT_TRUE(encrypt_key != nullptr);

  auto buffer = GFBuffer(QString("Hello GpgFrontend!"));
  auto input_file = CreateTempFileAndWriteData(buffer);
  auto output_file = GetTempFilePath();

  auto [err, data_object] = FileCryptoOperation::GetInstance().EncryptFileSync(
      {encrypt_key}, input_file, false, output_file);

  ASSERT_EQ(CheckGpgError(err), GPG_ERR_NO_ERROR);
  ASSERT_TRUE((data_object->Check<GpgEncryptResult>()));
  auto result = ExtractParams<GpgEncryptResult>(data_object, 0);
  ASSERT_TRUE(result.InvalidRecipients().empty());

  auto decrpypt_output_file = GetTempFilePath();
  auto [err_0, data_object_0] =
      FileCryptoOperation::GetInstance().DecryptFileSync(output_file,
                                                         decrpypt_output_file);

  ASSERT_EQ(CheckGpgError(err_0), GPG_ERR_NO_ERROR);
  ASSERT_TRUE((data_object_0->Check<GpgDecryptResult>()));
  auto decr_result = ExtractParams<GpgDecryptResult>(data_object_0, 0);
  ASSERT_FALSE(decr_result.Recipients().empty());
  ASSERT_EQ(decr_result.Recipients()[0].keyid, "6A2764F8298DEB29");

  const auto [read_success, out_buffer] =
      ReadFileGFBuffer(decrpypt_output_file);
  ASSERT_TRUE(read_success);
  ASSERT_EQ(buffer, out_buffer);
}

TEST_F(GpgCoreTest, CoreFileEncryptSymmetricDecrTest) {
  auto buffer = GFBuffer(QString("Hello GpgFrontend!"));
  auto input_file = CreateTempFileAndWriteData(buffer);
  auto output_file = GetTempFilePath();

  auto [err, data_object] =
      FileCryptoOperation::GetInstance().EncryptFileSymmetricSync(
          input_file, true, output_file);

  ASSERT_EQ(CheckGpgError(err), GPG_ERR_NO_ERROR);
  ASSERT_TRUE((data_object->Check<GpgEncryptResult>()));
  auto result = ExtractParams<GpgEncryptResult>(data_object, 0);
  ASSERT_TRUE(result.InvalidRecipients().empty());

  auto decrpypt_output_file = GetTempFilePath();
  auto [err_0, data_object_0] =
      FileCryptoOperation::GetInstance().DecryptFileSync(output_file,
                                                         decrpypt_output_file);

  ASSERT_TRUE((data_object_0->Check<GpgDecryptResult>()));

  ASSERT_EQ(CheckGpgError(err_0), GPG_ERR_NO_ERROR);
  auto decrypt_result = ExtractParams<GpgDecryptResult>(data_object_0, 0);
  ASSERT_TRUE(decrypt_result.Recipients().empty());

  const auto [read_success, out_buffer] =
      ReadFileGFBuffer(decrpypt_output_file);
  ASSERT_TRUE(read_success);
  ASSERT_EQ(buffer, out_buffer);
}

TEST_F(GpgCoreTest, CoreFileEncryptSymmetricDecrBinaryTest) {
  auto buffer = GFBuffer(QString("Hello GpgFrontend!"));
  auto input_file = CreateTempFileAndWriteData(buffer);
  auto output_file = GetTempFilePath();

  auto [err, data_object] =
      FileCryptoOperation::GetInstance().EncryptFileSymmetricSync(
          input_file, false, output_file);

  ASSERT_EQ(CheckGpgError(err), GPG_ERR_NO_ERROR);
  ASSERT_TRUE((data_object->Check<GpgEncryptResult>()));
  auto result = ExtractParams<GpgEncryptResult>(data_object, 0);
  ASSERT_TRUE(result.InvalidRecipients().empty());

  auto decrpypt_output_file = GetTempFilePath();
  auto [err_0, data_object_0] =
      FileCryptoOperation::GetInstance().DecryptFileSync(output_file,
                                                         decrpypt_output_file);

  ASSERT_TRUE((data_object_0->Check<GpgDecryptResult>()));

  ASSERT_EQ(CheckGpgError(err_0), GPG_ERR_NO_ERROR);
  auto decrypt_result = ExtractParams<GpgDecryptResult>(data_object_0, 0);
  ASSERT_TRUE(decrypt_result.Recipients().empty());

  const auto [read_success, out_buffer] =
      ReadFileGFBuffer(decrpypt_output_file);
  ASSERT_TRUE(read_success);
  ASSERT_EQ(buffer, out_buffer);
}

TEST_F(GpgCoreTest, CoreFileSignVerifyNormalTest) {
  auto sign_key = GpgKeyRepository::GetInstance().GetPubkeyPtr(
      "467F14220CE8DCF780CF4BAD8465C55B25C9B7D1");
  ASSERT_TRUE(sign_key != nullptr);

  auto input_file = CreateTempFileAndWriteData("Hello GpgFrontend!");
  auto output_file = GetTempFilePath();

  auto [err, data_object] = FileCryptoOperation::GetInstance().SignFileSync(
      {sign_key}, input_file, true, output_file);

  ASSERT_EQ(CheckGpgError(err), GPG_ERR_NO_ERROR);
  ASSERT_TRUE((data_object->Check<GpgSignResult>()));
  auto result = ExtractParams<GpgSignResult>(data_object, 0);
  ASSERT_TRUE(result.InvalidSigners().empty());

  auto [err_0, data_object_0] =
      FileCryptoOperation::GetInstance().VerifyFileSync(input_file,
                                                        output_file);

  ASSERT_EQ(CheckGpgError(err_0), GPG_ERR_NO_ERROR);
  ASSERT_TRUE((data_object_0->Check<GpgVerifyResult>()));
  auto verify_result = ExtractParams<GpgVerifyResult>(data_object_0, 0);
  ASSERT_FALSE(verify_result.GetSignature().empty());
  ASSERT_EQ(verify_result.GetSignature().at(0).GetFingerprint(),
            "467F14220CE8DCF780CF4BAD8465C55B25C9B7D1");
}

TEST_F(GpgCoreTest, CoreFileSignVerifyNormalBinaryTest) {
  auto sign_key = GpgKeyRepository::GetInstance().GetKeyPtr(
      "467F14220CE8DCF780CF4BAD8465C55B25C9B7D1");
  ASSERT_TRUE(sign_key != nullptr);

  ASSERT_TRUE(sign_key->IsPrivateKey());
  ASSERT_TRUE(sign_key->IsHasActualSignCap());

  auto input_file = CreateTempFileAndWriteData("Hello GpgFrontend!");
  auto output_file = GetTempFilePath();

  auto [err, data_object] = FileCryptoOperation::GetInstance().SignFileSync(
      {sign_key}, input_file, false, output_file);

  ASSERT_EQ(CheckGpgError(err), GPG_ERR_NO_ERROR);
  ASSERT_TRUE((data_object->Check<GpgSignResult>()));
  auto result = ExtractParams<GpgSignResult>(data_object, 0);
  ASSERT_TRUE(result.InvalidSigners().empty());

  auto [err_0, data_object_0] =
      FileCryptoOperation::GetInstance().VerifyFileSync(input_file,
                                                        output_file);

  ASSERT_EQ(CheckGpgError(err_0), GPG_ERR_NO_ERROR);
  ASSERT_TRUE((data_object_0->Check<GpgVerifyResult>()));
  auto verify_result = ExtractParams<GpgVerifyResult>(data_object_0, 0);
  ASSERT_FALSE(verify_result.GetSignature().empty());
  ASSERT_EQ(verify_result.GetSignature().at(0).GetFingerprint(),
            "467F14220CE8DCF780CF4BAD8465C55B25C9B7D1");
}

TEST_F(GpgCoreTest, CoreFileEncryptSignDecrVerifyTest) {
  auto encrypt_key = GpgKeyRepository::GetInstance().GetPubkeyPtr(
      "467F14220CE8DCF780CF4BAD8465C55B25C9B7D1");
  ASSERT_TRUE(encrypt_key != nullptr);

  auto sign_key = GpgKeyRepository::GetInstance().GetKeyPtr(
      "8933EB283A18995F45D61DAC021D89771B680FFB");
  ASSERT_TRUE(sign_key != nullptr);

  auto buffer = GFBuffer(QString("Hello GpgFrontend!"));
  auto input_file = CreateTempFileAndWriteData(buffer);
  auto output_file = GetTempFilePath();

  ASSERT_TRUE(sign_key->IsPrivateKey());
  ASSERT_TRUE(sign_key->IsHasActualSignCap());

  auto [err, data_object] =
      FileCryptoOperation::GetInstance().EncryptSignFileSync(
          {encrypt_key}, {sign_key}, input_file, true, output_file);

  ASSERT_TRUE((data_object->Check<GpgEncryptResult, GpgSignResult>()));
  auto encr_result = ExtractParams<GpgEncryptResult>(data_object, 0);
  auto sign_result = ExtractParams<GpgSignResult>(data_object, 1);
  ASSERT_TRUE(encr_result.InvalidRecipients().empty());
  ASSERT_TRUE(sign_result.InvalidSigners().empty());
  ASSERT_EQ(CheckGpgError(err), GPG_ERR_NO_ERROR);

  auto decrpypt_output_file = GetTempFilePath();
  auto [err_0, data_object_0] =
      FileCryptoOperation::GetInstance().DecryptVerifyFileSync(
          output_file, decrpypt_output_file);

  ASSERT_EQ(CheckGpgError(err_0), GPG_ERR_NO_ERROR);
  ASSERT_TRUE((data_object_0->Check<GpgDecryptResult, GpgVerifyResult>()));
  auto decrypt_result = ExtractParams<GpgDecryptResult>(data_object_0, 0);
  auto verify_reult = ExtractParams<GpgVerifyResult>(data_object_0, 1);

  ASSERT_FALSE(decrypt_result.Recipients().empty());
  ASSERT_EQ(decrypt_result.Recipients()[0].keyid, "F89C95A05088CC93");
  ASSERT_FALSE(verify_reult.GetSignature().empty());
  ASSERT_EQ(verify_reult.GetSignature().at(0).GetFingerprint(),
            "8933EB283A18995F45D61DAC021D89771B680FFB");

  const auto [read_success, out_buffer] =
      ReadFileGFBuffer(decrpypt_output_file);
  ASSERT_TRUE(read_success);
  ASSERT_EQ(buffer, out_buffer);
}

TEST_F(GpgCoreTest, CoreFileEncryptSignDecrVerifyBinaryTest) {
  auto encrypt_key = GpgKeyRepository::GetInstance().GetPubkeyPtr(
      "467F14220CE8DCF780CF4BAD8465C55B25C9B7D1");
  ASSERT_TRUE(encrypt_key != nullptr);
  auto sign_key = GpgKeyRepository::GetInstance().GetKeyPtr(
      "8933EB283A18995F45D61DAC021D89771B680FFB");
  ASSERT_TRUE(sign_key != nullptr);

  auto buffer = GFBuffer(QString("Hello GpgFrontend!"));
  auto input_file = CreateTempFileAndWriteData(buffer);
  auto output_file = GetTempFilePath();

  ASSERT_TRUE(sign_key->IsPrivateKey());
  ASSERT_TRUE(sign_key->IsHasActualSignCap());

  auto [err, data_object] =
      FileCryptoOperation::GetInstance().EncryptSignFileSync(
          {encrypt_key}, {sign_key}, input_file, false, output_file);

  ASSERT_TRUE((data_object->Check<GpgEncryptResult, GpgSignResult>()));
  auto encr_result = ExtractParams<GpgEncryptResult>(data_object, 0);
  auto sign_result = ExtractParams<GpgSignResult>(data_object, 1);
  ASSERT_TRUE(encr_result.InvalidRecipients().empty());
  ASSERT_TRUE(sign_result.InvalidSigners().empty());
  ASSERT_EQ(CheckGpgError(err), GPG_ERR_NO_ERROR);

  auto decrpypt_output_file = GetTempFilePath();
  auto [err_0, data_object_0] =
      FileCryptoOperation::GetInstance().DecryptVerifyFileSync(
          output_file, decrpypt_output_file);

  ASSERT_EQ(CheckGpgError(err_0), GPG_ERR_NO_ERROR);
  ASSERT_TRUE((data_object_0->Check<GpgDecryptResult, GpgVerifyResult>()));
  auto decrypt_result = ExtractParams<GpgDecryptResult>(data_object_0, 0);
  auto verify_reult = ExtractParams<GpgVerifyResult>(data_object_0, 1);

  ASSERT_FALSE(decrypt_result.Recipients().empty());
  ASSERT_EQ(decrypt_result.Recipients()[0].keyid, "F89C95A05088CC93");
  ASSERT_FALSE(verify_reult.GetSignature().empty());
  ASSERT_EQ(verify_reult.GetSignature().at(0).GetFingerprint(),
            "8933EB283A18995F45D61DAC021D89771B680FFB");

  const auto [read_success, out_buffer] =
      ReadFileGFBuffer(decrpypt_output_file);
  ASSERT_TRUE(read_success);
  ASSERT_EQ(buffer, out_buffer);
}

}  // namespace GpgFrontend::Test
