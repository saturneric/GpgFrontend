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

#include "core/model/GpgDecryptResult.h"
#include "core/model/GpgEncryptResult.h"
#include "core/model/GpgImportInformation.h"
#include "core/model/GpgKey.h"
#include "core/model/GpgKeyGenerateInfo.h"
#include "core/model/GpgKeyGroup.h"
#include "core/model/GpgSignature.h"
#include "core/model/GpgVerifyResult.h"

namespace GpgFrontend::Test {

// A default-constructed GpgVerifyResult / GpgSignature is what every *failed*
// verify operation produces: no engine's result is set. These paths need no
// engine, which is precisely why they are reachable when the engine is
// unavailable or the operation errored out.

TEST(SignatureModelTest, DefaultVerifyResultIsNotGood) {
  GpgVerifyResult result;

  EXPECT_FALSE(result.IsGood());
  EXPECT_TRUE(result.Signatures().isEmpty());
}

// Any engine's result is a result, as it is for the sign, decrypt and verify
// models.
TEST(SignatureModelTest, EngineNeutralEncryptResultIsGood) {
  EXPECT_FALSE(GpgEncryptResult().IsGood());
  EXPECT_TRUE(GpgEncryptResult(GFEncryptResult{}).IsGood());
}

// The engine-neutral defaults are what rPGP always means.
TEST(SignatureModelTest, EngineNeutralDecryptResultDefaults) {
  GpgDecryptResult result{GFDecryptResult{}};

  EXPECT_TRUE(result.IsGood());
  EXPECT_FALSE(result.MIME());
  EXPECT_TRUE(result.MessageIntegrityProtected());
  EXPECT_TRUE(result.UnsupportedAlgorithm().isEmpty());
  EXPECT_FALSE(GpgDecryptResult().MessageIntegrityProtected());
}

TEST(SignatureModelTest, DefaultVerifyResultReturnsNoSignatures) {
  GpgVerifyResult result;

  auto signatures = result.Signatures();
  EXPECT_TRUE(signatures.isEmpty());
}

TEST(SignatureModelTest, DefaultVerifyResultErrorDetailIsEmpty) {
  GpgVerifyResult result;

  EXPECT_TRUE(result.ErrorDetail().isEmpty());
}

TEST(SignatureModelTest, DefaultSignatureAccessorsDoNotCrash) {
  GpgSignature sig;

  // every accessor must tolerate the unset state rather than dereferencing a
  // null signature_ref_.
  EXPECT_NO_FATAL_FAILURE({
    (void)sig.GetValidity();
    (void)sig.GetStatus();
    (void)sig.GetSummary();
    (void)sig.GetPubkeyAlgo();
    (void)sig.GetHashAlgo();
    (void)sig.GetCreateTime();
    (void)sig.GetExpireTime();
    (void)sig.GetFingerprint();
    (void)sig.GetSigType();
  });
}

TEST(SignatureModelTest, DefaultSignatureReportsUnknownValidity) {
  GpgSignature sig;

  EXPECT_EQ(sig.GetValidity(), GpgValidity::kUNKNOWN);
}

TEST(SignatureModelTest, DefaultSignatureReportsFailureStatus) {
  GpgSignature sig;

  // an unset signature must never read as a good signature.
  EXPECT_FALSE(sig.GetStatus().Ok());
  EXPECT_EQ((sig.GetSummary() & kSIGSUM_VALID), 0U);
  EXPECT_EQ((sig.GetSummary() & kSIGSUM_GREEN), 0U);
}

TEST(SignatureModelTest, DefaultSignatureReturnsEmptyStrings) {
  GpgSignature sig;

  EXPECT_TRUE(sig.GetPubkeyAlgo().isEmpty());
  EXPECT_TRUE(sig.GetHashAlgo().isEmpty());
  EXPECT_TRUE(sig.GetFingerprint().isEmpty());
  EXPECT_TRUE(sig.GetSigType().isEmpty());
}

TEST(SignatureModelTest, CopiedDefaultSignatureStaysSafe) {
  GpgSignature sig;
  GpgSignature copy(
      sig);  // NOLINT(performance-unnecessary-copy-initialization)

  EXPECT_EQ(copy.GetValidity(), GpgValidity::kUNKNOWN);
  EXPECT_TRUE(copy.GetFingerprint().isEmpty());
}

// Without a trust model, only a good signature vouches for its key.
TEST(SignatureModelTest, ValidityFollowsTheStatusWithoutATrustModel) {
  GFSignature sig;
  sig.status = GFSignatureStatus::kVALID;
  EXPECT_EQ(GpgSignature(sig).GetValidity(), GpgValidity::kFULL);

  for (const auto status :
       {GFSignatureStatus::kBAD_SIGNATURE, GFSignatureStatus::kNO_KEY,
        GFSignatureStatus::kKEY_REVOKED, GFSignatureStatus::kKEY_EXPIRED,
        GFSignatureStatus::kUNKNOWN_ERROR}) {
    sig.status = status;
    EXPECT_EQ(GpgSignature(sig).GetValidity(), GpgValidity::kUNKNOWN)
        << static_cast<int>(status);
  }

  // What an engine with a trust model says is kept.
  sig.status = GFSignatureStatus::kBAD_SIGNATURE;
  sig.validity = GpgValidity::kMARGINAL;
  EXPECT_EQ(GpgSignature(sig).GetValidity(), GpgValidity::kMARGINAL);
}

// rPGP tells a signature made after the revocation from one made before it;
// the second used to read exactly like the first.
TEST(SignatureModelTest, ARevocationBeforeSigningIsToldApart) {
  GFSignature sig;
  sig.status = GFSignatureStatus::kKEY_REVOKED;
  EXPECT_TRUE(GpgSignature(sig).IsKeyRevokedAtSigning());
  EXPECT_EQ(GpgSignature(sig).GetStatus().code, GFErrorCode::kKEY_REVOKED);

  sig.status = GFSignatureStatus::kKEY_REVOKED_SINCE;
  EXPECT_FALSE(GpgSignature(sig).IsKeyRevokedAtSigning());
  EXPECT_EQ(GpgSignature(sig).GetStatus().code, GFErrorCode::kKEY_REVOKED);

  EXPECT_FALSE(GpgSignature().IsKeyRevokedAtSigning());
}

namespace {

/// A key that can do everything: a certifying and signing primary and an
/// encryption subkey, both with their secrets. As rPGP lists it, the key's
/// own state is not copied onto the subkeys.
auto CapableKeyMetadata() -> GFKeyMetadata {
  GFKeyMetadata meta;
  meta.fpr = QString(40, 'A');
  meta.key_id = QString(16, 'A');
  meta.has_secret = true;

  GFSubKeyMetadata primary;
  primary.fpr = meta.fpr;
  primary.key_id = meta.key_id;
  primary.has_secret = true;
  primary.can_certify = true;
  primary.can_sign = true;
  primary.can_auth = true;

  GFSubKeyMetadata encr;
  encr.fpr = QString(40, 'B');
  encr.key_id = QString(16, 'B');
  encr.has_secret = true;
  encr.can_encrypt = true;

  meta.subkeys = {primary, encr};
  return meta;
}

}  // namespace

TEST(KeyModelTest, AUsableKeyHasEveryActualCapability) {
  const GpgKey key(CapableKeyMetadata());

  EXPECT_TRUE(key.IsHasCertCap());
  EXPECT_TRUE(key.IsHasSignCap());
  EXPECT_TRUE(key.IsHasAuthCap());
  EXPECT_TRUE(key.IsHasEncrCap());
}

// A revoked, expired or disabled key cannot be used through any subkey, even
// when the engine left the subkeys' own flags alone.
TEST(KeyModelTest, TheKeyStateGatesEverySubkey) {
  for (int which = 0; which < 3; ++which) {
    auto meta = CapableKeyMetadata();
    if (which == 0) meta.is_revoked = true;
    if (which == 1) meta.is_expired = true;
    if (which == 2) meta.is_disabled = true;
    const GpgKey key(meta);

    EXPECT_FALSE(key.IsHasCertCap()) << which;
    EXPECT_FALSE(key.IsHasSignCap()) << which;
    EXPECT_FALSE(key.IsHasAuthCap()) << which;
    EXPECT_FALSE(key.IsHasEncrCap()) << which;
  }
}

// A subkey read on its own (a subkey row, a recipient chosen by subkey ID)
// reads as revoked, expired or disabled when its key is, though the engine
// left the subkey's own flags alone.
TEST(KeyModelTest, ASubkeyTakesItsKeysState) {
  const GpgKey usable(CapableKeyMetadata());
  for (const auto& s_key : usable.SubKeys()) {
    EXPECT_FALSE(s_key.IsRevoked());
    EXPECT_FALSE(s_key.IsExpired());
    EXPECT_FALSE(s_key.IsDisabled());
  }

  for (int which = 0; which < 4; ++which) {
    auto meta = CapableKeyMetadata();
    if (which == 0) meta.is_revoked = true;
    if (which == 1) meta.is_expired = true;
    // No expiry flag from the engine: the date decides.
    if (which == 2) meta.expires_at = 1;
    if (which == 3) meta.is_disabled = true;
    const GpgKey key(meta);
    const auto s_keys = key.SubKeys();
    ASSERT_EQ(s_keys.size(), 2) << which;
    for (const auto& s_key : s_keys) {
      EXPECT_EQ(s_key.IsRevoked(), which == 0) << which;
      EXPECT_EQ(s_key.IsExpired(), which == 1 || which == 2) << which;
      EXPECT_EQ(s_key.IsDisabled(), which == 3) << which;
    }
  }
}

// The engines store "never expires" as 0. The models hand that out as an
// invalid date, so no caller reads it as an expiry in 1970.
TEST(KeyModelTest, NeverExpiringReadsAsAnInvalidDate) {
  auto meta = CapableKeyMetadata();
  const GpgKey never(meta);
  EXPECT_FALSE(never.ExpirationTime().isValid());
  for (const auto& s_key : never.SubKeys()) {
    EXPECT_FALSE(s_key.ExpirationTime().isValid());
  }
  EXPECT_FALSE(
      GpgKeyGroup("Team Alpha", {}, {}, {}).ExpirationTime().isValid());
  EXPECT_FALSE(GpgSignature().GetExpireTime().isValid());

  constexpr qint64 kExpiresAt = 4102444800;  // 2100-01-01
  meta.expires_at = kExpiresAt;
  for (auto& s_meta : meta.subkeys) s_meta.expires_at = kExpiresAt;
  const GpgKey expiring(meta);
  EXPECT_EQ(expiring.ExpirationTime().toSecsSinceEpoch(), kExpiresAt);
  for (const auto& s_key : expiring.SubKeys()) {
    EXPECT_EQ(s_key.ExpirationTime().toSecsSinceEpoch(), kExpiresAt);
  }
}

TEST(KeyModelTest, DefaultKeysReadAsEmptyInsteadOfCrashing) {
  const GpgKey key;
  EXPECT_FALSE(key.IsGood());
  EXPECT_TRUE(key.ID().isEmpty());
  EXPECT_TRUE(key.Fingerprint().isEmpty());
  EXPECT_TRUE(key.Name().isEmpty());
  EXPECT_FALSE(key.IsPrivateKey());
  EXPECT_FALSE(key.IsHasMasterKey());
  EXPECT_FALSE(key.IsHasCertCap());
  EXPECT_FALSE(key.IsHasEncrCap());
  EXPECT_TRUE(key.SubKeys().isEmpty());
  EXPECT_TRUE(key.UIDs().isEmpty());
  EXPECT_FALSE(key.PrimaryKey().IsGood());
  EXPECT_TRUE(key == GpgKey());

  const GpgSubKey sub;
  EXPECT_FALSE(sub.IsGood());
  EXPECT_TRUE(sub.ID().isEmpty());
  EXPECT_FALSE(sub.IsHasEncrCap());
  EXPECT_FALSE(sub.IsPrivateKey());
  EXPECT_TRUE(sub.Convert2GpgKey() == nullptr);
  EXPECT_TRUE(key.PrimaryKey().ID().isEmpty());

  const GpgUID uid;
  EXPECT_TRUE(uid.GetSignatures().isEmpty());
  EXPECT_TRUE(uid.GetTofuInfos().isEmpty());
}

TEST(KeyModelTest, ADefaultKeyGroupIsNotAGroup) {
  const GpgKeyGroup group;
  EXPECT_FALSE(group.IsGood());
  // Without a repository nothing says its members can be used.
  EXPECT_TRUE(group.IsDisabled());

  const GpgKeyGroup named("Team Alpha", {}, {}, {});
  EXPECT_TRUE(named.IsGood());
  EXPECT_TRUE(named.IsDisabled());
}

TEST(KeyModelTest, AnImportedKeyStartsUnchangedAndWithoutError) {
  const GpgImportInformation::GpgImportedKey key{};
  EXPECT_EQ(key.import_status, 0);
  EXPECT_TRUE(key.error.Ok());

  GpgImportInformation::GpgImportedKey later;
  later.fpr = "X";
  EXPECT_EQ(later.import_status, 0);
}

// The hybrid signing algorithms are offered as primary algorithms, so they
// are found as ones.
TEST(KeyModelTest, HybridPrimaryAlgorithmsAreFound) {
  auto [found, algo] = KeyGenerateInfo::SearchPrimaryKeyAlgo("mldsa65");
  EXPECT_TRUE(found);
  EXPECT_EQ(algo.Id(), "mldsa65");

  auto [ed_found, ed] = KeyGenerateInfo::SearchPrimaryKeyAlgo("ed25519");
  EXPECT_TRUE(ed_found);
  EXPECT_EQ(ed.Id(), "ed25519");

  EXPECT_FALSE(std::get<0>(KeyGenerateInfo::SearchPrimaryKeyAlgo("nope")));
  EXPECT_EQ(KeyGenerateInfo::kNoneAlgo.Name(), KeyGenerateInfo::tr("None"));
}

}  // namespace GpgFrontend::Test
