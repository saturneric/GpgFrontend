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
#include "core/model/SettingsObject.h"
#include "shell/KeyGenProfileTestAlgos.h"
#include "shell/KeyGenSettingsStore.h"
#include "shell/rules/KeyGenProfile.h"

namespace GpgFrontend::Test {

namespace {

using namespace KeyGenTestAlgos;

auto Now() -> QDateTime {
  return QDateTime(QDate(2026, 1, 15), QTime(12, 0), QTimeZone::UTC);
}

}  // namespace
TEST(KeyGenProfileTest, EveryDefaultSurvivesItsStoredForm) {
  for (const auto& p : MakeDefaultKeyGenProfiles()) {
    const auto back = KeyGenProfileFromJson(KeyGenProfileToJson(p));
    ASSERT_TRUE(back.has_value()) << p.name.toStdString();
    EXPECT_EQ(*back, p) << p.name.toStdString();
  }
}

TEST(KeyGenProfileTest, EveryDefaultNameIsAValidName) {
  // Editing a built-in profile must not be refused for the name it came with,
  // nor a copy of it for the " (2)" it gets.
  const auto defaults = MakeDefaultKeyGenProfiles();
  for (qsizetype i = 0; i < defaults.size(); ++i) {
    EXPECT_EQ(CheckKeyGenProfileName(defaults.at(i).name, defaults,
                                         static_cast<int>(i)),
              KeyGenProfileNameProblem::kNone)
        << defaults.at(i).name.toStdString();
    EXPECT_LE(defaults.at(i).name.size() + 4, kKeyGenProfileNameMaxLen);
  }
}

TEST(KeyGenProfileTest, EveryDefaultHasADescription) {
  for (const auto& p : MakeDefaultKeyGenProfiles()) {
    EXPECT_FALSE(p.description.isEmpty()) << p.name.toStdString();
    EXPECT_LE(p.description.size(), kKeyGenProfileDescriptionMaxLen);
  }
}

TEST(KeyGenProfileTest, AProfileTheOldDialogCachedStillReads) {
  // Written by the tabbed dialog: no description, no subkey validity echo,
  // a hybrid's type left out.
  const auto json = QJsonDocument::fromJson(R"({
      "name": "Mine", "hidden": false,
      "primary": {"algo": "ED25519", "type": "EdDSA", "validity": "1y"},
      "subkey": {"algo": "ky768", "type": "HYBRID-KEM", "validity": "6m",
                 "sub_algo": "cv25519"}})")
                        .object();
  const auto p = KeyGenProfileFromJson(json);
  ASSERT_TRUE(p.has_value());
  EXPECT_EQ(p->name, u"Mine"_s);
  EXPECT_TRUE(p->description.isEmpty());
  EXPECT_EQ(p->key_algo, u"ed25519"_s);  // ids are compared lower-case
  EXPECT_EQ(p->key_validity, u"1y"_s);
  ASSERT_TRUE(p->has_s_key);
  EXPECT_EQ(p->s_key_validity, u"6m"_s);
  EXPECT_EQ(p->s_key_sub_algo, u"cv25519"_s);
  EXPECT_FALSE(p->s_key_sub_algo_type.isEmpty());  // looked up from the id
}

TEST(KeyGenProfileTest, AMissingTypeIsAskedOfTheGivenLookup) {
  // The lookup is asked only for the ids stored without a type, and is told
  // which of them is the primary key's.
  const auto json = QJsonDocument::fromJson(R"({
      "name": "Mine",
      "primary": {"algo": "mldsa65", "sub_algo": "ed25519",
                  "sub_algo_type": "EdDSA"},
      "subkey": {"algo": "ky768", "sub_algo": "cv25519"}})")
                        .object();
  QStringList asked;
  const auto type_of = [&asked](const QString& id, bool primary) -> QString {
    asked << (primary ? u"primary:"_s : u"sub:"_s) + id;
    return id == u"nothing"_s ? QString{} : u"TYPE-"_s + id;
  };

  const auto p = KeyGenProfileFromJson(json, type_of);
  ASSERT_TRUE(p.has_value());
  EXPECT_EQ(asked, (QStringList{u"primary:mldsa65"_s, u"sub:ky768"_s,
                                u"sub:cv25519"_s}));
  EXPECT_EQ(p->key_algo_type, u"TYPE-mldsa65"_s);
  EXPECT_EQ(p->key_sub_algo_type, u"EdDSA"_s);
  EXPECT_EQ(p->s_key_algo_type, u"TYPE-ky768"_s);
  EXPECT_EQ(p->s_key_sub_algo_type, u"TYPE-cv25519"_s);

  // An id the lookup does not know keeps an empty type, and the list reader
  // passes the lookup on.
  const QJsonArray array{QJsonObject{
      {"name", "Unknown"}, {"primary", QJsonObject{{"algo", "nothing"}}}}};
  const auto list = KeyGenProfilesFromJson(array, type_of);
  ASSERT_EQ(list.size(), 1);
  EXPECT_TRUE(list.front().key_algo_type.isEmpty());
}

TEST(KeyGenProfileTest, WhatIsNotAProfileIsSkipped) {
  QJsonArray array{
      QJsonObject{}, QJsonObject{{"name", "No primary"}},
      KeyGenProfileToJson(MakeDefaultKeyGenProfiles().front())};
  EXPECT_EQ(KeyGenProfilesFromJson(array).size(), 1);
}

TEST(KeyGenProfileTest, TheFingerprintIsWhatAProfileMakes) {
  const auto base = MakeDefaultKeyGenProfiles().front();
  const auto fpr = KeyGenProfileFingerprint(base);

  // Renamed, reworded, hidden or spelled in another case: the same keys.
  auto same = base;
  same.name = u"Mine"_s;
  same.description = u"for work"_s;
  same.hidden = true;
  same.key_algo = base.key_algo.toUpper();
  EXPECT_EQ(KeyGenProfileFingerprint(same), fpr);

  // Another validity or another subkey: other keys.
  auto longer = base;
  longer.key_validity = u"5y"_s;
  EXPECT_NE(KeyGenProfileFingerprint(longer), fpr);
  auto no_subkey = base;
  no_subkey.has_s_key = false;
  EXPECT_NE(KeyGenProfileFingerprint(no_subkey), fpr);

  // Every built-in makes something of its own.
  QSet<QString> seen;
  for (const auto& p : MakeDefaultKeyGenProfiles()) {
    EXPECT_FALSE(seen.contains(KeyGenProfileFingerprint(p)))
        << p.name.toStdString();
    seen.insert(KeyGenProfileFingerprint(p));
  }
}

TEST(KeyGenProfileTest, RestoringAddsOnlyWhatIsMissing) {
  const auto defaults = MakeDefaultKeyGenProfiles();

  // Nothing missing: nothing added, nothing changed.
  EXPECT_EQ(RestoreDefaultKeyGenProfiles(defaults), defaults);

  // A renamed built-in and one of the user's own stay as they are; the one
  // deleted comes back, once.
  auto current = defaults;
  current[0].name = u"Everyday"_s;
  const auto deleted = current.takeAt(1);
  KeyGenProfile own;
  own.name = u"Own"_s;
  own.key_algo = u"rsa3072"_s;
  own.key_algo_type = u"RSA"_s;
  own.key_validity = u"1y"_s;
  current.append(own);

  const auto restored = RestoreDefaultKeyGenProfiles(current);
  ASSERT_EQ(restored.size(), current.size() + 1);
  EXPECT_EQ(restored.mid(0, current.size()), current);
  EXPECT_EQ(restored.last(), deleted);

  // A built-in whose name was taken by something else comes back renamed.
  auto taken = defaults;
  const auto gone = taken.takeAt(1);
  taken[0].name = gone.name;
  const auto back = RestoreDefaultKeyGenProfiles(taken);
  ASSERT_EQ(back.size(), taken.size() + 1);
  EXPECT_EQ(KeyGenProfileFingerprint(back.last()),
            KeyGenProfileFingerprint(gone));
  EXPECT_NE(back.last().name, gone.name);
}

