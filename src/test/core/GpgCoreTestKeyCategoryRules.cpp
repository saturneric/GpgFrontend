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

#include <string_view>

#include "GpgFrontendTest.h"
#include "core/function/openpgp/KeyCategoryRepository.h"
#include "core/model/GpgKey.h"
#include "core/utils/GpgUtils.h"
#include "shell/present/KeyStatus.h"
#include "shell/rules/KeyCategoryRules.h"

namespace GpgFrontend::Test {

TEST(KeyCategoryRulesTest, BlankNameIsRejected) {
  EXPECT_EQ(ValidateKeyCategoryName({}, {}), KeyCategoryNameProblem::kEmpty);
  EXPECT_EQ(ValidateKeyCategoryName(u"   "_s, {}),
            KeyCategoryNameProblem::kEmpty);
}

TEST(KeyCategoryRulesTest, OverlongNameIsRejected) {
  const QString at_limit(kMaxKeyCategoryNameLength, 'a');
  EXPECT_EQ(ValidateKeyCategoryName(at_limit, {}),
            KeyCategoryNameProblem::kNone);
  EXPECT_EQ(ValidateKeyCategoryName(at_limit + 'a', {}),
            KeyCategoryNameProblem::kTooLong);
  // Surrounding spaces do not count.
  EXPECT_EQ(ValidateKeyCategoryName(u"  "_s + at_limit + u"  "_s, {}),
            KeyCategoryNameProblem::kNone);
}

TEST(KeyCategoryRulesTest, DuplicateIgnoresCaseAndSpaces) {
  const QStringList taken{u"Work"_s, u"Family"_s};
  EXPECT_EQ(ValidateKeyCategoryName(u" work "_s, taken),
            KeyCategoryNameProblem::kDuplicate);
  EXPECT_EQ(ValidateKeyCategoryName(u"Work 2"_s, taken),
            KeyCategoryNameProblem::kNone);
}

TEST(KeyCategoryRulesTest, ProblemsHaveMessagesExceptEmpty) {
  EXPECT_TRUE(
      DescribeKeyCategoryNameProblem(KeyCategoryNameProblem::kNone).isEmpty());
  // The dialog only disables its button for a blank name; nagging about it
  // would read as a complaint about opening the dialog.
  EXPECT_TRUE(
      DescribeKeyCategoryNameProblem(KeyCategoryNameProblem::kEmpty).isEmpty());
  EXPECT_FALSE(DescribeKeyCategoryNameProblem(KeyCategoryNameProblem::kTooLong)
                   .isEmpty());
  EXPECT_FALSE(
      DescribeKeyCategoryNameProblem(KeyCategoryNameProblem::kDuplicate)
          .isEmpty());
}

TEST(KeyCategoryRulesTest, PresetsAreValidDistinctAndNamed) {
  const auto presets = KeyCategoryPresetColors();
  QSet<QRgb> seen;
  for (const auto& preset : presets) {
    EXPECT_TRUE(preset.color.isValid());
    EXPECT_FALSE(preset.name.isEmpty());
    seen.insert(preset.color.rgb());
  }
  EXPECT_EQ(seen.size(), static_cast<qsizetype>(presets.size()));
}

TEST(KeyCategoryRulesTest, SuggestionSkipsUsedColors) {
  const auto presets = KeyCategoryPresetColors();
  EXPECT_EQ(SuggestKeyCategoryColor({}), presets.at(0).color);
  EXPECT_EQ(SuggestKeyCategoryColor({presets.at(0).color, QColor("#123456")}),
            presets.at(1).color);
}

TEST(KeyCategoryRulesTest, SuggestionAvoidsBuiltinTabColors) {
  // The built-in tabs' defaults (KeyList::resolve_category_color): blue,
  // emerald, violet, cyan, rose, red, orange and three greys.
  const QList<QColor> builtin{QColor("#3B82F6"), QColor("#10B981"),
                              QColor("#8B5CF6"), QColor("#06B6D4"),
                              QColor("#F43F5E"), QColor("#64748B"),
                              QColor("#9CA3AF"), QColor("#EF4444"),
                              QColor("#F97316"), QColor("#71717A")};
  const auto suggested = SuggestKeyCategoryColor(builtin);
  for (const auto& color : builtin) EXPECT_NE(suggested.rgb(), color.rgb());
  // Red and orange are taken; amber is the first preset clear of them all.
  EXPECT_EQ(suggested, QColor("#F59E0B"));
}

TEST(KeyCategoryRulesTest, SuggestionAvoidsNearlyTheSameHue) {
  const auto presets = KeyCategoryPresetColors();
  // A red the user picked that is not exactly the preset still takes it.
  EXPECT_EQ(SuggestKeyCategoryColor({QColor("#EE4545")}), presets.at(1).color);
  // A reddish grey has no hue to collide with.
  EXPECT_EQ(SuggestKeyCategoryColor({QColor("#8B7474")}), presets.at(0).color);
}

TEST(KeyCategoryRulesTest, SuggestionCyclesOnceAllAreUsed) {
  const auto presets = KeyCategoryPresetColors();
  QList<QColor> used;
  for (const auto& preset : presets) used.append(preset.color);
  EXPECT_EQ(SuggestKeyCategoryColor(used), presets.at(0).color);
  used.append(presets.at(0).color);
  EXPECT_EQ(SuggestKeyCategoryColor(used), presets.at(1).color);
}

TEST(KeyCategoryColorTest, FallbackColorIsTheSameOnEveryLaunch) {
  // Pinned values: a hash seeded per process would give other hues in
  // another run, which is the bug this guards against.
  EXPECT_EQ(KeyCategoryFallbackColor(u"cat:0123456789ABCD"_s).hue(), 86);
  EXPECT_EQ(KeyCategoryFallbackColor(u"cat:FEDCBA98765432"_s).hue(), 298);
  EXPECT_EQ(KeyCategoryFallbackColor(u"cat:0123456789ABCD"_s),
            KeyCategoryFallbackColor(u"cat:0123456789ABCD"_s));
}

TEST(KeyCategoryColorTest, FallbackColorKeepsItsTone) {
  const auto color = KeyCategoryFallbackColor(u"cat:FEDCBA98765432"_s);
  EXPECT_EQ(color.saturation(), 160);
  EXPECT_EQ(color.value(), 205);
}

// The built-in tabs keep their semantic colours; anything else falls back.
TEST(KeyCategoryColorTest, BuiltInTabsHaveTheirOwnColours) {
  EXPECT_EQ(KeyCategoryDefaultColor(u"revoked"_s), QColor(0xEF4444));
  EXPECT_EQ(KeyCategoryDefaultColor(u"expiring_soon"_s), QColor(0xF59E0B));
  EXPECT_EQ(KeyCategoryDefaultColor(u"cat:0123456789ABCD"_s),
            KeyCategoryFallbackColor(u"cat:0123456789ABCD"_s));
  // No tab or category is called "mine": it has no colour of its own.
  EXPECT_EQ(KeyCategoryDefaultColor(u"mine"_s),
            KeyCategoryFallbackColor(u"mine"_s));
}

TEST(KeyCategoryRulesTest, OnlyTheBuiltInTabsAreBuiltIn) {
  for (const auto* id :
       {"default", "all", "key_group", "only_public_key", "has_private_key",
        "expiring_soon", "no_primary_key", "revoked", "expired", "disabled"}) {
    EXPECT_TRUE(IsBuiltinKeyCategory(QString::fromLatin1(id))) << id;
  }
  EXPECT_FALSE(IsBuiltinKeyCategory(u"cat:0123456789ABCD"_s));
  EXPECT_FALSE(IsBuiltinKeyCategory({}));
  // Without a key there is nothing to decide.
  EXPECT_FALSE(MatchesBuiltinKeyCategory(u"revoked"_s, nullptr).has_value());
}

// The main window's "Default" tab had a matcher of its own beside the shared
// ones: the keys still in use, none revoked, disabled or expired.
TEST(KeyCategoryRulesTest, TheDefaultTabHoldsWhatIsStillInUse) {
  GFKeyMetadata meta;
  meta.fpr = QString(40, u'D');
  meta.key_id = meta.fpr.right(16);
  const auto in_default = [&meta]() {
    const auto key = QSharedPointer<GpgKey>::create(meta);
    return MatchesBuiltinKeyCategory(u"default"_s, key.get());
  };

  EXPECT_EQ(in_default(), std::optional<bool>(true));
  meta.is_revoked = true;
  EXPECT_EQ(in_default(), std::optional<bool>(false));
  meta.is_revoked = false;
  meta.is_disabled = true;
  EXPECT_EQ(in_default(), std::optional<bool>(false));
}

// The phone names the key group category at compile time (kKeyGroupCategory).
static_assert(std::string_view(BuiltinKeyCategoryIdOf(
                  BuiltinKeyCategory::kKeyGroup)) == "key_group");

// One table holds the built-in categories: every id reads back as its
// category, has its own colour, and a key is matched alike by id and by name.
TEST(KeyCategoryRulesTest, EveryBuiltInCategoryIsInTheOneTable) {
  GFKeyMetadata meta;
  meta.fpr = QString(40, u'E');
  meta.key_id = meta.fpr.right(16);
  meta.is_expired = true;
  const auto key = QSharedPointer<GpgKey>::create(meta);

  QSet<QString> ids;
  for (const auto& info : kBuiltinKeyCategories) {
    const auto id = QString::fromLatin1(info.id);
    EXPECT_FALSE(id.isEmpty());
    EXPECT_FALSE(ids.contains(id)) << info.id;
    ids.insert(id);

    EXPECT_EQ(BuiltinKeyCategoryId(info.category), id);
    EXPECT_EQ(BuiltinKeyCategoryOf(id), std::optional(info.category));
    EXPECT_TRUE(IsBuiltinKeyCategory(id)) << info.id;
    EXPECT_FALSE(IsCustomCategoryId(id)) << info.id;
    EXPECT_EQ(KeyCategoryDefaultColor(id), QColor(info.color)) << info.id;
    EXPECT_EQ(
        MatchesBuiltinKeyCategory(id, key.get()),
        std::optional(MatchesBuiltinKeyCategory(info.category, key.get())))
        << info.id;
  }
  EXPECT_EQ(ids.size(), static_cast<qsizetype>(kBuiltinKeyCategories.size()));
  EXPECT_FALSE(BuiltinKeyCategoryOf(u"mine"_s).has_value());
  EXPECT_FALSE(MatchesBuiltinKeyCategory(BuiltinKeyCategory::kAll, nullptr));

  // An expired key is in "all" and "expired", and out of the working set.
  EXPECT_TRUE(MatchesBuiltinKeyCategory(BuiltinKeyCategory::kAll, key.get()));
  EXPECT_TRUE(
      MatchesBuiltinKeyCategory(BuiltinKeyCategory::kExpired, key.get()));
  EXPECT_FALSE(
      MatchesBuiltinKeyCategory(BuiltinKeyCategory::kDefault, key.get()));
}

TEST(KeyCategoryRulesTest, CustomIdsAreTheCatPrefixed) {
  EXPECT_TRUE(IsCustomCategoryId(kCustomKeyCategoryIdPrefix + u"0A1B"_s));
  EXPECT_TRUE(IsCustomCategoryId(u"cat:0A1B"_s));
  EXPECT_FALSE(IsCustomCategoryId(u"default"_s));
  EXPECT_FALSE(IsCustomCategoryId(u"has_private_key"_s));
}

TEST(KeyCategoryRulesTest, OrderFollowsTheSavedOrderThenTheRest) {
  const QStringList present{u"a"_s, u"b"_s, u"c"_s, u"d"_s};
  // Saved ids that are gone are skipped; new ones keep their place at the end.
  EXPECT_EQ(OrderIdsBy(present, {u"c"_s, u"gone"_s, u"a"_s}),
            (QStringList{u"c"_s, u"a"_s, u"b"_s, u"d"_s}));
  EXPECT_EQ(OrderIdsBy(present, {}), present);
  EXPECT_EQ(OrderIdsBy({}, {u"a"_s}), QStringList{});
}

}  // namespace GpgFrontend::Test
