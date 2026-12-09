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

#include "GpgFrontendTest.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/KeyGroupRepository.h"
#include "core/gpg/GpgCoreTest.h"
#include "core/model/GpgKey.h"
#include "core/model/GpgKeyGroup.h"
#include "shell/rules/EncryptBlockReason.h"

namespace GpgFrontend::Test {

namespace {

using Shell::CollectEncryptKeyFacts;
using Shell::DescribeEncryptBlock;
using Shell::EncryptBlockNote;
using Shell::EncryptKeyFacts;
using Shell::EncryptSubkeyFacts;

auto Date(const char* iso) -> QDateTime {
  return QDateTime::fromString(iso, Qt::ISODate);
}

auto EncryptSubkey(bool expired, const char* expires) -> EncryptSubkeyFacts {
  EncryptSubkeyFacts s;
  s.can_encrypt = true;
  s.expired = expired;
  s.expires = Date(expires);
  return s;
}

auto Key() -> EncryptKeyFacts {
  EncryptKeyFacts f;
  f.label = "Alice <alice@example.org>";
  EncryptSubkeyFacts primary;  // sign/certify only
  f.subkeys.push_back(primary);
  return f;
}

}  // namespace

TEST(EncryptBlockReasonTest, UsableKeySaysNothing) {
  auto f = Key();
  f.usable = true;
  EXPECT_TRUE(DescribeEncryptBlock(f).isEmpty());
}

// The reported case: the primary is fine, only the encryption subkey lapsed.
TEST(EncryptBlockReasonTest, ExpiredSubkeyNamesKeyAndDate) {
  auto f = Key();
  f.subkeys.push_back(EncryptSubkey(true, "2026-08-03T12:00:00Z"));

  EXPECT_EQ(DescribeEncryptBlock(f),
            "The encryption subkey of Alice <alice@example.org> expired on "
            "2026-08-03.");
}

// Several lapsed subkeys: the latest is the one the owner would extend.
TEST(EncryptBlockReasonTest, NamesTheMostRecentlyExpiredSubkey) {
  auto f = Key();
  f.subkeys.push_back(EncryptSubkey(true, "2024-01-01T00:00:00Z"));
  f.subkeys.push_back(EncryptSubkey(true, "2026-08-03T00:00:00Z"));
  f.subkeys.push_back(EncryptSubkey(true, "2025-05-05T00:00:00Z"));

  EXPECT_TRUE(DescribeEncryptBlock(f).contains("2026-08-03"));
}

TEST(EncryptBlockReasonTest, ExpiredPrimaryWinsOverSubkeys) {
  auto f = Key();
  f.expired = true;
  f.expires = Date("2023-09-05T04:00:00Z");
  f.subkeys.push_back(EncryptSubkey(true, "2023-09-05T04:00:00Z"));

  EXPECT_EQ(DescribeEncryptBlock(f),
            "The key of Alice <alice@example.org> expired on 2023-09-05.");
}

TEST(EncryptBlockReasonTest, RevokedKeySaysRevoked) {
  auto f = Key();
  f.revoked = true;
  f.expired = true;
  EXPECT_TRUE(DescribeEncryptBlock(f).contains("revoked"));
}

TEST(EncryptBlockReasonTest, NoEncryptionSubkey) {
  EXPECT_TRUE(DescribeEncryptBlock(Key()).contains("no subkey that can"));
}

TEST(EncryptBlockReasonTest, RevokedSubkeyIsNotReportedAsExpired) {
  auto f = Key();
  auto s = EncryptSubkey(true, "2024-01-01T00:00:00Z");
  s.revoked = true;
  f.subkeys.push_back(s);

  const auto text = DescribeEncryptBlock(f);
  EXPECT_TRUE(text.contains("revoked or disabled")) << text.toStdString();
  EXPECT_FALSE(text.contains("2024")) << text.toStdString();
}

// A key group was once always usable here, while the engine refused one
// whose member is gone: the picker offered what could not be encrypted to.
TEST_F(GpgCoreTest, AKeyGroupIsBlockedByAMissingMember) {
  auto& groups = KeyGroupRepository::GetInstance(kGpgChannelForUnitTest);
  auto& keys = GpgKeyRepository::GetInstance(kGpgChannelForUnitTest);
  auto member = keys.GetPubkeyPtr("E87C6A2D8D95C818DE93B3AE6A2764F8298DEB29");
  ASSERT_TRUE(member != nullptr);
  ASSERT_TRUE(member->IsHasEncrCap());

  GpgKeyGroup good("Shell Good Team", {}, {}, {});
  const auto good_id = good.ID();
  groups.AddKeyGroup(good);
  ASSERT_TRUE(groups.AddKey2KeyGroup(good_id, member));

  // The second member is not in the keyring at all.
  GpgKeyGroup broken(
      "Shell Broken Team", {}, {},
      {member->ID(), u"00000000000000000000000000000000DEADBEEF"_s});
  const auto broken_id = broken.ID();
  groups.AddKeyGroup(broken);
  ASSERT_TRUE(groups.KeyGroup(broken_id) != nullptr);

  const auto good_facts = CollectEncryptKeyFacts(groups.KeyGroup(good_id));
  EXPECT_TRUE(good_facts.group);
  EXPECT_TRUE(good_facts.usable);
  EXPECT_TRUE(DescribeEncryptBlock(good_facts).isEmpty());

  const auto broken_facts = CollectEncryptKeyFacts(groups.KeyGroup(broken_id));
  EXPECT_TRUE(broken_facts.group);
  EXPECT_FALSE(broken_facts.usable);
  EXPECT_EQ(DescribeEncryptBlock(broken_facts),
            "The key group Shell Broken Team holds a key that is missing or "
            "cannot be encrypted to.");
  EXPECT_EQ(EncryptBlockNote(broken_facts), "Holds an unusable key");

  groups.Remove(good_id);
  groups.Remove(broken_id);
}

// A group the repository does not know cannot be checked, so it is not
// offered as usable either.
TEST(EncryptBlockReasonTest, ADetachedKeyGroupIsNotUsable) {
  auto group =
      QSharedPointer<GpgKeyGroup>::create("Team", "", "", QStringList{"A"});
  EXPECT_FALSE(CollectEncryptKeyFacts(group).usable);
  EXPECT_FALSE(DescribeEncryptBlock(group).isEmpty());
}

// The fixture key and its encryption subkey both expired on 2023-09-05 at
// 04:00 UTC, which is the 4th west of UTC-4: the reason names the local date.
TEST_F(GpgCoreTest, EncryptBlockReasonForExpiredFixtureKey) {
  auto key = GpgKeyRepository::GetInstance(kGpgFrontendDefaultChannel)
                 .GetKeyPtr("9490795B78F8AFE9F93BD09281704859182661FB");
  ASSERT_TRUE(key != nullptr);
  ASSERT_TRUE(key->IsExpired());

  const auto facts = CollectEncryptKeyFacts(key);
  EXPECT_EQ(facts.label, "GpgFrontendTest <gpgfrontend@gpgfrontend.pub>");
  EXPECT_EQ(facts.subkeys.size(), 2);

  const auto expired_on =
      QDateTime::fromString("2023-09-05T04:00:00Z", Qt::ISODate)
          .toLocalTime()
          .date()
          .toString(Qt::ISODate);
  EXPECT_EQ(DescribeEncryptBlock(key),
            QString("The key of GpgFrontendTest <gpgfrontend@gpgfrontend.pub> "
                    "expired on %1.")
                .arg(expired_on));
}

}  // namespace GpgFrontend::Test