TEST(KeyGenProfileTest, ValidityStringsMeanWhatTheySay) {
  const auto now = Now();
  EXPECT_EQ(ParseKeyGenValidity(u"2y"_s, now), now.addYears(2));
  EXPECT_EQ(ParseKeyGenValidity(u"6m"_s, now), now.addMonths(6));
  EXPECT_EQ(ParseKeyGenValidity(u"90d"_s, now), now.addDays(90));
  EXPECT_EQ(ParseKeyGenValidity(u"3600t"_s, now), now.addSecs(3600));
  // Nonsense is the two-year default rather than an expired key.
  EXPECT_EQ(ParseKeyGenValidity(u"soon"_s, now), now.addYears(2));
  EXPECT_EQ(ParseKeyGenValidity(u"-3y"_s, now), now.addYears(2));
  EXPECT_TRUE(IsNeverExpiringValidity(u"forever"_s));
  EXPECT_TRUE(IsNeverExpiringValidity(u"none"_s));
  EXPECT_FALSE(IsNeverExpiringValidity(u"10y"_s));
}

TEST(KeyGenProfileTest, AnExpiryIsDescribedByThePresetItMatches) {
  const auto now = Now();
  for (const auto& preset : KeyGenValidityPresets()) {
    const auto never = IsNeverExpiringValidity(preset);
    EXPECT_EQ(
        KeyGenValidityFor(never, ParseKeyGenValidity(preset, now), now),
        preset)
        << preset.toStdString();
  }
  // Anything else is counted in whole days.
  EXPECT_EQ(KeyGenValidityFor(false, now.addDays(45), now), u"45d"_s);
}

TEST(KeyGenProfileTest, ValidityHasAName) {
  for (const auto& preset : KeyGenValidityPresets()) {
    EXPECT_FALSE(KeyGenValidityDisplayName(preset).isEmpty());
  }
  EXPECT_FALSE(KeyGenValidityDisplayName(u"45d"_s).isEmpty());
}

TEST(KeyGenProfileTest, NamesAreCheckedAgainstTheOthers) {
  const auto profiles = MakeDefaultKeyGenProfiles();
  using P = KeyGenProfileNameProblem;
  EXPECT_EQ(CheckKeyGenProfileName(u"  "_s, profiles), P::kEmpty);
  EXPECT_EQ(CheckKeyGenProfileName(
                QString(kKeyGenProfileNameMaxLen + 1, u'x'), profiles),
            P::kTooLong);
  EXPECT_EQ(CheckKeyGenProfileName(u"custom"_s, profiles), P::kReserved);
  EXPECT_EQ(
      CheckKeyGenProfileName(profiles.front().name.toUpper(), profiles),
      P::kTaken);
  // Renaming a profile to its own name is not taking somebody else's.
  EXPECT_EQ(CheckKeyGenProfileName(profiles.front().name, profiles, 0),
            P::kNone);
  EXPECT_EQ(CheckKeyGenProfileName(u"Mine"_s, profiles), P::kNone);
  EXPECT_FALSE(DescribeKeyGenProfileNameProblem(P::kTaken).isEmpty());
  EXPECT_TRUE(DescribeKeyGenProfileNameProblem(P::kNone).isEmpty());
}

TEST(KeyGenProfileTest, WhatTheEngineCannotMakeIsNotOffered) {
  const auto profiles = MakeDefaultKeyGenProfiles();

  const auto all = ResolveKeyGenProfiles(profiles, PrimaryAlgos(),
                                             SubkeyAlgos(), AllPairings);
  // Everything but the hidden DSA and 256-bit curve profiles.
  EXPECT_EQ(all.size(), profiles.size() - 3);
  for (const auto& r : all) EXPECT_FALSE(r.profile.hidden);

  // Without hybrids, none of the post-quantum profiles can be made.
  const auto classical =
      ResolveKeyGenProfiles(profiles, KeyGenerateInfo::kPrimaryKeyAlgos,
                                KeyGenerateInfo::kSubKeyAlgos, NoPairings);
  for (const auto& r : classical) {
    EXPECT_FALSE(r.post_quantum) << r.profile.name.toStdString();
  }
  EXPECT_LT(classical.size(), all.size());
}

TEST(KeyGenProfileTest, AHybridComesWithBothHalves) {
  const auto offered =
      ResolveKeyGenProfiles(MakeDefaultKeyGenProfiles(), PrimaryAlgos(),
                                SubkeyAlgos(), AllPairings);
  bool saw_hybrid = false;
  for (const auto& r : offered) {
    if (!r.post_quantum) continue;
    saw_hybrid = true;
    EXPECT_NE(r.subkey_sub, KeyGenerateInfo::kNoneAlgo)
        << r.profile.name.toStdString();
  }
  EXPECT_TRUE(saw_hybrid);
}

TEST(KeyGenProfileTest, TheDefaultIsTheNamedOneThenNistP384) {
  const auto offered =
      ResolveKeyGenProfiles(MakeDefaultKeyGenProfiles(), PrimaryAlgos(),
                                SubkeyAlgos(), AllPairings);
  // Not Ed448: GnuPG and RFC 9580 programs cannot read each other's.
  const auto ed = PickDefaultKeyGenProfile(offered, {});
  ASSERT_GE(ed, 0);
  EXPECT_EQ(offered.at(ed).primary.Id(), u"nistp384"_s);
  EXPECT_FALSE(offered.at(ed).post_quantum);

  const auto rsa =
      PickDefaultKeyGenProfile(offered, u"rsa-4096 (high compatibility)"_s);
  ASSERT_GE(rsa, 0);
  EXPECT_EQ(offered.at(rsa).primary.Id(), u"rsa4096"_s);

  // A name nobody has falls back rather than leaving nothing chosen.
  EXPECT_EQ(PickDefaultKeyGenProfile(offered, u"Gone"_s), ed);
  EXPECT_EQ(PickDefaultKeyGenProfile({}, {}), -1);
}

TEST(KeyGenProfileTest, WithoutNistP384TheDefaultIsEd448) {
  // Never a 256-bit curve, whatever the engine lacks.
  auto primary = PrimaryAlgos();
  primary.removeIf([](const KeyAlgo& a) { return a.Id() == u"nistp384"_s; });
  const auto offered = ResolveKeyGenProfiles(
      MakeDefaultKeyGenProfiles(), primary, SubkeyAlgos(), AllPairings);
  const auto pick = PickDefaultKeyGenProfile(offered, {});
  ASSERT_GE(pick, 0);
  EXPECT_EQ(offered.at(pick).primary.Id(), u"ed448"_s);
  EXPECT_FALSE(offered.at(pick).post_quantum);
}

