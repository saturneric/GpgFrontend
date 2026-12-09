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

#include <gtest/gtest.h>

#include "RpgpCoreTest.h"
#include "RpgpCoreTestRfc9580.h"
#include "core/function/openpgp/AbstractKeyRepository.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/OpenPGPContext.h"
#include "core/model/GpgKey.h"
#include "core/utils/GpgUtils.h"
#include "core/utils/RustUtils.h"
#include "shell/models/GpgKeyTableModel.h"
#include "shell/present/KeyStatus.h"

namespace GpgFrontend::Test {

TEST_F(RpgpCoreTest, CoreInitTest) {
  auto& ctx = OpenPGPContext::GetInstance(kRpgpChannelForUnitTest);
  ASSERT_TRUE(ctx.Good());
}

TEST_F(RpgpCoreTest, GpgKeyTest) {
  auto key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                 .GetKey("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(key.IsGood());
  ASSERT_TRUE(key.IsPrivateKey());
  ASSERT_TRUE(key.IsHasMasterKey());

  ASSERT_FALSE(key.IsDisabled());
  ASSERT_FALSE(key.IsRevoked());

  ASSERT_TRUE(key.Protocol().isEmpty());

  ASSERT_EQ(key.SubKeys().size(), 5);
  ASSERT_EQ(key.UIDs().size(), 2);

  ASSERT_TRUE(key.IsHasCertCap());
  ASSERT_TRUE(key.IsHasEncrCap());
  ASSERT_TRUE(key.IsHasSignCap());
  ASSERT_TRUE(key.IsHasAuthCap());
  ASSERT_TRUE(key.IsHasActualCertCap());
  ASSERT_TRUE(key.IsHasActualEncrCap());
  ASSERT_TRUE(key.IsHasActualSignCap());
  ASSERT_TRUE(key.IsHasActualAuthCap());

  ASSERT_EQ(key.Name(), "uuuuuu");
  ASSERT_EQ(key.Comment(), "uuuuu");
  ASSERT_EQ(key.Email(), "uuuuu@uuu.uuu");
  ASSERT_EQ(key.ID(), "BDB8BB6BDDFA8497");
  ASSERT_EQ(key.Fingerprint(), "3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_EQ(key.PublicKeyAlgo(), "ED25519");
  ASSERT_EQ(key.Algo(), "ED25519");
  ASSERT_EQ(key.PrimaryKeyLength(), 255);
  ASSERT_EQ(key.CreationTime(), QDateTime::fromSecsSinceEpoch(1782481927));

  ASSERT_EQ(key.OwnerTrust(), "Ultimate");
  ASSERT_FALSE(key.IsExpired());
}

TEST_F(RpgpCoreTest, GpgSubKeyTest) {
  auto key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                 .GetKey("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  auto s_keys = key.SubKeys();
  ASSERT_EQ(s_keys.size(), 5);

  auto& p_key = s_keys.front();

  ASSERT_EQ(p_key.ID(), "BDB8BB6BDDFA8497");
  ASSERT_EQ(p_key.Fingerprint(), "3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_EQ(p_key.PublicKeyAlgo(), "ED25519");
  ASSERT_EQ(p_key.Algo(), "ED25519");
  ASSERT_EQ(p_key.KeyLength(), 255);
  ASSERT_EQ(p_key.CreationTime(), QDateTime::fromSecsSinceEpoch(1782481927));
  ASSERT_FALSE(p_key.IsCardKey());

  auto& s_key = s_keys.back();

  ASSERT_FALSE(s_key.IsRevoked());
  ASSERT_FALSE(s_key.IsDisabled());
  ASSERT_FALSE(s_key.IsCardKey());
  ASSERT_TRUE(s_key.IsPrivateKey());
  ASSERT_FALSE(s_key.IsHasCertCap());
  ASSERT_FALSE(s_key.IsHasAuthCap());
  ASSERT_FALSE(s_key.IsHasSignCap());
  ASSERT_TRUE(s_key.IsHasEncrCap());

  ASSERT_FALSE(s_key.IsExpired());
}

TEST_F(RpgpCoreTest, GpgUIDTest) {
  auto key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                 .GetKey("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  auto uids = key.UIDs();
  ASSERT_EQ(uids.size(), 2);

  auto& uid0 = uids.front();
  ASSERT_EQ(uid0.GetName(), "uuuuuu");
  ASSERT_EQ(uid0.GetComment(), "uuuuu");
  ASSERT_EQ(uid0.GetEmail(), "uuuuu@uuu.uuu");
  // The User ID as the key spells it, without spaces: reassembled from its
  // parts it read "uuuuuu (uuuuu) <uuuuu@uuu.uuu>", which no edit by User ID
  // could find in the key.
  ASSERT_EQ(uid0.GetUID(), "uuuuuu(uuuuu)<uuuuu@uuu.uuu>");
  ASSERT_FALSE(uid0.GetInvalid());
  ASSERT_FALSE(uid0.GetRevoked());

  auto& uid1 = uids.back();
  ASSERT_EQ(uid1.GetName(), "gggggg");
  ASSERT_EQ(uid1.GetComment(), "ggggg");
  ASSERT_EQ(uid1.GetEmail(), "ggggg@ggg.gggggg");
  ASSERT_EQ(uid1.GetUID(), "gggggg(ggggg)<ggggg@ggg.gggggg>");
  ASSERT_FALSE(uid1.GetInvalid());
  ASSERT_FALSE(uid1.GetRevoked());
}

TEST_F(RpgpCoreTest, GpgKeySignatureTest) {
  auto key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                 .GetKey("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  auto uids = key.UIDs();
  ASSERT_EQ(uids.size(), 2);

  auto& uid = uids.front();
  auto signatures = uid.GetSignatures();
  if (signatures->size() > 0) {
    auto& signature = signatures->front();

    ASSERT_EQ(signature.GetName(), "uuuuuu");
    ASSERT_EQ(signature.GetComment(), "uuuuu");
    ASSERT_EQ(signature.GetEmail(), "uuuuu@uuu.uuu");

    ASSERT_FALSE(signature.IsRevoked());
    ASSERT_FALSE(signature.IsInvalid());
    ASSERT_TRUE(signature.GetStatus().Ok());
  }
}

TEST_F(RpgpCoreTest, GpgKeyGetterTest) {
  auto key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                 .GetKeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(key != nullptr);
  auto keys = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest).Fetch();

  EXPECT_GT(keys.size(), 0);
  ASSERT_TRUE(std::find(keys.begin(), keys.end(), key) != keys.end());
}

TEST_F(RpgpCoreTest, GpgPublicKeyTest) {
  auto key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                 .GetKey("3BEDAB48EAAAA195006330414DD9733454846D0C");
  ASSERT_TRUE(key.IsGood());
  ASSERT_FALSE(key.IsPrivateKey());

  ASSERT_EQ(key.Name(), "kkkkkk");
  ASSERT_EQ(key.Comment(), "kkkkkk");
  ASSERT_EQ(key.Email(), "kkkkk@kkk.kk");
  ASSERT_EQ(key.ID(), "4DD9733454846D0C");
  ASSERT_EQ(key.Fingerprint(), "3BEDAB48EAAAA195006330414DD9733454846D0C");
  ASSERT_EQ(key.PublicKeyAlgo(), "NIST P-384");
  ASSERT_EQ(key.PrimaryKeyLength(), 384);

  ASSERT_EQ(key.SubKeys().size(), 2);
  ASSERT_EQ(key.UIDs().size(), 1);
}

TEST_F(RpgpCoreTest, GpgKey3Test) {
  auto key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                 .GetKey("C54DF5E9E6AD3278C77F5438DA6A97C428EC96C8");
  ASSERT_TRUE(key.IsGood());
  ASSERT_FALSE(key.IsPrivateKey());

  ASSERT_EQ(key.Name(), "bbbbbb");
  ASSERT_EQ(key.Comment(), "bbbbbb");
  ASSERT_EQ(key.Email(), "bbbbbb@bbb.bbb");
  ASSERT_EQ(key.ID(), "DA6A97C428EC96C8");
  ASSERT_EQ(key.Fingerprint(), "C54DF5E9E6AD3278C77F5438DA6A97C428EC96C8");
  ASSERT_EQ(key.PublicKeyAlgo(), "ED25519");

  ASSERT_EQ(key.SubKeys().size(), 2);
  ASSERT_EQ(key.UIDs().size(), 1);
}

// The engine parses the key packet on import, so the version comes straight
// out of the key metadata -- nothing is exported or re-parsed.
TEST_F(RpgpCoreTest, GpgKeyVersionComesFromTheKeyMetadata) {
  auto& repo = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest);

  auto key = repo.GetKeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(key != nullptr);

  EXPECT_EQ(key->KeyVersion(), 4);
  EXPECT_EQ(repo.GetKeyVersion(key->Fingerprint()), key->KeyVersion());
  // second call comes from the memo and must agree
  EXPECT_EQ(repo.GetKeyVersion(key->Fingerprint()), 4);
}

// A v6 primary key has a 64-hex (SHA-256) fingerprint, which alone cannot be
// told apart from LibrePGP's v5 -- so this exercises the path that has to
// parse the key rather than measure its fingerprint.
TEST_F(RpgpCoreTest, GpgKeyVersionOfAV6KeyIsSix) {
  ImportAuxKeys({"aux_v6.asc"});

  auto& repo = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest);
  ASSERT_EQ(QString(kAuxV6PrimaryFpr).size(), 64);

  EXPECT_EQ(repo.GetKeyVersion(kAuxV6PrimaryFpr), 6);
}

TEST_F(RpgpCoreTest, GpgKeyVersionOfAnUnknownKeyIsUnknown) {
  auto& repo = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest);

  EXPECT_EQ(repo.GetKeyVersion(""), 0);
  EXPECT_EQ(repo.GetKeyVersion(QString(40, 'A')), 0);
  EXPECT_EQ(repo.GetKeyVersion(QString(64, 'A')), 0);
}

// DetectKeyVersionByRpgp() is what the GnuPG engine falls back to once the
// fingerprint length leaves v5 and v6 ambiguous. GnuPG 2.4 cannot produce a v6
// key, so the parser is exercised directly on a committed v6 certificate.
TEST_F(RpgpCoreTest, DetectKeyVersionByRpgpReadsThePacketVersion) {
  auto [v6_ok, v6_block] =
      ReadFileGFBuffer(QString(":/test/rpgp_aux_keys/aux_v6.asc"));
  ASSERT_TRUE(v6_ok);
  EXPECT_EQ(DetectKeyVersionByRpgp(v6_block), 6);

  auto [v4_ok, v4_block] =
      ReadFileGFBuffer(QString(":/test/rpgp_aux_keys/aux_good.asc"));
  ASSERT_TRUE(v4_ok);
  EXPECT_EQ(DetectKeyVersionByRpgp(v4_block), 4);
}

TEST_F(RpgpCoreTest, DetectKeyVersionByRpgpRejectsNonKeyInput) {
  EXPECT_EQ(DetectKeyVersionByRpgp(GFBuffer()), 0);
  EXPECT_EQ(DetectKeyVersionByRpgp(GFBuffer(QString("not a key at all"))), 0);

  // a truncated armor header is not a parsable key block
  EXPECT_EQ(DetectKeyVersionByRpgp(
                GFBuffer(QString("-----BEGIN PGP PUBLIC KEY BLOCK-----\n"))),
            0);
}

// rPGP keys carry no expiry in the FFI metadata, so ExpirationTime() is the
// epoch. The Expire Date column must render that as "Never", never as a bogus
// 1970 date.
TEST_F(RpgpCoreTest, GpgKeyTableModelExpireColumnRendersNever) {
  auto key = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
                 .GetKeyPtr("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  ASSERT_TRUE(key != nullptr);
  ASSERT_TRUE(IsKeyNeverExpires(key.get()));

  auto model = MakeGpgKeyTableModel(kRpgpChannelForUnitTest);
  ASSERT_TRUE(model != nullptr);

  const auto rows = model->rowCount({});
  int target_row = -1;
  for (int r = 0; r < rows; ++r) {
    if (model
            ->data(model->index(r, GpgKeyTableModel::kKEY_ID_COLUMN, {}),
                   Qt::DisplayRole)
            .toString() == "BDB8BB6BDDFA8497") {
      target_row = r;
      break;
    }
  }
  ASSERT_GE(target_row, 0);

  EXPECT_EQ(model
                ->data(model->index(target_row,
                                    GpgKeyTableModel::kEXPIRE_DATE_COLUMN, {}),
                       Qt::DisplayRole)
                .toString(),
            QObject::tr("Never"));
}

// The column menu hides a column by its flag: every column but the select one
// has a flag of its own, one bit each.
TEST_F(RpgpCoreTest, GpgKeyTableModelColumnsHaveOneFlagEach) {
  auto model = MakeGpgKeyTableModel(kRpgpChannelForUnitTest);
  ASSERT_TRUE(model != nullptr);
  EXPECT_EQ(model->columnCount({}), GpgKeyTableModel::kCOLUMN_COUNT);

  using T = std::underlying_type_t<GpgKeyTableColumn>;
  EXPECT_EQ(GpgKeyTableModel::ColumnFlag(GpgKeyTableModel::kSELECT_COLUMN),
            GpgKeyTableColumn::kNONE);
  EXPECT_EQ(GpgKeyTableModel::ColumnFlag(GpgKeyTableModel::kCOLUMN_COUNT),
            GpgKeyTableColumn::kNONE);

  T seen = 0;
  for (int column = GpgKeyTableModel::kSELECT_COLUMN + 1;
       column < GpgKeyTableModel::kCOLUMN_COUNT; ++column) {
    const auto flag = static_cast<T>(GpgKeyTableModel::ColumnFlag(column));
    EXPECT_TRUE(flag != 0 && (flag & (flag - 1)) == 0) << "column " << column;
    EXPECT_EQ(seen & flag, 0U) << "column " << column;
    seen |= flag;
  }
}

}  // namespace GpgFrontend::Test
