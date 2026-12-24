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

#include "core/function/openpgp/KeyNoteRepository.h"
#include "core/model/GpgKey.h"
#include "core/model/GpgKeyGroup.h"
#include "core/rpgp/RpgpCoreTest.h"
#include "shell/rules/EncryptBlockReason.h"

namespace GpgFrontend::Test {

using Shell::DescribeEncryptBlock;
using Shell::DescribeSignBlock;
using Shell::EncryptBlockNote;
using Shell::EncryptKeyFacts;
using Shell::SignBlockNote;
using Shell::SignKeyFacts;

TEST(ShellKeyBlockReasonTest, AnEmptyKeyGroupEncryptsToNobody) {
  EncryptKeyFacts group;
  group.label = u"Team"_s;
  group.usable = true;
  group.empty_group = true;
  EXPECT_EQ(DescribeEncryptBlock(group),
            u"The key group Team has no keys in it."_s);
  EXPECT_EQ(EncryptBlockNote(group), u"Has no keys"_s);

  group.empty_group = false;
  EXPECT_TRUE(DescribeEncryptBlock(group).isEmpty());
  EXPECT_TRUE(EncryptBlockNote(group).isEmpty());
}

TEST(ShellKeyBlockReasonTest, ADisabledKeySaysSo) {
  EncryptKeyFacts key;
  key.label = u"Ann <ann@example.org>"_s;
  key.disabled = true;
  EXPECT_EQ(DescribeEncryptBlock(key),
            u"The key of Ann <ann@example.org> is disabled."_s);
  EXPECT_EQ(EncryptBlockNote(key), u"Disabled"_s);
}

TEST(ShellKeyBlockReasonTest, TheNoteGivesTheKeysOwnConditionFirst) {
  EncryptKeyFacts key;
  key.revoked = true;
  key.expired = true;
  EXPECT_EQ(EncryptBlockNote(key), u"Revoked"_s);
  key.revoked = false;
  EXPECT_EQ(EncryptBlockNote(key), u"Expired"_s);
  key.expired = false;
  EXPECT_EQ(EncryptBlockNote(key), u"Cannot be encrypted to"_s);
}

TEST(ShellKeyBlockReasonTest, WhatTheRpgpEngineRefusesIsNamed) {
  // rPGP clears every capability of a certificate with a DSA or short RSA
  // primary, and the encryption flag of an ElGamal or Brainpool P-512 subkey.
  EncryptKeyFacts key;
  key.label = u"Old"_s;
  key.rpgp = true;
  Shell::EncryptSubkeyFacts primary;
  primary.algo_id = u"dsa2048"_s;
  primary.key_length = 2048;
  Shell::EncryptSubkeyFacts elgamal;
  elgamal.key_length = 2048;  // no name: the engine has none for ElGamal
  key.subkeys = {primary, elgamal};
  EXPECT_TRUE(DescribeEncryptBlock(key).contains(u"DSA or RSA under 2048"_s))
      << DescribeEncryptBlock(key).toStdString();

  key.subkeys[0].algo_id.clear();
  key.subkeys[0].key_length = 1024;  // RSA 1024, unnamed too
  EXPECT_TRUE(DescribeEncryptBlock(key).contains(u"DSA or RSA under 2048"_s));

  key.subkeys[0].algo_id = u"ed25519"_s;
  key.subkeys[0].key_length = 255;
  key.subkeys[0].other_caps = true;
  EXPECT_TRUE(
      DescribeEncryptBlock(key).contains(u"ElGamal or Brainpool P-512"_s));
  key.subkeys[1].algo_id = u"brainpoolp512r1"_s;
  EXPECT_TRUE(
      DescribeEncryptBlock(key).contains(u"ElGamal or Brainpool P-512"_s));
  // The engine encrypts to Brainpool P-256 and P-384: a subkey on them left
  // without a use was not refused for its curve.
  for (const auto* id : {"brainpoolp256r1", "brainpoolp384r1"}) {
    key.subkeys[1].algo_id = QString::fromLatin1(id);
    EXPECT_FALSE(DescribeEncryptBlock(key).contains(u"Brainpool"_s)) << id;
  }

  // A signing-only subkey is no refused encryption subkey.
  key.subkeys[1].other_caps = true;
  EXPECT_TRUE(DescribeEncryptBlock(key).contains(u"no subkey that can"_s));

  // GnuPG keeps the flags; its keys are never explained this way.
  key.rpgp = false;
  key.subkeys[1].other_caps = false;
  EXPECT_TRUE(DescribeEncryptBlock(key).contains(u"no subkey that can"_s));
}

TEST(ShellKeyBlockReasonTest, OnlyAKeyOfYourOwnSigns) {
  SignKeyFacts key;
  key.label = u"Bob"_s;
  EXPECT_EQ(SignBlockNote(key), u"Not a key of your own"_s);
  EXPECT_TRUE(DescribeSignBlock(key).contains(u"Bob"_s));

  key.secret = true;
  key.expired = true;
  key.expires = QDateTime(QDate(2026, 8, 3), QTime(12, 0), QTimeZone::UTC);
  EXPECT_EQ(SignBlockNote(key), u"Expired"_s);
  EXPECT_EQ(DescribeSignBlock(key), u"The key of Bob expired on 2026-08-03."_s);

  key.expired = false;
  key.usable = true;
  EXPECT_TRUE(SignBlockNote(key).isEmpty());
  EXPECT_TRUE(DescribeSignBlock(key).isEmpty());
}

// An address-only key is named by its address, with no space before it.
TEST(ShellKeyBlockReasonTest, AKeyWithoutANameIsNamedByItsAddress) {
  const GpgKeyGroup group("", "team@example.org", "", {});
  EXPECT_EQ(Shell::CollectEncryptKeyFacts(&group).label, u"team@example.org"_s);

  const GpgKeyGroup named("Team", "team@example.org", "", {});
  EXPECT_EQ(Shell::CollectEncryptKeyFacts(&named).label,
            u"Team <team@example.org>"_s);
}

// The list shows the nickname, so a message about the key has to say it too,
// and whose key it is.
TEST_F(RpgpCoreTest, ShellABlockReasonNamesTheKeyByItsNicknameToo) {
  const auto channel = kRpgpChannelForUnitTest;
  GFKeyMetadata meta;
  meta.fpr = QString(40, u'6');
  meta.key_id = meta.fpr.right(16);
  meta.key_ver = 4;
  meta.is_revoked = true;
  GFUserId uid;
  uid.name = u"Robert Smith"_s;
  uid.email = u"r.smith@example.org"_s;
  meta.user_ids.append(uid);
  GFSubKeyMetadata primary;
  primary.fpr = meta.fpr;
  primary.key_id = meta.key_id;
  meta.subkeys.append(primary);
  const GpgAbstractKeyPtr key = QSharedPointer<GpgKey>::create(meta);

  auto& notes = KeyNoteRepository::GetInstance(channel);
  ASSERT_TRUE(notes.SetNickname(meta.fpr, u"Zebra Bob"_s));
  const auto cleanup = qScopeGuard([&] { notes.RemoveNotes({meta.fpr}); });

  const auto both = u"Zebra Bob (Robert Smith <r.smith@example.org>)"_s;
  EXPECT_TRUE(DescribeEncryptBlock(key, channel).contains(both))
      << DescribeEncryptBlock(key, channel).toStdString();
  EXPECT_TRUE(DescribeSignBlock(Shell::CollectSignKeyFacts(key.get(), channel))
                  .contains(both));
  EXPECT_FALSE(DescribeEncryptBlock(key).contains(u"Zebra"_s));
}

TEST(ShellKeyBlockReasonTest, AKeyGroupNeverSigns) {
  SignKeyFacts group;
  group.label = u"Team"_s;
  group.group = true;
  group.usable = true;
  EXPECT_EQ(SignBlockNote(group), u"Cannot sign"_s);
  EXPECT_FALSE(DescribeSignBlock(group).isEmpty());
}

}  // namespace GpgFrontend::Test
