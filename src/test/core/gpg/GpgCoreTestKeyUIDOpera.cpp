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

#include <array>
#include <optional>

#include "GpgCoreTest.h"
#include "core/GFConstants.h"
#include "core/function/gpg/GpgAttributeHelper.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/KeyImportExportOperation.h"
#include "core/function/openpgp/KeyManagementOperation.h"
#include "core/function/openpgp/UserIdOperation.h"
#include "core/model/GpgImportInformation.h"
#include "core/utils/GpgUtils.h"

static const char* test_private_key_data = R"(
-----BEGIN PGP PRIVATE KEY BLOCK-----

lHQEZ0N2exMFK4EEAAoCAwTmBGWDMqzfdx1fkGjuWHP/R6F2ZvvlolcVNJAImWKl
ew0ncmSH1/pOQ7vAud9yPnkDZfhJpcKHl1G4q/Bu5YyiAAEA5sIYAJtXCFrI5upG
Lk8XmdqGCn5c8gKsWVUikrqdKkcOLrQbZmZmZmZmKGZmZmZmKTxmZmZmQGZmZi5m
ZmY+iJkEExMIAEEWIQQwn1gjkF+wDtnB6TLy2N+l8QneRwUCZ0N2ewIbIwUJA8Jm
8wULCQgHAgIiAgYVCgkICwIEFgIDAQIeBwIXgAAKCRDy2N+l8QneR2ptAQCRE6T3
HhNp7CHVk1DkxTIj4i7Mw1Em7Cwvctr8usPhBwD/YECZLMowPLNZO4GFhIH+1Etd
GZ2d0Gbb51DUlPZUO2K0HGdnZ2dnZyhnZ2dnZyk8Z2dnZ2dAZ2dnLmdnZz6ImQQT
EwgAQRYhBDCfWCOQX7AO2cHpMvLY36XxCd5HBQJnRjCtAhsjBQkDwmbzBQsJCAcC
AiICBhUKCQgLAgQWAgMBAh4HAheAAAoJEPLY36XxCd5HaD8BAPvBCdzFSeGXyFXh
4Sn4tVpwlnJOwzC0ECGYSieaNjocAQChWIXVinXAQ5U/oslqR2+Gg1s2o8gTKVbv
ZE6T+6Vvc7QgaGhoaGhoKGhoaGhoaGgpPGhoaGhoQGhoaGguaGhoaD6ImQQTEwgA
QRYhBDCfWCOQX7AO2cHpMvLY36XxCd5HBQJnRjC2AhsjBQkDwmbzBQsJCAcCAiIC
BhUKCQgLAgQWAgMBAh4HAheAAAoJEPLY36XxCd5HqE0A/R9wq+ZobC2Iztoudcg/
eKXp1hs1D9zv7R6KkLdbB4zXAP0ch5qZnrb+U/wIuhq+oOwJknMsD/njB263eUgb
AXNh2rQdeXl5eXkoeXl5eXl5KTx5eXl5eUB5eXl5Lnl5eT6ImQQTEwgAQRYhBDCf
WCOQX7AO2cHpMvLY36XxCd5HBQJnRjDBAhsjBQkDwmbzBQsJCAcCAiICBhUKCQgL
AgQWAgMBAh4HAheAAAoJEPLY36XxCd5HcycA/RwytAvY8ryaR4qUPN8g1NSX3Dv8
SHYYu2cZJuck+lVxAQDxcyljEIZKVqOpNfWRZyqcRvE8kr64PymJTAPYOVdBuA==
=4Hms
-----END PGP PRIVATE KEY BLOCK-----
)";

// An unprotected ed25519 key whose user IDs are, in gpg's edit menu, "Second"
// (primary), "First", a photo ID, then "Third". gpgme leaves the photo out of
// the key's user ID list, so "Third" is third there and fourth in the menu.
static const char* test_photo_key_data = R"(
-----BEGIN PGP PRIVATE KEY BLOCK-----

