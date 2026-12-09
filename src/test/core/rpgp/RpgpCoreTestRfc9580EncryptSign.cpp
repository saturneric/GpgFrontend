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

// RFC 9580 encrypt / sign round-trip tests for the rPGP engine.
//
// These exercise the engine end-to-end on data it produces itself: encrypt ->
// decrypt, sign -> verify (normal / detached / cleartext), and encrypt+sign ->
// decrypt+verify, across a range of payloads (empty, text, binary-with-NUL,
// large) and recipient sets. They complement the known-answer decrypt/verify
// suites by proving the producing side and the consuming side agree.

#include "RpgpCoreTestRfc9580.h"
#include "core//function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/MessageCryptoOperation.h"
#include "core/model/GpgDecryptResult.h"
#include "core/model/GpgEncryptResult.h"
#include "core/model/GpgSignResult.h"
#include "core/model/GpgVerifyResult.h"
#include "core/utils/GpgUtils.h"

namespace GpgFrontend::Test {

namespace {

auto Key1Pub() -> GpgAbstractKeyPtr {
  return GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
      .GetPubkeyPtr(kKey1PrimaryFpr);
}
auto Key1Secret() -> GpgAbstractKeyPtr {
  return GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
      .GetKeyPtr(kKey1PrimaryFpr);
}

auto EncryptThenDecrypt(const GFBuffer& plain, bool ascii, GFError* dec_err)
    -> GFBuffer {
  auto [e_err, e_obj] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptSync({Key1Pub()}, plain, ascii);
  EXPECT_TRUE(e_err.Ok());
  if (!e_err.Ok()) {
    *dec_err = e_err;
    return {};
  }
  auto ct = ExtractParams<GFBuffer>(e_obj, 1);
  auto [d_err, d_obj] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .DecryptSync(ct);
  *dec_err = d_err;
  if (!d_err.Ok()) return {};
  return ExtractParams<GFBuffer>(d_obj, 1);
}

auto MakeBinaryPayload() -> GFBuffer {
  QByteArray bytes;
  for (int i = 0; i < 512; ++i) bytes.append(static_cast<char>(i & 0xFF));
  return GFBuffer(bytes);
}

auto MakeLargePayload() -> GFBuffer {
  QByteArray bytes(200000, 'Z');
  for (int i = 0; i < bytes.size(); i += 7) bytes[i] = static_cast<char>(i);
  return GFBuffer(bytes);
}

}  // namespace

// --- encrypt -> decrypt -----------------------------------------------------

TEST_F(RpgpCoreTest, Rfc9580EncryptDecryptRoundTripAscii) {
  auto plain = GFBuffer(QString("round-trip ascii"));
  GFError err;
  auto out = EncryptThenDecrypt(plain, true, &err);
  ASSERT_TRUE(err.Ok());
  EXPECT_EQ(out, plain);
}

TEST_F(RpgpCoreTest, Rfc9580EncryptDecryptRoundTripBinary) {
  auto plain = GFBuffer(QString("round-trip binary armor off"));
  GFError err;
  auto out = EncryptThenDecrypt(plain, false, &err);
  ASSERT_TRUE(err.Ok());
  EXPECT_EQ(out, plain);
}

TEST_F(RpgpCoreTest, Rfc9580EncryptsAnEmptyPayload) {
  // An empty text is encrypted, as GnuPG does, and decrypts to nothing.
  GFError err;
  auto out = EncryptThenDecrypt(GFBuffer(QByteArray()), true, &err);
  ASSERT_TRUE(err.Ok()) << DescribeGFError(err).second.toStdString();
  EXPECT_TRUE(out.Empty());
}

TEST_F(RpgpCoreTest, Rfc9580EncryptDecryptBinaryPayloadWithNul) {
  auto plain = MakeBinaryPayload();
  GFError err;
  auto out = EncryptThenDecrypt(plain, true, &err);
  ASSERT_TRUE(err.Ok());
  EXPECT_EQ(out, plain);
}

TEST_F(RpgpCoreTest, Rfc9580EncryptDecryptLargePayload) {
  auto plain = MakeLargePayload();
  GFError err;
  auto out = EncryptThenDecrypt(plain, false, &err);
  ASSERT_TRUE(err.Ok());
  EXPECT_EQ(out, plain);
}

TEST_F(RpgpCoreTest, Rfc9580EncryptOutputIsAsciiArmored) {
  auto [err, obj] = MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
                        .EncryptSync({Key1Pub()}, GFBuffer(QString("x")), true);
  ASSERT_TRUE(err.Ok());
  auto ct = ExtractParams<GFBuffer>(obj, 1);
  EXPECT_TRUE(QString::fromUtf8(ct.Data(), static_cast<int>(ct.Size()))
                  .startsWith("-----BEGIN PGP MESSAGE-----"));
}

TEST_F(RpgpCoreTest, Rfc9580EncryptMultiRecipientRoundTrip) {
  auto k1 = Key1Pub();
  auto k2 = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                .GetPubkeyPtr("3BEDAB48EAAAA195006330414DD9733454846D0C");
  auto k3 = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                .GetPubkeyPtr("C54DF5E9E6AD3278C77F5438DA6A97C428EC96C8");
  ASSERT_TRUE(k1 != nullptr && k2 != nullptr && k3 != nullptr);
  auto plain = GFBuffer(QString("multi recipient"));
  auto [e_err, e_obj] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptSync({k1, k2, k3}, plain, true);
  ASSERT_TRUE(e_err.Ok());
  auto ct = ExtractParams<GFBuffer>(e_obj, 1);
  // Decrypts with key1's secret (the only one held by the fixture).
  auto [d_err, d_obj] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .DecryptSync(ct);
  ASSERT_TRUE(d_err.Ok());
  EXPECT_EQ(ExtractParams<GFBuffer>(d_obj, 1), plain);
}

// --- sign -> verify ---------------------------------------------------------

// Standalone verification of an inline (NORMAL-mode) signed message now reports
// the signature as Valid: verify.rs drains the message body before reading
// num_signatures() and verifying each index (one-pass signatures live in
// trailing packets), matching the detached and cleartext round-trips below.
TEST_F(RpgpCoreTest, Rfc9580SignVerifyNormalRoundTrip) {
  auto data = GFBuffer(QString("sign normal"));
  auto [s_err, s_obj] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .SignSync({Key1Secret()}, data, GpgSignMode::kNORMAL, true);
  ASSERT_TRUE(s_err.Ok());
  auto signed_msg = ExtractParams<GFBuffer>(s_obj, 1);
  auto [v_err, v_obj] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .VerifySync(signed_msg, GFBuffer());
  ASSERT_TRUE(v_err.Ok());
  auto r = ExtractParams<GpgVerifyResult>(v_obj, 0);
  ASSERT_FALSE(r.GetSignature().empty());
  EXPECT_TRUE(SignatureIsValid(r.GetSignature().front()));
  EXPECT_EQ(r.GetSignature().front().GetFingerprint(), QString(kKey1SignFpr));
}

TEST_F(RpgpCoreTest, Rfc9580SignVerifyDetachedRoundTrip) {
  auto data = GFBuffer(QString("sign detached"));
  auto [s_err, s_obj] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .SignSync({Key1Secret()}, data, GpgSignMode::kDETACH, true);
  ASSERT_TRUE(s_err.Ok());
  auto sig = ExtractParams<GFBuffer>(s_obj, 1);
  auto [v_err, v_obj] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .VerifySync(data, sig);
  ASSERT_TRUE(v_err.Ok());
  auto r = ExtractParams<GpgVerifyResult>(v_obj, 0);
  ASSERT_FALSE(r.GetSignature().empty());
  EXPECT_TRUE(SignatureIsValid(r.GetSignature().front()));
}

TEST_F(RpgpCoreTest, Rfc9580SignVerifyClearRoundTrip) {
  auto data = GFBuffer(QString("sign cleartext"));
  auto [s_err, s_obj] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .SignSync({Key1Secret()}, data, GpgSignMode::kCLEAR, true);
  ASSERT_TRUE(s_err.Ok());
  auto cleartext = ExtractParams<GFBuffer>(s_obj, 1);
  auto [v_err, v_obj] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .VerifySync(cleartext, GFBuffer());
  ASSERT_TRUE(v_err.Ok());
  auto r = ExtractParams<GpgVerifyResult>(v_obj, 0);
  ASSERT_FALSE(r.GetSignature().empty());
  EXPECT_TRUE(SignatureIsValid(r.GetSignature().front()));
}

TEST_F(RpgpCoreTest, Rfc9580SignDetachedOutputIsAsciiArmored) {
  auto data = GFBuffer(QString("armored sig"));
  auto [s_err, s_obj] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .SignSync({Key1Secret()}, data, GpgSignMode::kDETACH, true);
  ASSERT_TRUE(s_err.Ok());
  auto sig = ExtractParams<GFBuffer>(s_obj, 1);
  EXPECT_TRUE(QString::fromUtf8(sig.Data(), static_cast<int>(sig.Size()))
                  .startsWith("-----BEGIN PGP SIGNATURE-----"));
}

TEST_F(RpgpCoreTest, Rfc9580SignVerifyDetachedTamperedDataFails) {
  auto data = GFBuffer(QString("original data"));
  auto [s_err, s_obj] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .SignSync({Key1Secret()}, data, GpgSignMode::kDETACH, true);
  ASSERT_TRUE(s_err.Ok());
  auto sig = ExtractParams<GFBuffer>(s_obj, 1);
  // Verify the genuine detached signature against tampered data.
  auto [v_err, v_obj] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .VerifySync(GFBuffer(QString("tampered data!")), sig);
  ASSERT_TRUE((v_obj->Check<GpgVerifyResult, GFBuffer>()));
  auto r = ExtractParams<GpgVerifyResult>(v_obj, 0);
  ASSERT_EQ(r.GetSignature().size(), 1);
  EXPECT_FALSE(SignatureIsValid(r.GetSignature().front()));
  EXPECT_EQ(r.GetSignature().front().GetStatus().code,
            GFErrorCode::kBAD_SIGNATURE);
}

TEST_F(RpgpCoreTest, Rfc9580SignsAnEmptyPayload) {
  // An empty text is signed, as GnuPG does, and the signature verifies.
  const auto empty = GFBuffer(QByteArray());
  auto [s_err, s_obj] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .SignSync({Key1Secret()}, empty, GpgSignMode::kDETACH, true);
  ASSERT_TRUE(s_err.Ok());
  auto sig = ExtractParams<GFBuffer>(s_obj, 1);
  auto [v_err, v_obj] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .VerifySync(empty, sig);
  ASSERT_TRUE(v_err.Ok());
  auto r = ExtractParams<GpgVerifyResult>(v_obj, 0);
  ASSERT_FALSE(r.GetSignature().empty());
  EXPECT_TRUE(SignatureIsValid(r.GetSignature().front()));
}

TEST_F(RpgpCoreTest, Rfc9580SignVerifyBinaryPayload) {
  auto data = MakeBinaryPayload();
  auto [s_err, s_obj] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .SignSync({Key1Secret()}, data, GpgSignMode::kDETACH, true);
  ASSERT_TRUE(s_err.Ok());
  auto sig = ExtractParams<GFBuffer>(s_obj, 1);
  auto [v_err, v_obj] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .VerifySync(data, sig);
  ASSERT_TRUE(v_err.Ok());
  auto r = ExtractParams<GpgVerifyResult>(v_obj, 0);
  ASSERT_FALSE(r.GetSignature().empty());
  EXPECT_TRUE(SignatureIsValid(r.GetSignature().front()));
}

TEST_F(RpgpCoreTest, Rfc9580SignVerifyLargePayload) {
  auto data = MakeLargePayload();
  auto [s_err, s_obj] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .SignSync({Key1Secret()}, data, GpgSignMode::kDETACH, true);
  ASSERT_TRUE(s_err.Ok());
  auto sig = ExtractParams<GFBuffer>(s_obj, 1);
  auto [v_err, v_obj] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .VerifySync(data, sig);
  ASSERT_TRUE(v_err.Ok());
  auto r = ExtractParams<GpgVerifyResult>(v_obj, 0);
  ASSERT_FALSE(r.GetSignature().empty());
  EXPECT_TRUE(SignatureIsValid(r.GetSignature().front()));
}

// --- encrypt+sign -> decrypt+verify -----------------------------------------

TEST_F(RpgpCoreTest, Rfc9580EncryptSignDecryptVerifyRoundTrip) {
  auto plain = GFBuffer(QString("sealed and signed"));
  auto [e_err, e_obj] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptSignSync({Key1Pub()}, {Key1Secret()}, plain, true);
  ASSERT_TRUE(e_err.Ok());
  auto ct = ExtractParams<GFBuffer>(e_obj, 2);
  auto [d_err, d_obj] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .DecryptVerifySync(ct);
  ASSERT_TRUE(d_err.Ok());
  ASSERT_TRUE((d_obj->Check<GpgDecryptResult, GpgVerifyResult, GFBuffer>()));
  auto vr = ExtractParams<GpgVerifyResult>(d_obj, 1);
  auto out = ExtractParams<GFBuffer>(d_obj, 2);
  EXPECT_EQ(out, plain);
  ASSERT_FALSE(vr.GetSignature().empty());
  EXPECT_TRUE(SignatureIsValid(vr.GetSignature().front()));
}

TEST_F(RpgpCoreTest, Rfc9580EncryptSignDecryptVerifyReportsSigner) {
  auto plain = GFBuffer(QString("who signed?"));
  auto [e_err, e_obj] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptSignSync({Key1Pub()}, {Key1Secret()}, plain, true);
  ASSERT_TRUE(e_err.Ok());
  auto ct = ExtractParams<GFBuffer>(e_obj, 2);
  auto [d_err, d_obj] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .DecryptVerifySync(ct);
  ASSERT_TRUE(d_err.Ok());
  auto vr = ExtractParams<GpgVerifyResult>(d_obj, 1);
  ASSERT_FALSE(vr.GetSignature().empty());
  // The combined path must attribute the signature exactly as standalone verify
  // does (finding H1/B-Verify: decrypt-verify is as strict/precise as verify).
  EXPECT_EQ(vr.GetSignature().front().GetFingerprint(), QString(kKey1SignFpr));
}

TEST_F(RpgpCoreTest, Rfc9580EncryptSignDecryptVerifyBinaryPayload) {
  auto plain = MakeBinaryPayload();
  auto [e_err, e_obj] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptSignSync({Key1Pub()}, {Key1Secret()}, plain, false);
  ASSERT_TRUE(e_err.Ok());
  auto ct = ExtractParams<GFBuffer>(e_obj, 2);
  auto [d_err, d_obj] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .DecryptVerifySync(ct);
  ASSERT_TRUE(d_err.Ok());
  auto out = ExtractParams<GFBuffer>(d_obj, 2);
  auto vr = ExtractParams<GpgVerifyResult>(d_obj, 1);
  EXPECT_EQ(out, plain);
  ASSERT_FALSE(vr.GetSignature().empty());
  EXPECT_TRUE(SignatureIsValid(vr.GetSignature().front()));
}

TEST_F(RpgpCoreTest, Rfc9580EncryptSignEmptyPayloadIsSafe) {
  // An empty payload encrypted and signed must decrypt and verify: success
  // for a ciphertext nobody can read would be worse than a refusal.
  auto [e_err, e_obj] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptSignSync({Key1Pub()}, {Key1Secret()}, GFBuffer(QByteArray()),
                           true);
  ASSERT_TRUE(e_err.Ok());
  ASSERT_TRUE((e_obj->Check<GpgEncryptResult, GpgSignResult, GFBuffer>()));
  auto [d_err, d_obj] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .DecryptVerifySync(ExtractParams<GFBuffer>(e_obj, 2));
  ASSERT_TRUE(d_err.Ok()) << DescribeGFError(d_err).second.toStdString();
  EXPECT_TRUE(ExtractParams<GFBuffer>(d_obj, 2).Empty());
}

// --- symmetric round-trips --------------------------------------------------

TEST_F(RpgpCoreTest, Rfc9580SymmetricEncryptDecryptRoundTrip) {
  auto plain = GFBuffer(QString("symmetric round-trip"));
  auto [e_err, e_obj] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptSymmetricSync(plain, true);
  ASSERT_TRUE(e_err.Ok());
  auto ct = ExtractParams<GFBuffer>(e_obj, 1);
  auto [d_err, d_obj] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .DecryptSync(ct);
  ASSERT_TRUE(d_err.Ok());
  EXPECT_EQ(ExtractParams<GFBuffer>(d_obj, 1), plain);
}

TEST_F(RpgpCoreTest, Rfc9580SymmetricEncryptDecryptBinaryPayload) {
  auto plain = MakeBinaryPayload();
  auto [e_err, e_obj] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptSymmetricSync(plain, false);
  ASSERT_TRUE(e_err.Ok());
  auto ct = ExtractParams<GFBuffer>(e_obj, 1);
  auto [d_err, d_obj] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .DecryptSync(ct);
  ASSERT_TRUE(d_err.Ok());
  EXPECT_EQ(ExtractParams<GFBuffer>(d_obj, 1), plain);
}

TEST_F(RpgpCoreTest, Rfc9580SymmetricEncryptIsIntegrityProtected) {
  auto plain = GFBuffer(QString("integrity"));
  auto [e_err, e_obj] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .EncryptSymmetricSync(plain, true);
  ASSERT_TRUE(e_err.Ok());
  auto ct = ExtractParams<GFBuffer>(e_obj, 1);
  auto [d_err, d_obj] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .DecryptSync(ct);
  ASSERT_TRUE(d_err.Ok());
  auto r = ExtractParams<GpgDecryptResult>(d_obj, 0);
  // The engine must produce an integrity-protected container, never a SED.
  EXPECT_TRUE(r.MessageIntegrityProtected());
}

// --- consistency across armor mode ------------------------------------------

TEST_F(RpgpCoreTest, Rfc9580EncryptAsciiAndBinaryDecryptToSamePlaintext) {
  auto plain = GFBuffer(QString("armor invariance"));
  GFError e1;
  auto a = EncryptThenDecrypt(plain, true, &e1);
  GFError e2;
  auto b = EncryptThenDecrypt(plain, false, &e2);
  ASSERT_TRUE(e1.Ok());
  ASSERT_TRUE(e2.Ok());
  EXPECT_EQ(a, plain);
  EXPECT_EQ(b, plain);
}

}  // namespace GpgFrontend::Test