TEST(KeyGenProfileTest, TheBuiltInNamedCurvesAreAbove256Bits) {
  QSet<QString> curves;
  for (const auto& p : MakeDefaultKeyGenProfiles()) {
    EXPECT_NE(p.key_algo, u"brainpoolp256r1"_s) << p.name.toStdString();
    EXPECT_NE(p.key_algo, u"nistp256"_s) << p.name.toStdString();
    // The same curve encrypts as signs.
    if (p.key_algo.startsWith(u"nistp"_s) ||
        p.key_algo.startsWith(u"brainpoolp"_s)) {
      EXPECT_EQ(p.s_key_algo, p.key_algo) << p.name.toStdString();
      EXPECT_FALSE(p.hidden) << p.name.toStdString();
      curves.insert(p.key_algo);
    }
  }
  EXPECT_EQ(curves,
            (QSet<QString>{u"nistp384"_s, u"nistp521"_s, u"brainpoolp384r1"_s,
                           u"brainpoolp512r1"_s}));
}

TEST(KeyGenProfileTest, OnlyCurvesOf256BitsAreMarked) {
  const QSet<QString> curve256{u"ed25519"_s, u"cv25519"_s, u"nistp256"_s,
                               u"brainpoolp256r1"_s, u"secp256k1"_s};
  for (const auto& algo : PrimaryAlgos() + SubkeyAlgos()) {
    EXPECT_EQ(algo.IsCurve256(), curve256.contains(algo.Id()))
        << algo.Id().toStdString() << " " << algo.Type().toStdString();
    // Every one of them is a curve; a hybrid never is one on its own.
    if (algo.IsCurve256()) {
      EXPECT_TRUE(algo.IsEcc()) << algo.Id().toStdString();
      EXPECT_FALSE(algo.IsPostQuantum()) << algo.Id().toStdString();
    }
  }
  for (const auto& id : curve256) {
    EXPECT_TRUE(KeyGenerateInfo::SearchKeyAlgoByAlgoId(id).has_value())
        << id.toStdString();
  }
}

TEST(KeyGenProfileTest, A256BitCurveIsWarnedAboutAndNothingElse) {
  for (const auto& algo : PrimaryAlgos() + SubkeyAlgos()) {
    EXPECT_EQ(KeyAlgoNeedsCurveWarning(algo), algo.IsCurve256())
        << algo.Id().toStdString();
  }
  // A hybrid's X25519 or Ed25519 half is protected by the post-quantum one.
  for (const auto& id : {u"ky768"_s, u"mldsa65"_s}) {
    const auto hybrid = KeyGenerateInfo::SearchKeyAlgoByAlgoId(id);
    ASSERT_TRUE(hybrid.has_value()) << id.toStdString();
    EXPECT_FALSE(KeyAlgoNeedsCurveWarning(*hybrid)) << id.toStdString();
  }
  EXPECT_FALSE(KeyAlgoNeedsCurveWarning(KeyGenerateInfo::kNoneAlgo));
  EXPECT_FALSE(Curve256Warning().isEmpty());
}

TEST(KeyGenProfileTest, ProfilesOn256BitCurvesAreWarnedAboutAndHidden) {
  // Shown again by the user, a built-in on a 256-bit curve is warned about.
  auto profiles = MakeDefaultKeyGenProfiles();
  QStringList hidden;
  for (auto& p : profiles) {
    if (p.hidden && p.key_algo != u"dsa2048"_s) {
      hidden << p.key_algo + u'/' + p.s_key_algo;
    }
    p.hidden = false;
  }
  const auto offered = ResolveKeyGenProfiles(profiles, PrimaryAlgos(),
                                             SubkeyAlgos(), AllPairings);
  ASSERT_FALSE(offered.isEmpty());
  QStringList warned;
  for (const auto& r : offered) {
    const auto warning = KeyGenProfileCurveWarning(r);
    EXPECT_TRUE(warning.isEmpty() || warning == Curve256Warning());
    if (!warning.isEmpty()) warned << r.primary.Id() + u'/' + r.subkey.Id();
  }
  // Ed25519 signs in both, whatever encrypts; they are exactly the hidden
  // ones, so nothing offered from the start is warned about.
  warned.sort();
  hidden.sort();
  EXPECT_EQ(warned, (QStringList{u"ed25519/cv25519"_s, u"ed25519/ky768"_s}));
  EXPECT_EQ(hidden, warned);
}

TEST(KeyGenProfileTest, AKeyOrItsSubkeyOnA256BitCurveIsWarnedAbout) {
  KeyGenerateInfo key;
  key.SetAlgo(Find(u"ed448"_s, u"EdDSA"_s, PrimaryAlgos()));
  EXPECT_TRUE(KeyGenCurveWarning(key, nullptr).isEmpty());

  auto subkey = QSharedPointer<KeyGenerateInfo>::create(true);
  subkey->SetAlgo(Find(u"x448"_s, u"ECDH"_s, SubkeyAlgos()));
  EXPECT_TRUE(KeyGenCurveWarning(key, subkey).isEmpty());

  subkey->SetAlgo(Find(u"nistp256"_s, u"ECDH"_s, SubkeyAlgos()));
  EXPECT_EQ(KeyGenCurveWarning(key, subkey), Curve256Warning());

  subkey->SetAlgo(Find(u"kyber1024"_s, u"HYBRID-KEM"_s, SubkeyAlgos()));
  EXPECT_TRUE(KeyGenCurveWarning(key, subkey).isEmpty());

  key.SetAlgo(Find(u"ed25519"_s, u"EdDSA"_s, PrimaryAlgos()));
  EXPECT_EQ(KeyGenCurveWarning(key, subkey), Curve256Warning());
  EXPECT_EQ(KeyGenCurveWarning(key, nullptr), Curve256Warning());
}

TEST(KeyGenProfileTest, ApplyingAProfileSetsUpBothKeys) {
  auto profile = MakeDefaultKeyGenProfiles().front();
  profile.key_validity = u"1y"_s;
  profile.s_key_validity = u"forever"_s;
  const auto r = ResolveKeyGenProfile(profile, PrimaryAlgos(),
                                          SubkeyAlgos(), AllPairings);
  ASSERT_TRUE(r.has_value());

  KeyGenerateInfo key;
  key.SetNonPassPhrase(true);
  QSharedPointer<KeyGenerateInfo> subkey;
  ApplyKeyGenProfile(*r, Now(), key, subkey);

  EXPECT_EQ(key.GetAlgo().Id(), u"nistp384"_s);
  EXPECT_FALSE(key.IsNonExpired());
  EXPECT_EQ(key.GetExpireTime(), Now().addYears(1));
  ASSERT_NE(subkey, nullptr);
  EXPECT_EQ(subkey->GetAlgo().Id(), u"nistp384"_s);
  EXPECT_TRUE(subkey->IsNonExpired());
  EXPECT_TRUE(subkey->IsNoPassPhrase());  // one choice for both keys

  // A profile without a subkey takes one away.
  const auto defaults = MakeDefaultKeyGenProfiles();
  const auto rsa4096 = std::find_if(
      defaults.cbegin(), defaults.cend(),
      [](const KeyGenProfile& p) { return p.key_algo == u"rsa4096"_s; });
  ASSERT_NE(rsa4096, defaults.cend());
  const auto rsa = ResolveKeyGenProfile(*rsa4096, PrimaryAlgos(), SubkeyAlgos(),
                                        AllPairings);
  ASSERT_TRUE(rsa.has_value());
  ApplyKeyGenProfile(*rsa, Now(), key, subkey);
  EXPECT_EQ(subkey, nullptr);
}