lFgEaw8H3xYJKwYBBAHaRw8BAQdAzjJnyff/uOBOzq8NnA4JbDoCxNYSnwSAWAWf
q/GibeEAAP9FvDGa2dXvgtNDRomQZ/9nYgLj5DLfo70pDI4ec3m2DhFZtCNQaG90
byBUZXN0IEZpcnN0IDxmaXJzdEBwaG90by50ZXN0PoiQBBMWCgA4FiEE24S64EGk
BNaevL/rHTLDHg7TOwYFAmsPB98CGwMFCwkIBwIGFQoJCAsCBBYCAwECHgECF4AA
CgkQHTLDHg7TOwbWPAEAotO0HxQ1LqDAQWBbieFtO5yp3c2fZurJjhswnTvD1uAB
ALc1ZJ68gqJ+rxO9Biv770Jt8Zriyi9CdScpXSRv5BME0SgnARAAAQEAAAAAAAAA
AAAAAAD/2P/gABBKRklGAAEBAAABAAEAAP/ZiJAEExYKADgWIQTbhLrgQaQE1p68
v+sdMsMeDtM7BgUCaw8H4AIbAwULCQgHAgYVCgkICwIEFgIDAQIeAQIXgAAKCRAd
MsMeDtM7BnXFAP9BRFftDA5EBgNpGrShCNMBwDuXueOxl0rwQWKf+2mZ5QEAnPxG
S+dNvBxQuBsJSDOvzBNoLDWHlGS+MpDEJyvWfgC0JVBob3RvIFRlc3QgU2Vjb25k
IDxzZWNvbmRAcGhvdG8udGVzdD6IkAQTFgoAOBYhBNuEuuBBpATWnry/6x0ywx4O
0zsGBQJrDwfgAhsDBQsJCAcCBhUKCQgLAgQWAgMBAh4BAheAAAoJEB0ywx4O0zsG
WsIBALz95yIPsYVDRV7QtqXRJ2n87XvVkrzZx4HNdjsh4BeHAQCfnQ2YZtGBgLol
Pg0LADXHx3tSxSA1sIjHVqHzLp2rDrQjUGhvdG8gVGVzdCBUaGlyZCA8dGhpcmRA
cGhvdG8udGVzdD6IkAQTFgoAOBYhBNuEuuBBpATWnry/6x0ywx4O0zsGBQJrDwfg
AhsDBQsJCAcCBhUKCQgLAgQWAgMBAh4BAheAAAoJEB0ywx4O0zsGNKsA/jzzWUgp
g5iY7HXoIASu7LYgTceL5+qfrPTozXUl/bDLAP9syxaX+CO0P4P5+3ct6FI6QDj7
p25/J16ZWc9aYOyJAg==
=1cvJ
-----END PGP PRIVATE KEY BLOCK-----
)";

