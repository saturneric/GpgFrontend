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

// gpgme's operation results, as the GnuPG backend turns them into models.

#include <algorithm>
#include <array>
#include <cstring>

#include "core/function/gpg/GpgModelConvert.h"
#include "core/model/GpgDecryptResult.h"
#include "core/model/GpgEncryptResult.h"
#include "core/model/GpgGenerateKeyResult.h"
#include "core/model/GpgImportInformation.h"
#include "core/model/GpgSignResult.h"

namespace GpgFrontend::Test {

// No gpgme result means the operation produced none: never a good result.
TEST(GpgModelConvertTest, MissingGpgmeResultsAreNotGood) {
  EXPECT_FALSE(EncryptResultOf(nullptr).IsGood());
  EXPECT_FALSE(DecryptResultOf(nullptr).IsGood());
}

TEST(GpgModelConvertTest, GpgmeDecryptResultIsCarriedOver) {
  _gpgme_recipient recipient{};
  std::array<char, 17> keyid{"0123456789ABCDEF"};
  recipient.keyid = keyid.data();
  recipient.pubkey_algo = GPGME_PK_RSA;
  recipient.status = GPG_ERR_NO_SECKEY;

  std::array<char, 9> file_name{"note.txt"};
  _gpgme_op_decrypt_result raw{};
  raw.file_name = file_name.data();
  raw.is_mime = 1;
  raw.legacy_cipher_nomdc = 1;
  raw.recipients = &recipient;

  auto result = DecryptResultOf(&raw);
  ASSERT_TRUE(result.IsGood());
  EXPECT_EQ(result.Filename(), "note.txt");
  EXPECT_TRUE(result.MIME());
  EXPECT_FALSE(result.MessageIntegrityProtected());

  auto recipients = result.Recipients();
  ASSERT_EQ(recipients.size(), 1);
  EXPECT_EQ(recipients.front().keyid, "0123456789ABCDEF");
  EXPECT_EQ(recipients.front().status.code, GFErrorCode::kNO_SECRET_KEY);
}

// RFC 9580 9.3: a message in IDEA, TripleDES or CAST5 decrypts with a
// warning, worded as the rPGP engine words it. gpgme names the cipher and its
// mode, e.g. "CAST5.CFB" or "3DES.CFB".
TEST(GpgModelConvertTest, ADeprecatedCipherCarriesAWarning) {
  const std::array<std::pair<const char*, const char*>, 3> deprecated = {{
      {"CAST5.CFB", "CAST5"},
      {"3DES.CFB", "TripleDES"},
      {"IDEA.CFB", "IDEA"},
  }};
  for (const auto& [algo, name] : deprecated) {
    std::array<char, 16> symkey_algo{};
    std::copy_n(algo, std::strlen(algo), symkey_algo.begin());
    _gpgme_op_decrypt_result raw{};
    raw.symkey_algo = symkey_algo.data();

    const auto warning = DecryptResultOf(&raw).CipherWarning();
    const auto expected =
        (QString("the message is encrypted with %1, a deprecated cipher whose "
                 "confidentiality is suspect (RFC 9580 ") +
         QChar(0x00A7) + "9.3)")
            .arg(name);
    EXPECT_EQ(warning, expected) << algo;
  }

  for (const auto* algo : {"AES256.OCB", "AES128.CFB", "TWOFISH.CFB", ""}) {
    std::array<char, 16> symkey_algo{};
    std::copy_n(algo, std::strlen(algo), symkey_algo.begin());
    _gpgme_op_decrypt_result raw{};
    raw.symkey_algo = symkey_algo.data();
    EXPECT_TRUE(DecryptResultOf(&raw).CipherWarning().isEmpty()) << algo;
  }
}

TEST(GpgModelConvertTest, GpgmeInvalidRecipientsAreCarriedOver) {
  std::array<char, 5> fpr{"ABCD"};
  _gpgme_invalid_key invalid{};
  invalid.fpr = fpr.data();
  invalid.reason = GPG_ERR_UNUSABLE_PUBKEY;

  _gpgme_op_encrypt_result raw{};
  raw.invalid_recipients = &invalid;

  auto result = EncryptResultOf(&raw);
  ASSERT_TRUE(result.IsGood());
  auto invalids = result.InvalidRecipients();
  ASSERT_EQ(invalids.size(), 1);
  EXPECT_EQ(std::get<0>(invalids.front()), "ABCD");
  EXPECT_EQ(std::get<1>(invalids.front()).code,
            GFErrorCode::kUNUSABLE_PUBLIC_KEY);
}

TEST(GpgModelConvertTest, GpgmeGenerateKeyResultIsCarriedOver) {
  EXPECT_FALSE(GenerateKeyResultOf(nullptr).IsGood());
  EXPECT_TRUE(GpgGenerateKeyResult().GetFingerprint().isEmpty());

  std::array<char, 5> fpr{"ABCD"};
  _gpgme_op_genkey_result raw{};
  raw.fpr = fpr.data();

  auto result = GenerateKeyResultOf(&raw);
  EXPECT_TRUE(result.IsGood());
  EXPECT_EQ(result.GetFingerprint(), "ABCD");
}

// The signature mode is a value: NORMAL is 0, so testing it as a bit called
// every normal signature "Unknown".
TEST(GpgModelConvertTest, GpgmeSignatureModeIsNamed) {
  const std::array<std::pair<gpgme_sig_mode_t, const char*>, 3> modes = {{
      {GPGME_SIG_MODE_NORMAL, "Normal"},
      {GPGME_SIG_MODE_CLEAR, "Clear"},
      {GPGME_SIG_MODE_DETACH, "Detach"},
  }};
  for (const auto& [mode, name] : modes) {
    std::array<char, 5> fpr{"ABCD"};
    _gpgme_new_signature signature{};
    signature.type = mode;
    signature.fpr = fpr.data();
    signature.hash_algo = GPGME_MD_SHA256;
    signature.pubkey_algo = GPGME_PK_EDDSA;

    _gpgme_op_sign_result raw{};
    raw.signatures = &signature;

    auto result = SignResultOf(&raw);
    const auto signatures = result.Signatures();
    ASSERT_EQ(signatures.size(), 1);
    EXPECT_EQ(signatures.front().GetSigType(), QString(name));
  }
}

TEST(GpgModelConvertTest, GpgmeImportResultIsCarriedOver) {
  EXPECT_EQ(ImportInformationOf(nullptr).considered, 0);

  std::array<char, 5> fpr{"ABCD"};
  _gpgme_import_status status{};
  status.fpr = fpr.data();
  status.status = GPGME_IMPORT_NEW | GPGME_IMPORT_SECRET;

  _gpgme_op_import_result raw{};
  raw.considered = 2;
  raw.imported = 1;
  raw.secret_unchanged = 1;
  raw.imports = &status;

  auto info = ImportInformationOf(&raw);
  EXPECT_EQ(info.considered, 2);
  EXPECT_EQ(info.imported, 1);
  EXPECT_EQ(info.secret_unchanged, 1);
  ASSERT_EQ(info.imported_keys.size(), 1U);
  EXPECT_EQ(info.imported_keys.front().fpr, "ABCD");
  EXPECT_EQ(info.imported_keys.front().import_status, 17);
  EXPECT_TRUE(info.imported_keys.front().error.Ok());
}

TEST(GpgModelConvertTest, AKeyGnuPGRefusedCarriesItsError) {
  std::array<char, 5> fpr{"ABCD"};
  _gpgme_import_status status{};
  status.fpr = fpr.data();
  status.result = gpgme_error(GPG_ERR_BAD_SIGNATURE);

  _gpgme_op_import_result raw{};
  raw.considered = 1;
  raw.not_imported = 1;
  raw.imports = &status;

  const auto info = ImportInformationOf(&raw);
  ASSERT_EQ(info.imported_keys.size(), 1U);
  EXPECT_FALSE(info.imported_keys.front().error.Ok());
}

TEST(GpgModelConvertTest, AStubbedPrimaryHoldsNoSecretOfItsOwn) {
  // gpg --export-secret-subkeys: the key is secret, its primary a stub.
  _gpgme_subkey subkey{};
  _gpgme_subkey primary{};
  primary.secret = 0;
  primary.next = &subkey;
  subkey.secret = 1;

  _gpgme_key key{};
  // Each adoption takes over (and later releases) one reference; one more is
  // held here, so nothing frees what lives on this stack.
  key._refs = 3;
  key.secret = 1;
  key.subkeys = &primary;
  {
    const auto meta = AdoptGpgmeKey(&key);
    EXPECT_TRUE(meta.has_secret);
    EXPECT_FALSE(meta.primary_has_secret);
  }

  primary.secret = 1;
  {
    const auto meta = AdoptGpgmeKey(&key);
    EXPECT_TRUE(meta.primary_has_secret);
  }
  EXPECT_EQ(key._refs, 1U);
}

// The card's "Key is valid for?" answer: whole days, never 0 for a date
// still ahead (0 means "never"), and nothing for a date that has passed.
TEST(GpgModelConvertTest, ACardExpiryIsWholeDaysAhead) {
  // In UTC, so a daylight saving change within the days does not move them.
  const auto now = QDateTime::currentDateTimeUtc();
  EXPECT_FALSE(GnuPGDaysFromNow(now.addSecs(-60)).has_value());
  EXPECT_FALSE(GnuPGDaysFromNow(now.addDays(-3)).has_value());
  EXPECT_EQ(GnuPGDaysFromNow(now.addSecs(3600)), std::optional<qint64>(1));
  // A date picked a moment ago as "two years" is still two years of days.
  EXPECT_EQ(GnuPGDaysFromNow(now.addDays(730).addSecs(-5)),
            std::optional<qint64>(730));
  EXPECT_EQ(GnuPGDaysFromNow(now.addDays(10).addSecs(60)),
            std::optional<qint64>(11));
}

}  // namespace GpgFrontend::Test