TEST(KeyGenProfileTest, SavingWhatWasAppliedGivesTheSameProfile) {
  for (const auto& r :
       ResolveKeyGenProfiles(MakeDefaultKeyGenProfiles(),
                                 PrimaryAlgos(), SubkeyAlgos(), AllPairings)) {
    KeyGenerateInfo key;
    QSharedPointer<KeyGenerateInfo> subkey;
    ApplyKeyGenProfile(r, Now(), key, subkey);

    auto saved = KeyGenProfileFromInfo(key, subkey, Now());
    saved.name = r.profile.name;
    saved.description = r.profile.description;
    auto expected = r.profile;
    // The pairing a hybrid was given is written down, whether or not the
    // profile named it.
    expected.key_sub_algo = saved.key_sub_algo;
    expected.key_sub_algo_type = saved.key_sub_algo_type;
    EXPECT_EQ(saved, expected) << r.profile.name.toStdString();
  }
}

TEST(KeyGenProfileTest, AChosenKeyVersionIsKeptByTheProfile) {
  // A v6 key of classic algorithms: the version is a choice, written down.
  auto profile = MakeDefaultKeyGenProfiles().front();
  profile.key_version = 6;
  const auto back = KeyGenProfileFromJson(KeyGenProfileToJson(profile));
  ASSERT_TRUE(back.has_value());
  EXPECT_EQ(back->key_version, 6);

  const auto r =
      ResolveKeyGenProfile(profile, PrimaryAlgos(), SubkeyAlgos(), AllPairings);
  ASSERT_TRUE(r.has_value());
  KeyGenerateInfo key;
  QSharedPointer<KeyGenerateInfo> subkey;
  ApplyKeyGenProfile(*r, Now(), key, subkey);
  EXPECT_EQ(key.GetKeyVersion(), 6);
  EXPECT_EQ(KeyGenProfileFromInfo(key, subkey, Now()).key_version, 6);

  // The engine's default is no choice, and is not written down.
  profile.key_version = 0;
  EXPECT_FALSE(KeyGenProfileToJson(profile).contains("key_version"));
  const auto plain =
      ResolveKeyGenProfile(profile, PrimaryAlgos(), SubkeyAlgos(), AllPairings);
  ASSERT_TRUE(plain.has_value());
  ApplyKeyGenProfile(*plain, Now(), key, subkey);
  EXPECT_EQ(key.GetKeyVersion(), 0);

  // A version no key is made in reads as the default.
  auto odd = KeyGenProfileToJson(profile);
  odd["key_version"] = 5;
  EXPECT_EQ(KeyGenProfileFromJson(odd)->key_version, 0);
}

// Quick Generate and the phone fill in the default format after applying a
// profile, and the wizard does the same when a profile is picked: that used
// to put v4 back over the v6 the profile asked for.
TEST(KeyGenProfileTest, AProfilesKeyVersionSurvivesTheDefault) {
  auto profile = MakeDefaultKeyGenProfiles().front();
  profile.key_version = 6;
  const auto v6 =
      ResolveKeyGenProfile(profile, PrimaryAlgos(), SubkeyAlgos(), AllPairings);
  ASSERT_TRUE(v6.has_value());
  KeyGenerateInfo key;
  QSharedPointer<KeyGenerateInfo> subkey;
  ApplyKeyGenProfile(*v6, Now(), key, subkey);
  ApplyDefaultKeyVersion(key, subkey);
  EXPECT_EQ(key.GetKeyVersion(), 6);

  // The next profile, without a choice of its own, does not inherit it.
  profile.key_version = 0;
  const auto plain =
      ResolveKeyGenProfile(profile, PrimaryAlgos(), SubkeyAlgos(), AllPairings);
  ASSERT_TRUE(plain.has_value());
  ApplyKeyGenProfile(*plain, Now(), key, subkey);
  ApplyDefaultKeyVersion(key, subkey);
  EXPECT_EQ(key.GetKeyVersion(), 4);
}

// The profile editor shows no key format. A post-quantum profile edited into
// a classical one used to be stored with the v6 its old algorithms needed, as
// if it had been chosen; a v6 that was chosen stays.
TEST(KeyGenProfileTest, AnEditKeepsOnlyAChosenKeyVersion) {
  std::optional<ResolvedKeyGenProfile> hybrid;
  for (const auto& r :
       ResolveKeyGenProfiles(MakeDefaultKeyGenProfiles(), PrimaryAlgos(),
                             SubkeyAlgos(), AllPairings)) {
    if (r.profile.has_s_key && !r.primary.IsPostQuantum() &&
        r.subkey.IsPostQuantum()) {
      hybrid = r;
      break;
    }
  }
  ASSERT_TRUE(hybrid.has_value()) << "a default hybrid profile is expected";
  ASSERT_EQ(hybrid->profile.key_version, 0);

  KeyGenerateInfo key;
  QSharedPointer<KeyGenerateInfo> subkey;
  ApplyKeyGenProfile(*hybrid, Now(), key, subkey);
  ASSERT_EQ(key.GetKeyVersion(), 6);

  // "Add a subkey" unticked: nothing post-quantum is left.
  subkey = nullptr;
  EXPECT_EQ(
      KeyGenProfileFromEdit(hybrid->profile, key, subkey, Now()).key_version,
      0);

  auto chosen = hybrid->profile;
  chosen.key_version = 6;
  EXPECT_EQ(KeyGenProfileFromEdit(chosen, key, subkey, Now()).key_version, 6);

  // Otherwise it is the profile KeyGenProfileFromInfo() describes.
  auto edited = KeyGenProfileFromEdit(hybrid->profile, key, subkey, Now());
  auto described = KeyGenProfileFromInfo(key, subkey, Now());
  described.key_version = 0;
  EXPECT_EQ(edited, described);
}

TEST(KeyGenProfileTest, PostQuantumNeedsTheV6Format) {
  KeyGenerateInfo key;
  key.SetAlgo(Find(u"ed25519"_s, u"EdDSA"_s, PrimaryAlgos()));
  EXPECT_EQ(RequiredKeyVersion(key, nullptr), 0);

  auto subkey = QSharedPointer<KeyGenerateInfo>::create(true);
  subkey->SetAlgo(Find(u"ky768"_s, {}, SubkeyAlgos()));
  EXPECT_EQ(RequiredKeyVersion(key, subkey), 6);
}

TEST(KeyGenSettingsTest, FirstUseMovesTheOldProfilesOver) {
  QJsonArray legacy{QJsonObject{
      {"name", "Mine"},
      {"primary", QJsonObject{{"algo", "rsa3072"}, {"validity", "2y"}}}}};
  const auto moved = KeyGenSettingsFromStored({}, legacy);
  EXPECT_FALSE(moved.profiles_stored);  // still to be written
  ASSERT_FALSE(moved.profiles.isEmpty());
  EXPECT_EQ(moved.profiles.front().name, u"Mine"_s);
  // Brought up to date like any stored list: the newer built-ins join it.
  EXPECT_EQ(moved.profiles_revision, kKeyGenProfilesRevision);
  EXPECT_EQ(moved.profiles.size(), 4);

  // With nothing to move, the defaults, already up to date.
  const auto fresh = KeyGenSettingsFromStored({}, {});
  EXPECT_EQ(fresh.profiles, MakeDefaultKeyGenProfiles());
  EXPECT_EQ(fresh.profiles_revision, kKeyGenProfilesRevision);
  EXPECT_FALSE(fresh.profiles_migrated);
}

TEST(KeyGenSettingsTest, StoredSettingsWinOverTheOldCache) {
  KeyGenSO stored(QJsonObject{});
  stored.default_profile = u"Mine"_s;
  stored.uid_pattern.name = u"test-{token:12}"_s;
  stored.profiles = {};  // deleting every profile is a choice too
  const auto json = stored.ToJson();

  QJsonArray legacy{KeyGenProfileToJson(MakeDefaultKeyGenProfiles().front())};
  const auto read = KeyGenSettingsFromStored(json, legacy);
  EXPECT_TRUE(read.profiles_stored);
  EXPECT_TRUE(read.profiles.isEmpty());
  EXPECT_EQ(read.default_profile, u"Mine"_s);
  EXPECT_EQ(read.uid_pattern.name, u"test-{token:12}"_s);
}