namespace GpgFrontend::Test {

namespace {

constexpr auto kPhotoKeyId = "1D32C31E0ED33B06";
constexpr auto kPhotoKeyThirdUid = "Photo Test Third <third@photo.test>";

auto ImportPhotoKey() -> GpgKeyPtr {
  GpgKeyRepository::GetInstance().FlushKeyCache();
  KeyImportExportOperation::GetInstance().ImportKey(
      GFBuffer(QString::fromLatin1(test_photo_key_data)));
  GpgKeyRepository::GetInstance().FlushKeyCache();
  return GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
      .GetKeyPtr(kPhotoKeyId);
}

auto UidNamed(const GpgKeyPtr& key, const QString& uid)
    -> std::optional<GpgUID> {
  for (const auto& u : key->UIDs()) {
    if (u.GetUID() == uid) return u;
  }
  return std::nullopt;
}

}  // namespace

// The menu numbers the photo along with the user IDs. Selected by its
// position in gpgme's list, "Third" was the photo, and the photo went instead.
TEST_F(GpgCoreTest, CoreDeleteUIDBehindPhotoTest) {
  auto key = ImportPhotoKey();
  ASSERT_TRUE(key != nullptr);
  ASSERT_EQ(key->UIDs().size(), 3);
  ASSERT_TRUE(UidNamed(key, kPhotoKeyThirdUid).has_value());

  ASSERT_OP_WITHIN(
      UserIdOperation::GetInstance().DeleteUID(key, kPhotoKeyThirdUid), 3000);

  GpgKeyRepository::GetInstance().FlushKeyCache();
  key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
            .GetKeyPtr(kPhotoKeyId);
  ASSERT_TRUE(key != nullptr);
  EXPECT_EQ(key->UIDs().size(), 2);
  EXPECT_FALSE(UidNamed(key, kPhotoKeyThirdUid).has_value());

  KeyManagementOperation::GetInstance().DeleteKey(key);
  GpgKeyRepository::GetInstance().FlushKeyCache();
}

TEST_F(GpgCoreTest, CoreAttributesOfAPhotoKeyTest) {
  auto key = ImportPhotoKey();
  ASSERT_TRUE(key != nullptr);

  const auto attrs =
      GpgAttributeHelper::GetInstance().GetAttributes(key->Fingerprint());
  ASSERT_EQ(attrs.size(), 1);
  EXPECT_TRUE(attrs.front().valid);
  EXPECT_EQ(attrs.front().ext, u"jpg"_s);
  EXPECT_EQ(attrs.front().fpr.toUpper(), key->Fingerprint().toUpper());

  KeyManagementOperation::GetInstance().DeleteKey(key);
  GpgKeyRepository::GetInstance().FlushKeyCache();
}

namespace {

/// An image attribute: a 16-byte header saying JPEG, then the payload.
auto PhotoBlob(const QByteArray& payload) -> QByteArray {
  QByteArray blob(16, '\0');
  blob[0] = 16;
  blob[2] = 1;
  blob[3] = 1;
  return blob + payload;
}

auto AttributeLine(const QString& fpr, qsizetype octets) -> QByteArray {
  return u"[GNUPG:] ATTRIBUTE %1 %2 1 1 1 1700000000 0 1\n"_s.arg(fpr)
      .arg(octets)
      .toUtf8();
}

}  // namespace

// A key ID can name more than one key, and a listing by it then holds the
// photos of all of them. Only the asked-for key's photos are its own.
TEST(GpgAttributeParseTest, KeepsOnlyTheAskedForKey) {
  const auto mine = u"DB84BAE041A404D69EBCBFEB1D32C31E0ED33B06"_s;
  const auto other = u"0000000000000000000000001D32C31E0ED33B06"_s;
  const auto other_blob = PhotoBlob("\xFF\xD8\xFFother");
  const auto my_blob = PhotoBlob("\xFF\xD8\xFFmine");

  const auto attrs = GpgAttributeHelper::ParseAttributes(
      AttributeLine(other, other_blob.size()) +
          AttributeLine(mine.toLower(), my_blob.size()),
      other_blob + my_blob, mine);

  ASSERT_EQ(attrs.size(), 1);
  EXPECT_TRUE(attrs.front().valid);
  EXPECT_EQ(attrs.front().payload, QByteArray("\xFF\xD8\xFFmine"));
}

// The blobs are cut by the sizes the status lines give. Anything else on the
// stream shifts them all, so none is taken then.
TEST(GpgAttributeParseTest, StrayBytesInvalidateTheBlobs) {
  const auto fpr = u"DB84BAE041A404D69EBCBFEB1D32C31E0ED33B06"_s;
  const auto blob = PhotoBlob("\xFF\xD8\xFFmine");

  const auto attrs = GpgAttributeHelper::ParseAttributes(
      AttributeLine(fpr, blob.size()), "x" + blob, fpr);

  ASSERT_EQ(attrs.size(), 1);
  EXPECT_FALSE(attrs.front().valid);
}

// gpg logs some warnings (an unsafe home directory) on stderr before it reads
// --logger-fd. They come before the blobs, as whole lines, and are skipped.
TEST(GpgAttributeParseTest, LogLinesBeforeTheBlobsAreSkipped) {
  const auto fpr = u"DB84BAE041A404D69EBCBFEB1D32C31E0ED33B06"_s;
  const auto blob = PhotoBlob("\xFF\xD8\xFFmine");

  const auto attrs = GpgAttributeHelper::ParseAttributes(
      AttributeLine(fpr, blob.size()),
      "gpg: WARNING: unsafe permissions on homedir '/tmp/h'\n" + blob, fpr);

  ASSERT_EQ(attrs.size(), 1);
  EXPECT_TRUE(attrs.front().valid);
  EXPECT_EQ(attrs.front().payload, QByteArray("\xFF\xD8\xFFmine"));
}

// The image header gives its own length in its first two bytes (little
// endian), and its encoding in the fourth. A header that is too short, longer
// than the blob, or a blob too short for any header, is not an image; one
// that is not marked JPEG is still one, kept as bytes unless they say JPEG.
TEST(GpgAttributeParseTest, TheImageHeaderIsReadAsItSays) {
  const auto fpr = u"DB84BAE041A404D69EBCBFEB1D32C31E0ED33B06"_s;
  const auto parse = [&fpr](const QByteArray& blob) {
    return GpgAttributeHelper::ParseAttributes(AttributeLine(fpr, blob.size()),
                                               blob, fpr);
  };
  // A header of @p size bytes that says it is @p length long.
  const auto with_header = [](int length, int size, int encoding,
                              const QByteArray& payload) {
    QByteArray blob(size, '\0');
    blob[0] = static_cast<char>(length & 0xFF);
    blob[1] = static_cast<char>((length >> 8) & 0xFF);
    blob[2] = 1;
    blob[3] = static_cast<char>(encoding);
    return blob + payload;
  };

  struct Case {
    const char* what;
    QByteArray blob;
    bool valid;
    QByteArray payload;
    QString ext;
  };
  const std::array cases{
      Case{"a header shorter than 16 bytes", with_header(8, 16, 1, "pic"),
           false},
      Case{"a header longer than the blob", with_header(256, 16, 1, "pic"),
           false},
      Case{"a blob too short for a header", QByteArray(15, '\x10'), false},
      Case{"a longer header", with_header(20, 20, 1, "pic"), true, "pic",
           u"jpg"_s},
      Case{"no encoding, JPEG bytes", with_header(16, 16, 0, "\xFF\xD8\xFFpic"),
           true, "\xFF\xD8\xFFpic", u"jpg"_s},
      Case{"no encoding, other bytes", with_header(16, 16, 0, "\x89PNG"), true,
           "\x89PNG", u"bin"_s},
  };

  for (const auto& c : cases) {
    SCOPED_TRACE(c.what);
    const auto attrs = parse(c.blob);
    ASSERT_EQ(attrs.size(), 1);
    EXPECT_EQ(attrs.front().valid, c.valid);
    if (!c.valid) continue;
    EXPECT_EQ(attrs.front().payload, c.payload);
    EXPECT_EQ(attrs.front().ext, c.ext);
  }
}

// A status line promising more bytes than the stream holds takes none of
// them.
TEST(GpgAttributeParseTest, ABlobLongerThanTheStreamIsNotTaken) {
  const auto fpr = u"DB84BAE041A404D69EBCBFEB1D32C31E0ED33B06"_s;
  const auto blob = PhotoBlob("\xFF\xD8\xFFmine");

  const auto attrs = GpgAttributeHelper::ParseAttributes(
      AttributeLine(fpr, blob.size() + 1), blob, fpr);

  ASSERT_EQ(attrs.size(), 1);
  EXPECT_FALSE(attrs.front().valid);
  EXPECT_TRUE(attrs.front().payload.isEmpty());
}

TEST_F(GpgCoreTest, CoreRevokeUIDBehindPhotoTest) {
  auto key = ImportPhotoKey();
  ASSERT_TRUE(key != nullptr);
  ASSERT_TRUE(UidNamed(key, kPhotoKeyThirdUid).has_value());

  ASSERT_OP_WITHIN(UserIdOperation::GetInstance().RevokeUID(
                       key, kPhotoKeyThirdUid, 4, "gone"),
                   3000);

  GpgKeyRepository::GetInstance().FlushKeyCache();
  key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
            .GetKeyPtr(kPhotoKeyId);
  ASSERT_TRUE(key != nullptr);
  const auto third = UidNamed(key, kPhotoKeyThirdUid);
  ASSERT_TRUE(third.has_value());
  EXPECT_TRUE(third->GetRevoked());

  KeyManagementOperation::GetInstance().DeleteKey(key);
  GpgKeyRepository::GetInstance().FlushKeyCache();
}

TEST_F(GpgCoreTest, CoreDeleteUIDTestA) {
  auto info = KeyImportExportOperation::GetInstance().ImportKey(
      GFBuffer(QString::fromLatin1(test_private_key_data)));

  ASSERT_EQ(info->not_imported, 0);
  ASSERT_EQ(info->imported, 1);

  auto key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
                 .GetKeyPtr("F2D8DFA5F109DE47");
  ASSERT_TRUE(key->IsGood());

  auto uids = key->UIDs();

  ASSERT_EQ(uids.size(), 4);
  ASSERT_EQ(uids[2].GetUID(), "gggggg(ggggg)<ggggg@ggg.ggg>");

  ASSERT_OP_WITHIN(UserIdOperation::GetInstance().DeleteUID(
                       key, "gggggg(ggggg)<ggggg@ggg.ggg>"),
                   3000);

  GpgKeyRepository::GetInstance().FlushKeyCache();
  key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
            .GetKeyPtr("F2D8DFA5F109DE47");
  ASSERT_TRUE(key != nullptr);

  uids = key->UIDs();

  ASSERT_EQ(uids.size(), 3);
  ASSERT_EQ(uids[2].GetUID(), "hhhhhh(hhhhhhh)<hhhhh@hhhh.hhhh>");

  KeyManagementOperation::GetInstance().DeleteKey(key);
  GpgKeyRepository::GetInstance().FlushKeyCache();
}

TEST_F(GpgCoreTest, CoreRevokeUIDTestA) {
  GpgKeyRepository::GetInstance().FlushKeyCache();
  auto info = KeyImportExportOperation::GetInstance().ImportKey(
      GFBuffer(QString::fromLatin1(test_private_key_data)));

  ASSERT_EQ(info->not_imported, 0);
  ASSERT_EQ(info->imported, 1);

  auto key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
                 .GetKeyPtr("F2D8DFA5F109DE47");
  ASSERT_TRUE(key != nullptr);

  auto uids = key->UIDs();

  ASSERT_EQ(uids.size(), 4);
  ASSERT_EQ(uids[2].GetUID(), "gggggg(ggggg)<ggggg@ggg.ggg>");

  ASSERT_OP_WITHIN(
      UserIdOperation::GetInstance().RevokeUID(
          key, "gggggg(ggggg)<ggggg@ggg.ggg>", 4, "H\nEEEEEL\n\n\n\nL   \n0\n"),
      3000);

  GpgKeyRepository::GetInstance().FlushKeyCache();
  key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
            .GetKeyPtr("F2D8DFA5F109DE47");
  ASSERT_TRUE(key != nullptr);

  uids = key->UIDs();

  ASSERT_EQ(uids.size(), 4);
  ASSERT_EQ(uids[2].GetUID(), "gggggg(ggggg)<ggggg@ggg.ggg>");
  ASSERT_TRUE(uids[2].GetRevoked());

  KeyManagementOperation::GetInstance().DeleteKey(key);
  GpgKeyRepository::GetInstance().FlushKeyCache();
}

namespace {

// Unprotected RSA test key from :/test/gpg_keys (pv3.key), able to certify.
constexpr auto kCertifierKeyId = "8465C55B25C9B7D1";
constexpr auto kTargetKeyId = "F2D8DFA5F109DE47";

auto ImportCertifyTarget(bool renew = true) -> GpgKeyPtr {
  GpgKeyRepository::GetInstance().FlushKeyCache();
  KeyImportExportOperation::GetInstance().ImportKey(
      GFBuffer(QString::fromLatin1(test_private_key_data)));
  auto key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
                 .GetKeyPtr(kTargetKeyId);
  // The fixture's expiry has passed, and GnuPG certifies no expired key: its
  // own secret is here, so it is made valid again first.
  if (renew && key != nullptr && key->IsExpired()) {
    KeyManagementOperation::GetInstance().SetExpire(key, {}, std::nullopt);
    GpgKeyRepository::GetInstance().FlushKeyCache();
    key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
              .GetKeyPtr(kTargetKeyId);
  }
  return key;
}

auto ReloadKey(const QString& key_id) -> GpgKeyPtr {
  GpgKeyRepository::GetInstance().FlushKeyCache();
  return GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
      .GetKeyPtr(key_id);
}

auto CertifierKeys() -> GpgAbstractKeyPtrList {
  auto signer = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
                    .GetKeyPtr(kCertifierKeyId);
  if (signer == nullptr) return {};
  return {signer};
}

// The certifier's signatures on a user ID, ignoring revocation packets.
auto CertificationsBy(const GpgUID& uid, const QString& signer_id)
    -> QList<GpgKeySignature> {
  QList<GpgKeySignature> found;
  auto signatures = uid.GetSignatures();
  for (const auto& sig : *signatures) {
    if (sig.GetKeyID() == signer_id && !sig.IsRevoked()) found.push_back(sig);
  }
  return found;
}

auto RevocationsBy(const GpgUID& uid, const QString& signer_id) -> int {
  int count = 0;
  auto signatures = uid.GetSignatures();
  for (const auto& sig : *signatures) {
    if (sig.GetKeyID() == signer_id && sig.IsRevoked()) count++;
  }
  return count;
}

void DeleteCertifyTarget() {
  auto key = ReloadKey(kTargetKeyId);
  if (key != nullptr) KeyManagementOperation::GetInstance().DeleteKey(key);
  GpgKeyRepository::GetInstance().FlushKeyCache();
}

}  // namespace

TEST_F(GpgCoreTest, CoreSignKeyUIDWithExpiryTestA) {
  auto key = ImportCertifyTarget();
  ASSERT_TRUE(key != nullptr);
  const auto signers = CertifierKeys();
  ASSERT_EQ(signers.size(), 1);

  const auto target_uid = key->UIDs()[1].GetUID();
  const auto expires = QDateTime::currentDateTime().addYears(1);

  auto [err, _] = KeyManagementOperation::GetInstance().SignKeySync(
      key, signers, target_uid, expires);
  ASSERT_TRUE(err.Ok());

  key = ReloadKey(kTargetKeyId);
  ASSERT_TRUE(key != nullptr);
  const auto uids = key->UIDs();
  ASSERT_EQ(uids.size(), 4);

  // Only the chosen user ID is certified, by the chosen signer (not gpg's
  // default key).
  for (int i = 0; i < uids.size(); i++) {
    const auto sigs = CertificationsBy(uids[i], kCertifierKeyId);
    if (i != 1) {
      EXPECT_TRUE(sigs.isEmpty()) << "uid " << i;
      continue;
    }
    ASSERT_EQ(sigs.size(), 1);

    // gpgme takes seconds from now; an absolute timestamp there would land
    // decades later.
    const auto delta = std::llabs(sigs.front().GetExpireTime().secsTo(expires));
    EXPECT_LT(delta, 120)
        << sigs.front().GetExpireTime().toString().toStdString();
  }

  DeleteCertifyTarget();
}

TEST_F(GpgCoreTest, CoreSignKeyUIDNoExpiryTestA) {
  auto key = ImportCertifyTarget();
  ASSERT_TRUE(key != nullptr);

  auto [err, _] = KeyManagementOperation::GetInstance().SignKeySync(
      key, CertifierKeys(), key->UIDs()[2].GetUID(), std::nullopt);
  ASSERT_TRUE(err.Ok());

  key = ReloadKey(kTargetKeyId);
  ASSERT_TRUE(key != nullptr);
  const auto sigs = CertificationsBy(key->UIDs()[2], kCertifierKeyId);
  ASSERT_EQ(sigs.size(), 1);
  EXPECT_EQ(sigs.front().GetExpireTime().toSecsSinceEpoch(), 0);

  DeleteCertifyTarget();
}

TEST_F(GpgCoreTest, CoreSignKeyAllUIDsTestA) {
  auto key = ImportCertifyTarget();
  ASSERT_TRUE(key != nullptr);

  // An empty user ID means every user ID, not a search for "".
  auto [err, _] = KeyManagementOperation::GetInstance().SignKeySync(
      key, CertifierKeys(), QString{}, std::nullopt);
  ASSERT_TRUE(err.Ok());

  key = ReloadKey(kTargetKeyId);
  ASSERT_TRUE(key != nullptr);
  for (const auto& uid : key->UIDs()) {
    EXPECT_EQ(CertificationsBy(uid, kCertifierKeyId).size(), 1)
        << uid.GetUID().toStdString();
  }

  DeleteCertifyTarget();
}

// GnuPG refuses to certify an expired key ("Key not changed") while gpgme
// reports success; the refusal is told instead of a success that made
// nothing.
TEST_F(GpgCoreTest, CoreSignKeyRefusesAnExpiredKeyTestA) {
  auto key = ImportCertifyTarget(false);
  ASSERT_TRUE(key != nullptr);
  if (!key->IsExpired()) {
    DeleteCertifyTarget();
    GTEST_SKIP() << "the fixture has not expired yet";
  }

  auto [err, _] = KeyManagementOperation::GetInstance().SignKeySync(
      key, CertifierKeys(), key->UIDs()[1].GetUID(), std::nullopt);
  EXPECT_EQ(err.code, GFErrorCode::kKEY_EXPIRED);

  DeleteCertifyTarget();
}

TEST_F(GpgCoreTest, CoreSignKeyRejectsBadInputTestA) {
  auto key = ImportCertifyTarget();
  ASSERT_TRUE(key != nullptr);
  const auto target_uid = key->UIDs()[1].GetUID();

  // No usable signer must fail, never fall back to gpg's default key.
  auto [no_signer_err, _1] = KeyManagementOperation::GetInstance().SignKeySync(
      key, {}, target_uid, std::nullopt);
  EXPECT_EQ(no_signer_err.code, GFErrorCode::kNO_SECRET_KEY);

  auto [past_err, _2] = KeyManagementOperation::GetInstance().SignKeySync(
      key, CertifierKeys(), target_uid,
      QDateTime::currentDateTime().addDays(-1));
  EXPECT_EQ(past_err.code, GFErrorCode::kINVALID_VALUE);

  key = ReloadKey(kTargetKeyId);
  ASSERT_TRUE(key != nullptr);
  for (const auto& uid : key->UIDs()) {
    auto signatures = uid.GetSignatures();
    for (const auto& sig : *signatures) {
      // Only the key's own self-signatures.
      EXPECT_EQ(sig.GetKeyID(), kTargetKeyId) << uid.GetUID().toStdString();
    }
  }

  DeleteCertifyTarget();
}

TEST_F(GpgCoreTest, CoreRevKeySignatureTestA) {
  auto key = ImportCertifyTarget();
  ASSERT_TRUE(key != nullptr);
  const auto target_uid = key->UIDs()[1].GetUID();

  auto [sign_err, _1] = KeyManagementOperation::GetInstance().SignKeySync(
      key, CertifierKeys(), target_uid, std::nullopt);
  ASSERT_TRUE(sign_err.Ok());

  key = ReloadKey(kTargetKeyId);
  ASSERT_TRUE(key != nullptr);

  // A signer with no key here at all cannot revoke.
  auto [missing_err, _2] =
      KeyManagementOperation::GetInstance().RevKeySignatureSync(
          key, {{"0123456789ABCDEF", target_uid}});
  EXPECT_EQ(missing_err.code, GFErrorCode::kNO_SECRET_KEY);

  // The pair names the user ID on the certified key, not the signer's.
  auto [rev_err, _3] =
      KeyManagementOperation::GetInstance().RevKeySignatureSync(
          key, {{kCertifierKeyId, target_uid}});
  ASSERT_TRUE(rev_err.Ok());

  key = ReloadKey(kTargetKeyId);
  ASSERT_TRUE(key != nullptr);
  EXPECT_EQ(RevocationsBy(key->UIDs()[1], kCertifierKeyId), 1);

  DeleteCertifyTarget();
}

}  // namespace GpgFrontend::Test