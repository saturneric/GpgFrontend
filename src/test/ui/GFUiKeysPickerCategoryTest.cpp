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
#include "core/model/GpgKey.h"
#include "core/model/GpgSubKey.h"
#include "ui/dialog/KeysPicker.h"
#include "ui/widgets/KeyCategoryRail.h"

namespace GpgFrontend::Test {

namespace {

using UI::IsCustomCategoryId;
using UI::KeysPickerBuiltinCategories;
using UI::KeysPickerCategoryAccepts;
using UI::MergePickedRecipients;
using UI::OrderIdsBy;
using UI::PickedKeyOwner;
using UI::PickedKeySpec;
using UI::PreferPickedSubkeys;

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

/// A key group: never shown in the picker.
class StubGroup : public StubKey {
 public:
  StubGroup() { id = u"#&GROUP0001"_s; }
  [[nodiscard]] auto KeyType() const -> GpgAbstractKeyType override {
    return GpgAbstractKeyType::kGPG_KEYGROUP;
  }
};

/// A key pair with a sign-only primary and two encryption subkeys. @p marked
/// is the index of the part pinned with the `!` marker, -1 for none.
auto TwoSubkeyKey(QChar fill, int marked = -1) -> GpgKeyPtr {
  GFKeyMetadata meta;
  meta.fpr = QString(40, fill);
  meta.key_id = meta.fpr.right(16);
  meta.key_ver = 4;
  for (int i = 0; i < 3; ++i) {
    GFSubKeyMetadata part;
    part.fpr = i == 0 ? meta.fpr : QString(39, fill) + QString::number(i);
    part.key_id = part.fpr.right(16);
    part.can_sign = i == 0;
    part.can_encrypt = i != 0;
    part.marked = i == marked;
    meta.subkeys.append(part);
  }
  return QSharedPointer<GpgKey>::create(meta);
}

auto FprsOf(const GpgAbstractKeyPtrList& keys) -> QStringList {
  QStringList fprs;
  for (const auto& k : keys) fprs << k->Fingerprint();
  return fprs;
}

/// The part a picked key is pinned to, empty for none.
auto PinnedOf(const GpgAbstractKeyPtr& k) -> QString {
  const auto key = qSharedPointerDynamicCast<GpgKey>(k);
  if (key == nullptr) return {};
  for (const auto& s_key : key->SubKeys()) {
    if (s_key.IsMarked()) return s_key.Fingerprint();
  }
  return {};
}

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

TEST(KeysPickerMergeTest, OtherRecipientsAndGroupsStay) {
  // The file was encrypted to only the picked subset once: the group and
  // the unambiguous key were dropped after the confirm dialog showed them.
  auto group = QSharedPointer<StubGroup>::create();
  auto plain = QSharedPointer<StubKey>::create();
  const auto ambiguous = TwoSubkeyKey(u'A');
  const GpgAbstractKeyPtrList confirmed{plain, ambiguous, group};

  // Nothing changed in the picker: the key ticked as it came.
  const auto same =
      MergePickedRecipients(confirmed, {ambiguous}, {TwoSubkeyKey(u'A', 0)});
  EXPECT_FALSE(same.changed);
  ASSERT_EQ(same.keys.size(), 3);
  EXPECT_EQ(same.keys.at(0), confirmed.at(0));
  // The key itself, unpinned: the engine still picks its subkey.
  EXPECT_EQ(same.keys.at(1), ambiguous);
  EXPECT_EQ(same.keys.at(2), confirmed.at(2));
}

TEST(KeysPickerMergeTest, PinnedSubkeysReplaceTheirKey) {
  auto group = QSharedPointer<StubGroup>::create();
  const auto ambiguous = TwoSubkeyKey(u'A');
  const GpgAbstractKeyPtrList confirmed{ambiguous, group};

  // The second subkey pinned, and the key ticked too: the pin wins, so the
  // key is not encrypted to twice.
  const auto merged = MergePickedRecipients(
      confirmed, {ambiguous}, {TwoSubkeyKey(u'A', 0), TwoSubkeyKey(u'A', 2)});
  EXPECT_FALSE(merged.changed);
  ASSERT_EQ(merged.keys.size(), 2);
  EXPECT_EQ(PinnedOf(merged.keys.at(0)), QString(39, u'A') + u"2"_s);
  EXPECT_EQ(merged.keys.at(1), confirmed.at(1));
}

TEST(KeysPickerMergeTest, UntickedKeyIsLeftOutAndAskedAgain) {
  auto plain = QSharedPointer<StubKey>::create();
  const auto a = TwoSubkeyKey(u'A');
  const auto b = TwoSubkeyKey(u'B');
  const GpgAbstractKeyPtrList confirmed{a, plain, b};

  const auto merged =
      MergePickedRecipients(confirmed, {a, b}, {TwoSubkeyKey(u'B', 1)});
  EXPECT_TRUE(merged.changed);
  EXPECT_EQ(FprsOf(merged.keys),
            (QStringList{plain->Fingerprint(), QString(40, u'B')}));
  EXPECT_EQ(PinnedOf(merged.keys.at(1)), QString(39, u'B') + u"1"_s);

  // Nothing picked at all leaves only those not asked about.
  const auto none = MergePickedRecipients(confirmed, {a, b}, {});
  EXPECT_TRUE(none.changed);
  EXPECT_EQ(FprsOf(none.keys), QStringList{plain->Fingerprint()});
}

TEST(KeysPickerMergeTest, AKeyNotConfirmedIsANewRecipient) {
  const auto a = TwoSubkeyKey(u'A');
  const auto merged = MergePickedRecipients(
      {a}, {a}, {TwoSubkeyKey(u'A', 0), TwoSubkeyKey(u'C', 1)});
  EXPECT_TRUE(merged.changed);
  EXPECT_EQ(FprsOf(merged.keys),
            (QStringList{QString(40, u'A'), QString(40, u'C')}));
}

TEST(KeysPickerSubkeyTest, ASubkeyTickedWithItsKeyIsTheOneUsed) {
  // The key and its second subkey both ticked: only the subkey is used, and
  // it is handed on pinned.
  const auto picked =
      PreferPickedSubkeys({TwoSubkeyKey(u'A', 0), TwoSubkeyKey(u'A', 2)});
  ASSERT_EQ(picked.size(), 1);
  EXPECT_EQ(PinnedOf(picked.front()), QString(39, u'A') + u"2"_s);
  EXPECT_EQ(PickedKeyOwner(picked.front()), QString(40, u'A'));
  EXPECT_EQ(PickedKeySpec(picked.front()), QString(39, u'A') + u"2!"_s);

  // The same the other way round.
  const auto reversed =
      PreferPickedSubkeys({TwoSubkeyKey(u'A', 1), TwoSubkeyKey(u'A', 0)});
  ASSERT_EQ(reversed.size(), 1);
  EXPECT_EQ(PickedKeySpec(reversed.front()), QString(39, u'A') + u"1!"_s);
}

TEST(KeysPickerSubkeyTest, KeysAloneAndGroupsStayInTheOrderPicked) {
  auto group = QSharedPointer<StubGroup>::create();
  const auto picked =
      PreferPickedSubkeys({TwoSubkeyKey(u'A', 0), group, TwoSubkeyKey(u'B', 1),
                           TwoSubkeyKey(u'A', 0), TwoSubkeyKey(u'C')});
  ASSERT_EQ(picked.size(), 4) << "a key ticked twice is used once";
  EXPECT_EQ(PickedKeySpec(picked.at(0)), QString(40, u'A'));
  EXPECT_EQ(picked.at(1), group);
  EXPECT_TRUE(PickedKeyOwner(picked.at(1)).isEmpty());
  EXPECT_TRUE(PickedKeySpec(picked.at(1)).isEmpty());
  EXPECT_EQ(PickedKeySpec(picked.at(2)), QString(39, u'B') + u"1!"_s);
  EXPECT_EQ(PickedKeySpec(picked.at(3)), QString(40, u'C'));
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