TEST(KeyGenSettingsTest, TileChoicesSurviveTheirStoredForm) {
  KeyGenSO stored(QJsonObject{});
  stored.tile_profiles.insert(KeyGenTileRole::kCompatibility, u"Mine"_s);
  const KeyGenSO read(stored.ToJson());
  EXPECT_EQ(read.tile_profiles, stored.tile_profiles);

  // Settings from before a tile could be chosen: each chooses for itself.
  const KeyGenSO old(QJsonObject{{"default_profile", "Mine"}});
  EXPECT_TRUE(old.tile_profiles.isEmpty());
}

TEST(KeyGenSettingsTest, ATileFollowsItsProfileThroughRenameAndDelete) {
  KeyGenSO settings(QJsonObject{});
  settings.default_profile = u"Mine"_s;
  settings.tile_profiles.insert(KeyGenTileRole::kModern, u"Mine"_s);
  settings.tile_profiles.insert(KeyGenTileRole::kCompatibility, u"Other"_s);

  settings.FollowRename(u"mine"_s, u"Ours"_s);
  EXPECT_EQ(settings.default_profile, u"Ours"_s);
  EXPECT_EQ(settings.tile_profiles.value(KeyGenTileRole::kModern), u"Ours"_s);
  EXPECT_EQ(settings.tile_profiles.value(KeyGenTileRole::kCompatibility),
            u"Other"_s);

  // Deleted: the tile chooses for itself again; the others keep theirs.
  settings.ForgetTiles(u"OURS"_s);
  EXPECT_FALSE(settings.tile_profiles.contains(KeyGenTileRole::kModern));
  EXPECT_EQ(settings.tile_profiles.value(KeyGenTileRole::kCompatibility),
            u"Other"_s);
}

namespace {

auto Named(const QList<KeyGenProfile>& profiles, const QString& name)
    -> qsizetype {
  for (qsizetype i = 0; i < profiles.size(); ++i) {
    if (profiles.at(i).name == name) return i;
  }
  return -1;
}

const QString kEd25519 = u"Ed25519 / X25519 (Modern & Fast)"_s;
const QString kEd25519Kem =
    u"Ed25519 / ML-KEM-768 + X25519 (PQC Encryption Hybrid)"_s;
const QString kEd448 = u"Ed448 / X448 (High Security)"_s;
const QString kNistP384 = u"NIST P-384 (Standard ECC)"_s;
const QString kNistP521 = u"NIST P-521 (Strong Standard ECC)"_s;
const QString kBrainpoolP256 = u"Brainpool P-256 (EU Standard ECC)"_s;
const QString kBrainpoolP384 = u"Brainpool P-384 (EU Standard ECC)"_s;
const QString kBrainpoolP512 = u"Brainpool P-512 (Strong EU Standard ECC)"_s;

/// The built-in profiles as v2.2.4 to v2.2.6 stored them, in their order.
auto ShippedProfiles() -> QList<KeyGenProfile> {
  const auto defaults = MakeDefaultKeyGenProfiles();
  const auto kem = u"Ed448 / ML-KEM-1024 + X448 (PQC Encryption Hybrid)"_s;
  const QStringList order{
      kEd25519,
      kEd448,
      u"RSA-3072 (Balanced Compatibility)"_s,
      u"RSA-4096 (High Compatibility)"_s,
      kNistP384,
      kBrainpoolP384,  // then P-256, below
      kEd25519Kem,
      kem,
      u"ML-DSA-65 + Ed25519 / ML-KEM-768 + X25519 (Full PQC Hybrid)"_s,
      u"ML-DSA-87 + Ed448 / ML-KEM-1024 + X448 (Full PQC Hybrid)"_s,
      u"RSA-2048 (Legacy Compatibility)"_s,
      u"DSA-2048 + ELG-2048 (Deprecated)"_s,
  };

  QList<KeyGenProfile> shipped;
  for (const auto& name : order) {
    const auto at = Named(defaults, name);
    EXPECT_GE(at, 0) << name.toStdString();
    if (at < 0) continue;
    auto p = defaults.at(at);
    // Nothing on a 256-bit curve was hidden then.
    if (p.key_algo != u"dsa2048"_s) p.hidden = false;
    if (name == kEd25519) {
      p.description =
          u"Small, fast keys that every current OpenPGP program understands. "
          "The best choice for most people."_s;
    } else if (name == kEd448) {
      p.description =
          u"A larger curve with a higher security margin. Some older programs "
          "cannot use it."_s;
    } else if (name == kNistP384) {
      p.description =
          u"Elliptic curves from the NIST standard, for places that require "
          "them."_s;
    } else if (name == kem) {
      p.description =
          u"Quantum-resistant encryption at the highest level. Needs a recent "
          "OpenPGP program on the sender's side."_s;
    } else if (name == kBrainpoolP384) {
      p.name = kBrainpoolP256;
      p.key_algo = p.s_key_algo = u"brainpoolp256r1"_s;
    }
    shipped.append(p);
  }
  return shipped;
}

auto Shipped() -> KeyGenSO {
  KeyGenSO settings(QJsonObject{});
  settings.profiles = ShippedProfiles();
  settings.profiles_stored = true;
  return settings;
}

auto ByName(QList<KeyGenProfile> profiles) -> QList<KeyGenProfile> {
  std::sort(profiles.begin(), profiles.end(),
            [](const auto& a, const auto& b) { return a.name < b.name; });
  return profiles;
}

}  // namespace

TEST(KeyGenProfileUpgradeTest, TheTableIsInOrderAndNamesBuiltIns) {
  const auto steps = KeyGenProfileUpgrades();
  ASSERT_FALSE(steps.isEmpty());
  const auto defaults = MakeDefaultKeyGenProfiles();
  int last = 1;
  for (const auto& step : steps) {
    EXPECT_GE(step.revision, last);
    EXPECT_LE(step.revision, kKeyGenProfilesRevision);
    last = step.revision;
    if (step.kind != KeyGenProfileUpgradeKind::kHide) {
      EXPECT_GE(Named(defaults, step.to), 0) << step.to.toStdString();
    }
    if (step.kind != KeyGenProfileUpgradeKind::kAdd) {
      EXPECT_FALSE(step.from.name.isEmpty());
      EXPECT_FALSE(step.from.key_algo.isEmpty())
          << step.from.name.toStdString();
    }
  }
  EXPECT_EQ(last, kKeyGenProfilesRevision);
}

TEST(KeyGenProfileUpgradeTest, TheBuiltInsOfThisBuildNeedNothing) {
  // Out of step with MakeDefaultKeyGenProfiles(), the table would change them.
  KeyGenSO settings(QJsonObject{});
  settings.profiles = MakeDefaultKeyGenProfiles();
  EXPECT_TRUE(MigrateKeyGenSettings(settings));
  EXPECT_EQ(settings.profiles, MakeDefaultKeyGenProfiles());
  EXPECT_EQ(settings.profiles_revision, kKeyGenProfilesRevision);
}

