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
#include "core/model/GpgAbstractKey.h"
#include "ui/dialog/KeysPicker.h"
#include "ui/widgets/KeyCategoryRail.h"

namespace GpgFrontend::Test {

namespace {

using UI::IsCustomCategoryId;
using UI::KeysPickerBuiltinCategories;
using UI::KeysPickerCategoryAccepts;
using UI::OrderIdsBy;

/// A primary key with only the facts a category reads.
class StubKey : public GpgAbstractKey {
 public:
  QString id = u"0123456789ABCDEF"_s;
  bool secret = false;
  bool revoked = false;
  bool expired = false;

  [[nodiscard]] auto ID() const -> QString override { return id; }
  [[nodiscard]] auto Fingerprint() const -> QString override { return id; }
  [[nodiscard]] auto KeyType() const -> GpgAbstractKeyType override {
    return GpgAbstractKeyType::kGPG_KEY;
  }
  [[nodiscard]] auto Name() const -> QString override { return {}; }
  [[nodiscard]] auto Email() const -> QString override { return {}; }
  [[nodiscard]] auto Comment() const -> QString override { return {}; }
  [[nodiscard]] auto IsPrivateKey() const -> bool override { return secret; }
  [[nodiscard]] auto IsHasEncrCap() const -> bool override { return true; }
  [[nodiscard]] auto IsHasSignCap() const -> bool override { return true; }
  [[nodiscard]] auto IsHasCertCap() const -> bool override { return true; }
  [[nodiscard]] auto IsHasAuthCap() const -> bool override { return false; }
  [[nodiscard]] auto IsRevoked() const -> bool override { return revoked; }
  [[nodiscard]] auto IsDisabled() const -> bool override { return false; }
  [[nodiscard]] auto IsExpired() const -> bool override { return expired; }
  [[nodiscard]] auto IsGood() const -> bool override { return true; }
  [[nodiscard]] auto PublicKeyAlgo() const -> QString override { return {}; }
  [[nodiscard]] auto Algo() const -> QString override { return {}; }
  [[nodiscard]] auto CreationTime() const -> QDateTime override { return {}; }
  [[nodiscard]] auto ExpirationTime() const -> QDateTime override { return {}; }
};

auto IdsOf(const QList<UI::KeyCategoryEntry>& entries) -> QStringList {
  QStringList ids;
  for (const auto& e : entries) {
    EXPECT_FALSE(e.name.isEmpty()) << e.id.toStdString();
    ids << e.id;
  }
  return ids;
}

}  // namespace

TEST(KeysPickerCategoryTest, EncryptionOffersTheToolboxKeyCategories) {
  // As the Key ToolBox, without "Key Group": a picker never lists groups.
  EXPECT_EQ(
      IdsOf(KeysPickerBuiltinCategories(false)),
      (QStringList{u"default"_s, u"only_public_key"_s, u"has_private_key"_s}));
}

TEST(KeysPickerCategoryTest, SigningOffersOnlyTheDefault) {
  // Every signer has a private key: the other two would be empty or the same.
  EXPECT_EQ(IdsOf(KeysPickerBuiltinCategories(true)),
            QStringList{u"default"_s});
}

TEST(KeysPickerCategoryTest, DefaultAcceptsEveryKey) {
  StubKey key;
  key.revoked = true;
  EXPECT_TRUE(KeysPickerCategoryAccepts(u"default"_s, &key, {}));
  EXPECT_TRUE(KeysPickerCategoryAccepts({}, &key, {}));
  EXPECT_FALSE(KeysPickerCategoryAccepts(u"default"_s, nullptr, {}));
}

TEST(KeysPickerCategoryTest, BuiltinCategoriesDecideByTheKey) {
  StubKey pub;
  StubKey sec;
  sec.secret = true;

  EXPECT_TRUE(KeysPickerCategoryAccepts(u"only_public_key"_s, &pub, {}));
  EXPECT_FALSE(KeysPickerCategoryAccepts(u"only_public_key"_s, &sec, {}));
  EXPECT_TRUE(KeysPickerCategoryAccepts(u"has_private_key"_s, &sec, {}));
  EXPECT_FALSE(KeysPickerCategoryAccepts(u"has_private_key"_s, &pub, {}));

  // A lapsed key is in neither, as in the Key ToolBox.
  pub.expired = true;
  EXPECT_FALSE(KeysPickerCategoryAccepts(u"only_public_key"_s, &pub, {}));

  // An id that is no category at all holds nothing.
  EXPECT_FALSE(KeysPickerCategoryAccepts(u"no_such_category"_s, &sec, {}));
}

TEST(KeysPickerCategoryTest, CustomCategoryHoldsItsMembers) {
  StubKey filed;
  StubKey other;
  other.id = u"FEDCBA9876543210"_s;
  const QSet<QString> members{filed.id};

  EXPECT_TRUE(KeysPickerCategoryAccepts(u"cat:WORK"_s, &filed, members));
  EXPECT_FALSE(KeysPickerCategoryAccepts(u"cat:WORK"_s, &other, members));
  EXPECT_FALSE(KeysPickerCategoryAccepts(u"cat:WORK"_s, &filed, {}));
}

TEST(KeyCategoryRailTest, CustomIdsAreTheCatPrefixed) {
  EXPECT_TRUE(IsCustomCategoryId(u"cat:0A1B"_s));
  EXPECT_FALSE(IsCustomCategoryId(u"default"_s));
  EXPECT_FALSE(IsCustomCategoryId(u"has_private_key"_s));
}

TEST(KeyCategoryRailTest, OrderFollowsTheSavedOrderThenTheRest) {
  const QStringList present{u"a"_s, u"b"_s, u"c"_s, u"d"_s};
  // Saved ids that are gone are skipped; new ones keep their place at the end.
  EXPECT_EQ(OrderIdsBy(present, {u"c"_s, u"gone"_s, u"a"_s}),
            (QStringList{u"c"_s, u"a"_s, u"b"_s, u"d"_s}));
  EXPECT_EQ(OrderIdsBy(present, {}), present);
  EXPECT_EQ(OrderIdsBy({}, {u"a"_s}), QStringList{});
}

}  // namespace GpgFrontend::Test
