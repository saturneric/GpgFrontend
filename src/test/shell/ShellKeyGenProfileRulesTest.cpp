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

#include "shell/KeyGenProfileTestAlgos.h"
#include "shell/rules/KeyGenProfile.h"
#include "shell/rules/KeyGenProfileRules.h"

namespace GpgFrontend::Test {

using namespace KeyGenTestAlgos;
using Shell::CheckKeyGenProfileAction;
using Shell::DescribeKeyGenProfileFacts;
using Shell::DescribeKeyGenProfileRefusal;
using Shell::KeyGenProfileAction;
using Shell::KeyGenProfileRefusal;
using Shell::KeyGenProfileState;

TEST(ShellKeyGenProfileRulesTest, TheDefaultCanBeNeitherDeletedNorHidden) {
  const KeyGenProfileState state{.is_default = true};
  EXPECT_EQ(CheckKeyGenProfileAction(state, KeyGenProfileAction::kDelete),
            KeyGenProfileRefusal::kIsDefault);
  EXPECT_EQ(CheckKeyGenProfileAction(state, KeyGenProfileAction::kToggleHidden),
            KeyGenProfileRefusal::kIsDefault);
  EXPECT_EQ(CheckKeyGenProfileAction(state, KeyGenProfileAction::kMakeDefault),
            KeyGenProfileRefusal::kAlreadyDefault);
  EXPECT_EQ(CheckKeyGenProfileAction(state, KeyGenProfileAction::kEdit),
            KeyGenProfileRefusal::kNone);
}

TEST(ShellKeyGenProfileRulesTest, AnotherProfileCanBeDeletedAndHidden) {
  const KeyGenProfileState state{};
  for (const auto action :
       {KeyGenProfileAction::kEdit, KeyGenProfileAction::kDelete,
        KeyGenProfileAction::kToggleHidden,
        KeyGenProfileAction::kMakeDefault}) {
    EXPECT_EQ(CheckKeyGenProfileAction(state, action),
              KeyGenProfileRefusal::kNone);
  }
}

TEST(ShellKeyGenProfileRulesTest, AHiddenDefaultCanBeShownAgain) {
  // A stored default the user hid is shown again on request; only hiding
  // the default is refused.
  const KeyGenProfileState state{.is_default = true, .hidden = true};
  EXPECT_EQ(CheckKeyGenProfileAction(state, KeyGenProfileAction::kToggleHidden),
            KeyGenProfileRefusal::kNone);
}

TEST(ShellKeyGenProfileRulesTest, OnlyAnOfferedProfileCanBeTheDefault) {
  EXPECT_EQ(CheckKeyGenProfileAction({.hidden = true},
                                     KeyGenProfileAction::kMakeDefault),
            KeyGenProfileRefusal::kNotOffered);
  EXPECT_EQ(CheckKeyGenProfileAction({.available = false},
                                     KeyGenProfileAction::kMakeDefault),
            KeyGenProfileRefusal::kNotOffered);
}

TEST(ShellKeyGenProfileRulesTest, AProfileThatCannotBeMadeCannotBeEdited) {
  const KeyGenProfileState state{.available = false};
  EXPECT_EQ(CheckKeyGenProfileAction(state, KeyGenProfileAction::kEdit),
            KeyGenProfileRefusal::kUnavailable);
  // Everything else still works on it.
  EXPECT_EQ(CheckKeyGenProfileAction(state, KeyGenProfileAction::kDelete),
            KeyGenProfileRefusal::kNone);
  EXPECT_EQ(CheckKeyGenProfileAction(state, KeyGenProfileAction::kToggleHidden),
            KeyGenProfileRefusal::kNone);
}

TEST(ShellKeyGenProfileRulesTest, ATileTakesAnOfferedProfileOfItsKind) {
  const auto check = [](const KeyGenProfileState& state) {
    return CheckKeyGenProfileAction(state, KeyGenProfileAction::kToggleTile);
  };
  EXPECT_EQ(check({.fits_tile = true}), KeyGenProfileRefusal::kNone);
  EXPECT_EQ(check({}), KeyGenProfileRefusal::kTileMismatch);
  EXPECT_EQ(check({.hidden = true, .fits_tile = true}),
            KeyGenProfileRefusal::kTileNotOffered);
  EXPECT_EQ(check({.available = false, .fits_tile = true}),
            KeyGenProfileRefusal::kTileNotOffered);
  // The tile can always be given back, whatever became of its profile.
  EXPECT_EQ(check({.hidden = true, .available = false, .is_tile = true}),
            KeyGenProfileRefusal::kNone);
}

TEST(ShellKeyGenProfileRulesTest, EveryRefusalIsSaidAndAllowingIsNot) {
  EXPECT_TRUE(
      DescribeKeyGenProfileRefusal(KeyGenProfileRefusal::kNone).isEmpty());
  for (const auto refusal :
       {KeyGenProfileRefusal::kIsDefault, KeyGenProfileRefusal::kAlreadyDefault,
        KeyGenProfileRefusal::kNotOffered, KeyGenProfileRefusal::kUnavailable,
        KeyGenProfileRefusal::kTileNotOffered,
        KeyGenProfileRefusal::kTileMismatch}) {
    EXPECT_FALSE(DescribeKeyGenProfileRefusal(refusal).isEmpty());
  }
}

// A stored profile without its primary key's type read as another than the
// built-in it is, and restoring the built-ins added it again as "(2)".
TEST(ShellKeyGenProfileRulesTest, AStoredProfileWithoutItsTypeIsTheBuiltIn) {
  const auto defaults = MakeDefaultKeyGenProfiles();
  auto json = KeyGenProfileToJson(defaults.front());
  auto primary = json.value("primary").toObject();
  primary.remove("type");
  json.insert("primary", primary);

  const auto back = KeyGenProfileFromJson(json);
  ASSERT_TRUE(back.has_value());
  EXPECT_EQ(back->key_algo_type.toLower(),
            defaults.front().key_algo_type.toLower());

  auto current = defaults;
  current[0] = *back;
  EXPECT_EQ(RestoreDefaultKeyGenProfiles(current).size(), current.size());
}

TEST(ShellKeyGenProfileRulesTest, CustomIsReservedInEveryContext) {
  EXPECT_EQ(CheckKeyGenProfileName(u"custom"_s, {}),
            KeyGenProfileNameProblem::kReserved);
}

// The phone's Quick key quietly used another profile when the one named in
// Settings was gone.
TEST(ShellKeyGenProfileRulesTest, AMissingDefaultProfileIsNoticed) {
  ResolvedKeyGenProfile offered;
  offered.profile.name = u"Everyday"_s;
  EXPECT_FALSE(IsDefaultKeyGenProfileMissing({offered}, {}));
  EXPECT_FALSE(IsDefaultKeyGenProfileMissing({offered}, u" everyday "_s));
  EXPECT_TRUE(IsDefaultKeyGenProfileMissing({offered}, u"Gone"_s));
  EXPECT_TRUE(IsDefaultKeyGenProfileMissing({}, u"Gone"_s));
}

TEST(ShellKeyGenProfileRulesTest, AProfileIsDescribedWhateverTheEngine) {
  const auto profiles = MakeDefaultKeyGenProfiles();
  const auto find = [&profiles](const QString& algo, const QString& s_algo) {
    for (const auto& p : profiles) {
      if (p.key_algo == algo && p.s_key_algo == s_algo) return p;
    }
    ADD_FAILURE() << "no profile " << algo.toStdString();
    return KeyGenProfile{};
  };
  const auto modern = find(u"ed25519"_s, u"cv25519"_s);
  const auto rsa = find(u"rsa4096"_s, {});  // no subkey
  const auto hybrid = find(u"ed25519"_s, u"ky768"_s);

  const auto all = DescribeKeyGenProfileFacts(modern, PrimaryAlgos(),
                                              SubkeyAlgos(), AllPairings);
  EXPECT_EQ(all.signing, u"Ed25519"_s);
  EXPECT_EQ(all.encryption, u"X25519"_s);
  EXPECT_EQ(all.algorithms, u"Ed25519 \u00b7 X25519"_s);
  EXPECT_FALSE(all.validity.isEmpty());
  EXPECT_TRUE(all.missing.isEmpty());

  // A primary key that encrypts says so, rather than "None".
  const auto rsa_facts = DescribeKeyGenProfileFacts(rsa, PrimaryAlgos(),
                                                    SubkeyAlgos(), AllPairings);
  EXPECT_TRUE(rsa_facts.encryption.contains(u"RSA-4096"_s))
      << rsa_facts.encryption.toStdString();

  // An engine without hybrids names exactly what it lacks, and still says
  // what the profile is.
  const auto lacking =
      DescribeKeyGenProfileFacts(hybrid, KeyGenerateInfo::kPrimaryKeyAlgos,
                                 KeyGenerateInfo::kSubKeyAlgos, NoPairings);
  EXPECT_EQ(lacking.encryption, u"ML-KEM-768 + X25519"_s);
  EXPECT_EQ(lacking.missing, QStringList{u"ML-KEM-768"_s});

  // Lifetimes that differ are both given.
  auto split = modern;
  split.s_key_validity = u"1y"_s;
  EXPECT_NE(DescribeKeyGenProfileFacts(split, PrimaryAlgos(), SubkeyAlgos(),
                                       AllPairings)
                .validity,
            all.validity);
}

}  // namespace GpgFrontend::Test