TEST(KeyGenProfileUpgradeTest, AShippedListBecomesTheBuiltInsOfThisBuild) {
  auto settings = Shipped();
  const auto p384 = Named(settings.profiles, kNistP384);
  const auto bp256 = Named(settings.profiles, kBrainpoolP256);
  ASSERT_GE(p384, 0);
  ASSERT_GE(bp256, 0);

  EXPECT_TRUE(MigrateKeyGenSettings(settings));
  const auto& profiles = settings.profiles;

  // The same profiles as a new installation, in the order they had.
  EXPECT_EQ(ByName(profiles), ByName(MakeDefaultKeyGenProfiles()));
  EXPECT_EQ(profiles.front().name, kEd25519);
  EXPECT_TRUE(profiles.front().hidden);
  EXPECT_TRUE(profiles.at(Named(profiles, kEd25519Kem)).hidden);
  // Brainpool P-256 became P-384 where it was; the new curves follow their
  // smaller siblings.
  EXPECT_EQ(Named(profiles, kNistP521), p384 + 1);
  EXPECT_EQ(Named(profiles, kBrainpoolP384), bp256 + 1);
  EXPECT_EQ(Named(profiles, kBrainpoolP512), bp256 + 2);
  EXPECT_EQ(settings.profiles_revision, kKeyGenProfilesRevision);

  // Once is enough.
  const auto once = profiles;
  EXPECT_FALSE(MigrateKeyGenSettings(settings));
  EXPECT_EQ(settings.profiles, once);
  for (const auto& step : KeyGenProfileUpgrades()) {
    EXPECT_FALSE(ApplyKeyGenProfileUpgrade(settings, step))
        << step.to.toStdString() << step.from.name.toStdString();
  }
  EXPECT_EQ(settings.profiles, once);
}

TEST(KeyGenProfileUpgradeTest, WhatTheUserChoseIsKept) {
  auto settings = Shipped();
  settings.default_profile = kEd25519.toUpper();
  settings.tile_profiles.insert(KeyGenTileRole::kHybridEncryption, kEd25519Kem);
  settings.tile_profiles.insert(KeyGenTileRole::kModern, kBrainpoolP256);
  MigrateKeyGenSettings(settings);
  const auto& profiles = settings.profiles;

  // Shown still, though described as now.
  const auto ed = Named(profiles, kEd25519);
  ASSERT_GE(ed, 0);
  EXPECT_FALSE(profiles.at(ed).hidden);
  const auto defaults = MakeDefaultKeyGenProfiles();
  EXPECT_EQ(profiles.at(ed).description,
            defaults.at(Named(defaults, kEd25519)).description);
  EXPECT_FALSE(profiles.at(Named(profiles, kEd25519Kem)).hidden);

  // The chosen Brainpool P-256 stays; P-384 joins it.
  const auto bp256 = Named(profiles, kBrainpoolP256);
  ASSERT_GE(bp256, 0);
  EXPECT_EQ(profiles.at(bp256).key_algo, u"brainpoolp256r1"_s);
  EXPECT_GE(Named(profiles, kBrainpoolP384), 0);
  EXPECT_GE(Named(profiles, kBrainpoolP512), 0);
  EXPECT_EQ(settings.default_profile, kEd25519.toUpper());
  EXPECT_EQ(settings.tile_profiles.value(KeyGenTileRole::kModern),
            kBrainpoolP256);
}

TEST(KeyGenProfileUpgradeTest, WhatTheUserMadeOrChangedIsKept) {
  auto settings = Shipped();
  auto& profiles = settings.profiles;
  // A renamed built-in, a description written over, a longer validity.
  profiles[Named(profiles, kEd25519)].name = u"Everyday"_s;
  profiles[Named(profiles, kEd448)].description = u"Mine"_s;
  profiles[Named(profiles, kBrainpoolP256)].key_validity = u"5y"_s;
  // One of the user's own, on the same curves as a built-in.
  KeyGenProfile own = profiles.at(Named(profiles, u"Everyday"_s));
  own.name = u"Own"_s;
  profiles.append(own);
  const auto before = profiles;

  MigrateKeyGenSettings(settings);

  EXPECT_EQ(profiles.at(Named(profiles, u"Everyday"_s)),
            before.at(Named(before, u"Everyday"_s)));
  EXPECT_EQ(profiles.at(Named(profiles, u"Own"_s)), own);
  EXPECT_EQ(profiles.at(Named(profiles, kEd448)).description, u"Mine"_s);
  // Replaced where it was (NIST P-521 now comes before it), keeping how long
  // its keys live.
  const auto bp = Named(profiles, kBrainpoolP384);
  ASSERT_EQ(bp, Named(before, kBrainpoolP256) + 1);
  EXPECT_EQ(profiles.at(bp).key_algo, u"brainpoolp384r1"_s);
  EXPECT_EQ(profiles.at(bp).key_validity, u"5y"_s);
}

TEST(KeyGenProfileUpgradeTest, ARenameTakesTheChoicesAlong) {
  KeyGenProfile old;
  old.name = u"Old Ed448"_s;
  old.description = u"Old words."_s;
  old.key_algo = u"ed448"_s;
  old.key_algo_type = u"EdDSA"_s;
  old.has_s_key = true;
  old.s_key_algo = u"x448"_s;
  old.s_key_algo_type = u"ECDH"_s;

  // Its new name is taken by one of the user's own.
  KeyGenProfile taken;
  taken.name = kEd448;
  taken.key_algo = u"rsa3072"_s;
  taken.key_algo_type = u"RSA"_s;

  KeyGenSO settings(QJsonObject{});
  settings.profiles = {taken, old};
  settings.default_profile = u"old ed448"_s;
  settings.tile_profiles.insert(KeyGenTileRole::kModern, u"Old Ed448"_s);

  const KeyGenProfileUpgrade step{.revision = 1,
                                  .kind = KeyGenProfileUpgradeKind::kRetext,
                                  .from = old,
                                  .to = kEd448};
  EXPECT_TRUE(ApplyKeyGenProfileUpgrade(settings, step));
  const auto& renamed = settings.profiles.at(1);
  EXPECT_EQ(renamed.name, kEd448 + u" (2)"_s);
  const auto defaults = MakeDefaultKeyGenProfiles();
  EXPECT_EQ(renamed.description,
            defaults.at(Named(defaults, kEd448)).description);
  EXPECT_EQ(settings.profiles.at(0), taken);
  EXPECT_EQ(settings.default_profile, renamed.name);
  EXPECT_EQ(settings.tile_profiles.value(KeyGenTileRole::kModern),
            renamed.name);
  // Not the old one any more: nothing more to do.
  EXPECT_FALSE(ApplyKeyGenProfileUpgrade(settings, step));
}

TEST(KeyGenProfileUpgradeTest, ANewerRevisionIsLeftAlone) {
  auto settings = Shipped();
  settings.profiles_revision = kKeyGenProfilesRevision + 1;
  EXPECT_FALSE(MigrateKeyGenSettings(settings));
  EXPECT_EQ(settings.profiles, ShippedProfiles());
  // Written back as it was, not lowered.
  EXPECT_EQ(KeyGenSO(settings.ToJson()).profiles_revision,
            kKeyGenProfilesRevision + 1);
}

TEST(KeyGenProfileUpgradeTest, AnEmptiedListStaysEmpty) {
  KeyGenSO settings(QJsonObject{});
  settings.profiles_stored = true;
  EXPECT_TRUE(MigrateKeyGenSettings(settings));
  EXPECT_TRUE(settings.profiles.isEmpty());
}

TEST(KeyGenSettingsTest, TheRevisionSurvivesItsStoredForm) {
  const auto revision = [](const QJsonValue& v) {
    return KeyGenSO(QJsonObject{{"profiles_revision", v}}).profiles_revision;
  };
  EXPECT_EQ(revision(2), 2);
  EXPECT_EQ(revision(u"1"_s), 0);
  EXPECT_EQ(revision(-3), 0);
  EXPECT_EQ(revision(1.5), 0);
  EXPECT_EQ(KeyGenSO(QJsonObject{}).profiles_revision, 0);

  auto settings = Shipped();
  MigrateKeyGenSettings(settings);
  EXPECT_EQ(KeyGenSO(settings.ToJson()).profiles_revision,
            kKeyGenProfilesRevision);
}

TEST(KeyGenSettingsTest, StoredSettingsAreUpgradedOnce) {
  auto old = Shipped().ToJson();
  old.remove("profiles_revision");  // as an older release wrote it
  const auto read = KeyGenSettingsFromStored(old, {});
  EXPECT_TRUE(read.profiles_migrated);
  EXPECT_TRUE(read.profiles.at(Named(read.profiles, kEd25519)).hidden);

  // Shown again by the user and stored: it stays shown.
  auto shown = read;
  shown.profiles[Named(shown.profiles, kEd25519)].hidden = false;
  const auto again = KeyGenSettingsFromStored(shown.ToJson(), {});
  EXPECT_FALSE(again.profiles_migrated);
  EXPECT_FALSE(again.profiles.at(Named(again.profiles, kEd25519)).hidden);
}

TEST(KeyGenSettingsTest, UnreadableProfilesAreCounted) {
  auto json = Shipped().ToJson();
  auto profiles = json["profiles"].toArray();
  profiles.append(QJsonObject{{"name", "No primary"}});
  json["profiles"] = profiles;
  EXPECT_EQ(KeyGenSO(json).unreadable_profiles, 1);
  EXPECT_EQ(KeyGenSO(Shipped().ToJson()).unreadable_profiles, 0);
}

namespace {

auto StoredKeyGenJson() -> QJsonObject {
  const SettingsObject so(QString::fromLatin1(kKeyGenSettingsObject));
  return static_cast<const QJsonObject&>(so);
}

void StoreKeyGenJson(const QJsonObject& json) {
  SettingsObject so(QString::fromLatin1(kKeyGenSettingsObject));
  so.Store(json);
}

}  // namespace

TEST(KeyGenSettingsTest, AnUpgradeIsWrittenBackOnceAndOnlyWhole) {
  // The test profile's own settings, put back at the end.
  const auto original = StoredKeyGenJson();

  auto old = Shipped().ToJson();
  old.remove("profiles_revision");  // as an older release wrote it
  old["from_a_newer_build"] = u"kept"_s;
  StoreKeyGenJson(old);

  const auto loaded = LoadKeyGenSettings();
  EXPECT_EQ(loaded.profiles_revision, kKeyGenProfilesRevision);
  auto written = StoredKeyGenJson();
  EXPECT_EQ(written["profiles_revision"].toInt(), kKeyGenProfilesRevision);
  EXPECT_EQ(written["from_a_newer_build"].toString(), u"kept"_s);
  const KeyGenSO read(written);
  EXPECT_TRUE(read.profiles.at(Named(read.profiles, kEd25519)).hidden);
  EXPECT_GE(Named(read.profiles, kNistP521), 0);

  // With an entry this build cannot read, writing would lose it: the upgrade
  // is used, but not written.
  auto profiles = old["profiles"].toArray();
  profiles.append(QJsonObject{{"name", "From elsewhere"}});
  old["profiles"] = profiles;
  StoreKeyGenJson(old);
  const auto in_memory = LoadKeyGenSettings();
  EXPECT_TRUE(
      in_memory.profiles.at(Named(in_memory.profiles, kEd25519)).hidden);
  written = StoredKeyGenJson();
  EXPECT_FALSE(written.contains("profiles_revision"));
  EXPECT_EQ(written["profiles"].toArray().size(), profiles.size());

  StoreKeyGenJson(original);
}

TEST(KeyGenProfileTest, ATileTakesOnlyItsKindOfKey) {
  const auto offered = ResolveKeyGenProfiles(
      MakeDefaultKeyGenProfiles(), PrimaryAlgos(), SubkeyAlgos(), AllPairings);
  const auto find = [&offered](const QString& primary, const QString& subkey) {
    for (const auto& r : offered) {
      const auto same_subkey =
          subkey.isEmpty() ? !r.profile.has_s_key : r.subkey.Id() == subkey;
      if (r.primary.Id() == primary && same_subkey) return r;
    }
    ADD_FAILURE() << "no profile " << primary.toStdString();
    return ResolvedKeyGenProfile{};
  };
  const auto fits = [](const ResolvedKeyGenProfile& r) {
    QList<KeyGenTileRole> roles;
    for (const auto role : kKeyGenTileRoles) {
      if (KeyGenProfileFitsTile(r, role)) roles.append(role);
    }
    return roles;
  };

  // Any classical curve is modern; only Ed448 and Ed25519 are chosen
  // without asking.
  EXPECT_EQ(fits(find(u"nistp384"_s, u"nistp384"_s)),
            QList{KeyGenTileRole::kModern});
  EXPECT_EQ(fits(find(u"rsa3072"_s, {})),
            QList{KeyGenTileRole::kCompatibility});
  EXPECT_EQ(fits(find(u"ed448"_s, u"kyber1024"_s)),
            QList{KeyGenTileRole::kHybridEncryption});
  // Signing post-quantum too is no "hybrid encryption".
  EXPECT_TRUE(fits(find(u"mldsa65"_s, u"ky768"_s)).isEmpty());

  // A curve with an RSA subkey is neither modern nor compatible.
  KeyGenProfile mixed;
  mixed.name = u"Mixed"_s;
  mixed.key_algo = u"ed25519"_s;
  mixed.key_algo_type = u"EdDSA"_s;
  mixed.has_s_key = true;
  mixed.s_key_algo = u"rsa3072"_s;
  mixed.s_key_algo_type = u"RSA"_s;
  const auto r =
      ResolveKeyGenProfile(mixed, PrimaryAlgos(), SubkeyAlgos(), AllPairings);
  ASSERT_TRUE(r.has_value());
  EXPECT_TRUE(fits(*r).isEmpty());

  // No profile is two kinds at once.
  for (const auto& o : offered) {
    EXPECT_LE(fits(o).size(), 1) << o.profile.name.toStdString();
  }
}

TEST(KeyGenerateHelperTest, EngineAlgorithmNamesBecomeGenerationIds) {
  EXPECT_EQ(NormalizeKeyAlgoId(u"ED25519"_s), u"ed25519"_s);
  EXPECT_EQ(NormalizeKeyAlgoId(u"RSA 3072"_s), u"rsa3072"_s);
  EXPECT_EQ(NormalizeKeyAlgoId(u"RSA3072"_s), u"rsa3072"_s);
  EXPECT_EQ(NormalizeKeyAlgoId(u"NIST P-256"_s), u"nistp256"_s);
  EXPECT_EQ(NormalizeKeyAlgoId(u"Brainpool P-384"_s), u"brainpoolp384r1"_s);
  EXPECT_EQ(NormalizeKeyAlgoId(u"BRAINPOOLP256R1"_s), u"brainpoolp256r1"_s);
  EXPECT_EQ(NormalizeKeyAlgoId(u"ML-DSA-65_ED25519"_s), u"mldsa65"_s);
}

TEST(KeyGenerateHelperTest, ASubkeyFollowsThePrimaryKeysFamily) {
  const auto subkeys = SubkeyAlgos();
  const auto id = [&subkeys](SubkeyPurpose purpose, const QString& primary) {
    return SuggestSubkeyAlgo(purpose, primary, subkeys).Id();
  };

  EXPECT_EQ(id(SubkeyPurpose::kEncrypt, u"ed25519"_s), u"cv25519"_s);
  EXPECT_EQ(id(SubkeyPurpose::kSign, u"ed25519"_s), u"ed25519"_s);
  EXPECT_EQ(id(SubkeyPurpose::kEncrypt, u"ed448"_s), u"x448"_s);
  EXPECT_EQ(id(SubkeyPurpose::kEncrypt, u"rsa3072"_s), u"rsa3072"_s);
  EXPECT_EQ(id(SubkeyPurpose::kEncrypt, u"mldsa65"_s), u"ky768"_s);
  EXPECT_EQ(id(SubkeyPurpose::kEncrypt, u"dsa2048"_s), u"elg2048"_s);

  // A curve keeps its id for both jobs; the job decides the type.
  const auto nist_encrypt =
      SuggestSubkeyAlgo(SubkeyPurpose::kEncrypt, u"nistp384"_s, subkeys);
  EXPECT_EQ(nist_encrypt.Id(), u"nistp384"_s);
  EXPECT_TRUE(nist_encrypt.CanEncrypt());
  EXPECT_TRUE(SuggestSubkeyAlgo(SubkeyPurpose::kSign, u"nistp384"_s, subkeys)
                  .CanSign());
}

TEST(KeyGenerateHelperTest, AFamilyWithNothingOnOfferIsNotA256BitCurve) {
  // As GnuPG offers them: an Ed448 primary key, but no Ed448 subkey. The
  // first algorithm listed would be Brainpool P-256.
  auto no_ed448 = SubkeyAlgos();
  no_ed448.removeIf([](const KeyAlgo& a) { return a.Id() == u"ed448"_s; });
  EXPECT_EQ(SuggestSubkeyAlgo(SubkeyPurpose::kSign, u"ed448"_s, no_ed448).Id(),
            u"nistp384"_s);

  // As rPGP offers them: no RSA below 3072 bits, no ElGamal.
  auto no_short_rsa = SubkeyAlgos();
  no_short_rsa.removeIf([](const KeyAlgo& a) {
    return a.Type() == u"ELG-E"_s ||
           (a.Type() == u"RSA"_s && a.KeyLength() < 3072);
  });
  EXPECT_EQ(
      SuggestSubkeyAlgo(SubkeyPurpose::kEncrypt, u"rsa2048"_s, no_short_rsa)
          .Id(),
      u"nistp384"_s);
  EXPECT_EQ(
      SuggestSubkeyAlgo(SubkeyPurpose::kEncrypt, u"dsa2048"_s, no_short_rsa)
          .Id(),
      u"nistp384"_s);
}

TEST(KeyGenerateHelperTest, ASubkeyFallsBackToAnythingThatDoesTheJob) {
  // A v4 key under an engine without its family's encryption algorithm.
  const QList<KeyAlgo> only_rsa{Find(u"rsa2048"_s, u"RSA"_s, SubkeyAlgos())};
  EXPECT_EQ(
      SuggestSubkeyAlgo(SubkeyPurpose::kEncrypt, u"ed25519"_s, only_rsa).Id(),
      u"rsa2048"_s);
  EXPECT_EQ(SuggestSubkeyAlgo(SubkeyPurpose::kEncrypt, u"ed25519"_s, {}),
            KeyGenerateInfo::kNoneAlgo);
}

TEST(KeyGenerateHelperTest, OnlyAPurposeSomethingCanDoIsOffered) {
  const QList<SubkeyPurpose> all{SubkeyPurpose::kEncrypt, SubkeyPurpose::kSign,
                                 SubkeyPurpose::kAuthenticate};
  EXPECT_EQ(AvailableSubkeyPurposes(u"ed25519"_s, SubkeyAlgos()), all);

  // An engine offering only an encryption algorithm under this key.
  const QList<KeyAlgo> only_x448{Find(u"x448"_s, u"ECDH"_s, SubkeyAlgos())};
  EXPECT_EQ(AvailableSubkeyPurposes(u"ed448"_s, only_x448),
            QList<SubkeyPurpose>{SubkeyPurpose::kEncrypt});
  EXPECT_TRUE(AvailableSubkeyPurposes(u"ed25519"_s, {}).isEmpty());
}

TEST(KeyGenerateHelperTest, APurposeIsReadByItsName) {
  EXPECT_EQ(ParseSubkeyPurpose(u"encrypt"_s), SubkeyPurpose::kEncrypt);
  EXPECT_EQ(ParseSubkeyPurpose(u"sign"_s), SubkeyPurpose::kSign);
  EXPECT_EQ(ParseSubkeyPurpose(u"authenticate"_s),
            SubkeyPurpose::kAuthenticate);
  EXPECT_FALSE(ParseSubkeyPurpose(u"launch"_s).has_value());
  EXPECT_FALSE(ParseSubkeyPurpose({}).has_value());
  // And written back as it is read.
  for (const auto purpose : {SubkeyPurpose::kEncrypt, SubkeyPurpose::kSign,
                             SubkeyPurpose::kAuthenticate}) {
    EXPECT_EQ(ParseSubkeyPurpose(SubkeyPurposeName(purpose)), purpose);
  }
}

TEST(KeyGenerateHelperTest, ASubkeyIsMadeForOneJobOnly) {
  // Ed25519 could also authenticate; made to sign, it only signs.
  const auto ed25519 = Find(u"ed25519"_s, u"EdDSA"_s, SubkeyAlgos());
  KeyGenerateInfo info(true);
  ApplySubkeyPurpose(info, SubkeyPurpose::kSign, ed25519);
  EXPECT_EQ(info.GetAlgo(), ed25519);
  EXPECT_EQ(info.SubAlgo(), KeyGenerateInfo::kNoneAlgo);
  EXPECT_TRUE(info.IsAllowSign());
  EXPECT_FALSE(info.IsAllowEncr());
  EXPECT_FALSE(info.IsAllowAuth());
}

TEST(KeyGenerateHelperTest, AHybridSubkeyGetsItsSecondHalf) {
  // ML-KEM alone names no algorithm: the engine's first pairing comes along.
  const auto ky768 = Find(u"ky768"_s, {}, SubkeyAlgos());
  const auto halves = ky768.SubAlgos(kGpgFrontendDefaultChannel);
  if (halves.isEmpty()) GTEST_SKIP() << "this engine makes no ML-KEM subkey";

  KeyGenerateInfo info(true);
  ApplySubkeyPurpose(info, SubkeyPurpose::kEncrypt, ky768,
                     kGpgFrontendDefaultChannel);
  EXPECT_EQ(info.GetAlgo(), ky768);
  EXPECT_EQ(info.SubAlgo(), halves.front());
  EXPECT_TRUE(info.IsAllowEncr());
  EXPECT_FALSE(info.IsAllowSign());
}

TEST(KeyGenerateHelperTest, AKeyIsV4UnlessItsAlgorithmsNeedV6) {
  KeyGenerateInfo key;
  key.SetAlgo(Find(u"ed25519"_s, u"EdDSA"_s, PrimaryAlgos()));
  ApplyDefaultKeyVersion(key, nullptr);
  EXPECT_EQ(key.GetKeyVersion(), 4);

  KeyGenerateInfo pqc;
  pqc.SetAlgo(Find(u"mldsa65"_s, {}, PrimaryAlgos()));
  ASSERT_TRUE(pqc.GetAlgo().IsPostQuantum());
  ApplyDefaultKeyVersion(pqc, nullptr);
  EXPECT_EQ(pqc.GetKeyVersion(), 6);
}

}  // namespace GpgFrontend::Test
