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
#include "ui/dialog/key_generate/KeyGenerateSummary.h"
#include "ui/function/KeyGenSettings.h"
#include "ui/function/KeyGenerateHelper.h"
#include "ui/widgets/ExpiryPicker.h"

namespace GpgFrontend::Test {

namespace {

auto PrimaryAlgos() -> QList<KeyAlgo> {
  return KeyGenerateInfo::kPrimaryKeyAlgos +
         KeyGenerateInfo::kHybridPrimaryKeyAlgo;
}

auto SubkeyAlgos() -> QList<KeyAlgo> {
  return KeyGenerateInfo::kSubKeyAlgos + KeyGenerateInfo::kHybridSubKeyAlgos;
}

auto Find(const QString& id, const QString& type, const QList<KeyAlgo>& in)
    -> KeyAlgo {
  auto [found, algo] = GetAlgoByIdType(id, type, in);
  return found ? algo : KeyGenerateInfo::kNoneAlgo;
}

/// The pairings an engine with every algorithm would allow; no channel, so
/// nothing here touches a key database.
auto AllPairings(const KeyAlgo& algo) -> QList<KeyAlgo> {
  if (algo.Id() == u"ky768"_s) {
    return {Find(u"cv25519"_s, u"ECDH"_s, SubkeyAlgos())};
  }
  if (algo.Id() == u"kyber1024"_s) {
    return {Find(u"x448"_s, u"ECDH"_s, SubkeyAlgos())};
  }
  if (algo.Id() == u"mldsa65"_s) {
    return {Find(u"ed25519"_s, u"EdDSA"_s, PrimaryAlgos())};
  }
  if (algo.Id() == u"mldsa87"_s) {
    return {Find(u"ed448"_s, u"EdDSA"_s, PrimaryAlgos())};
  }
  return {};
}

auto NoPairings(const KeyAlgo&) -> QList<KeyAlgo> { return {}; }

}  // namespace

TEST(KeyGenerateSummaryTest, EveryStepHasATitle) {
  for (int i = 0; i < UI::kKeyGeneratePageCount; ++i) {
    EXPECT_FALSE(UI::KeyGenerateStepTitle(static_cast<UI::KeyGenerateStep>(i))
                     .isEmpty());
  }
}

TEST(KeyGenerateSummaryTest, ExpertModeSwapsTheSecondStepOnly) {
  using UI::KeyGenerateStep;
  using UI::NextKeyGenerateStep;
  EXPECT_EQ(NextKeyGenerateStep(KeyGenerateStep::kIdentity, false),
            KeyGenerateStep::kKeyType);
  EXPECT_EQ(NextKeyGenerateStep(KeyGenerateStep::kIdentity, true),
            KeyGenerateStep::kKeyDetails);
  // Both lead on to the same steps, whatever the switch says by then.
  for (const auto expert : {false, true}) {
    EXPECT_EQ(NextKeyGenerateStep(KeyGenerateStep::kKeyType, expert),
              KeyGenerateStep::kProtection);
    EXPECT_EQ(NextKeyGenerateStep(KeyGenerateStep::kKeyDetails, expert),
              KeyGenerateStep::kProtection);
    EXPECT_EQ(NextKeyGenerateStep(KeyGenerateStep::kProtection, expert),
              KeyGenerateStep::kReview);
    EXPECT_FALSE(NextKeyGenerateStep(KeyGenerateStep::kReview, expert));
  }

  // One step, two pages: both are "Step 2 of 4".
  EXPECT_EQ(UI::KeyGenerateStepNumber(KeyGenerateStep::kKeyDetails),
            UI::KeyGenerateStepNumber(KeyGenerateStep::kKeyType));
  EXPECT_EQ(UI::KeyGenerateStepNumber(KeyGenerateStep::kKeyType), 1);
  EXPECT_FALSE(
      UI::KeyGenerateStepTitle(KeyGenerateStep::kKeyDetails).isEmpty());
  EXPECT_TRUE(UI::CanAdvanceKeyGenerate(
      KeyGenerateStep::kKeyDetails,
      {u"Alex Doe"_s, {}, {}, /*algorithms_complete=*/true}));
}

TEST(KeyGenerateSummaryTest, TheIdentityNeedsANameAndAValidAddress) {
  EXPECT_FALSE(UI::CheckKeyGenIdentity({}, {}, {}).Ok());
  EXPECT_TRUE(UI::CheckKeyGenIdentity(u"Alex Doe"_s, {}, {}).Ok());
  EXPECT_TRUE(
      UI::CheckKeyGenIdentity(u"Alex Doe"_s, u"alex@example.com"_s, {}).Ok());
  EXPECT_FALSE(
      UI::CheckKeyGenIdentity(u"Alex Doe"_s, u"not an address"_s, {}).Ok());
  // The delimiters of a mail name-addr would break the user id apart.
  const auto check = UI::CheckKeyGenIdentity(u"Alex <x>"_s, {}, u"(work)"_s);
  EXPECT_FALSE(check.name.isEmpty());
  EXPECT_FALSE(check.comment.isEmpty());
}

TEST(KeyGenerateSummaryTest, NoStepPassesWhatAnEarlierOneRefused) {
  UI::KeyGenerateState state;
  state.algorithms_complete = true;
  for (int i = 0; i < UI::kKeyGenerateStepCount; ++i) {
    EXPECT_FALSE(
        UI::CanAdvanceKeyGenerate(static_cast<UI::KeyGenerateStep>(i), state));
  }

  state.name = u"Alex Doe"_s;
  for (int i = 0; i < UI::kKeyGenerateStepCount; ++i) {
    EXPECT_TRUE(
        UI::CanAdvanceKeyGenerate(static_cast<UI::KeyGenerateStep>(i), state));
  }

  // Half a hybrid holds up every step after the identity.
  state.algorithms_complete = false;
  EXPECT_TRUE(UI::CanAdvanceKeyGenerate(UI::KeyGenerateStep::kIdentity, state));
  EXPECT_FALSE(UI::CanAdvanceKeyGenerate(UI::KeyGenerateStep::kReview, state));
}

TEST(KeyGenerateSummaryTest, EachTileIsTheProfileItsTitleNames) {
  using UI::KeyGenTileRole;
  const auto offered = ResolveKeyGenProfiles(
      MakeDefaultKeyGenProfiles(), PrimaryAlgos(), SubkeyAlgos(), AllPairings);
  const auto featured = UI::FeaturedKeyGenProfiles(offered);
  ASSERT_EQ(featured.size(), 3);

  EXPECT_EQ(featured.at(0).role, KeyGenTileRole::kModern);
  // Ed448, not Ed25519: 256-bit curves may be weaker than thought.
  const auto& modern = offered.at(featured.at(0).index);
  EXPECT_EQ(modern.primary.Id(), u"ed448"_s);
  EXPECT_FALSE(modern.post_quantum);

  EXPECT_EQ(featured.at(1).role, KeyGenTileRole::kCompatibility);
  EXPECT_EQ(offered.at(featured.at(1).index).primary.Id(), u"rsa4096"_s);

  // Classical signing, post-quantum encryption; never the profiles that sign
  // post-quantum too.
  EXPECT_EQ(featured.at(2).role, KeyGenTileRole::kHybridEncryption);
  const auto& hybrid = offered.at(featured.at(2).index);
  EXPECT_EQ(hybrid.primary.Id(), u"ed448"_s);
  EXPECT_TRUE(hybrid.subkey.IsPostQuantum());

  for (const auto& f : featured) {
    EXPECT_FALSE(UI::KeyGenTileTitle(f.role).isEmpty());
    EXPECT_FALSE(UI::KeyGenTileDescription(f.role).isEmpty());
    // No tile recommends a 256-bit curve when there is another choice.
    EXPECT_TRUE(KeyGenProfileCurveWarning(offered.at(f.index)).isEmpty());
  }
  EXPECT_TRUE(UI::FeaturedKeyGenProfiles({}).isEmpty());
}

TEST(KeyGenerateSummaryTest, WithoutEd448TheModernTileIsNistP384) {
  // GnuPG 2.2 offers no Ed448; the tile falls back rather than vanish, and
  // not to a 256-bit curve.
  auto primary = PrimaryAlgos();
  primary.removeIf([](const KeyAlgo& a) { return a.Id() == u"ed448"_s; });
  const auto offered = ResolveKeyGenProfiles(
      MakeDefaultKeyGenProfiles(), primary, SubkeyAlgos(), AllPairings);
  const auto featured = UI::FeaturedKeyGenProfiles(offered);
  ASSERT_FALSE(featured.isEmpty());
  EXPECT_EQ(featured.at(0).role, UI::KeyGenTileRole::kModern);
  EXPECT_EQ(offered.at(featured.at(0).index).primary.Id(), u"nistp384"_s);
  // The hybrids on offer sign with Ed448 or Ed25519, both left out here.
  for (const auto& f : featured) {
    EXPECT_NE(f.role, UI::KeyGenTileRole::kHybridEncryption);
    EXPECT_TRUE(KeyGenProfileCurveWarning(offered.at(f.index)).isEmpty());
  }
}

TEST(KeyGenerateSummaryTest, TheCompatibilityTileIsAnRsaProfile) {
  // A longer DSA key is not "compatible": no tile recommends DSA.
  ResolvedKeyGenProfile rsa;
  rsa.profile.name = u"RSA"_s;
  rsa.primary = Find(u"rsa2048"_s, u"RSA"_s, PrimaryAlgos());
  ResolvedKeyGenProfile dsa;
  dsa.profile.name = u"DSA"_s;
  dsa.primary = Find(u"dsa3072"_s, u"DSA"_s, PrimaryAlgos());
  ASSERT_GT(dsa.primary.KeyLength(), rsa.primary.KeyLength());

  const auto featured = UI::FeaturedKeyGenProfiles({dsa, rsa});
  ASSERT_EQ(featured.size(), 1);
  EXPECT_EQ(featured.at(0).role, UI::KeyGenTileRole::kCompatibility);
  EXPECT_EQ(featured.at(0).index, 1);

  EXPECT_TRUE(UI::FeaturedKeyGenProfiles({dsa}).isEmpty());
}

TEST(KeyGenerateSummaryTest, AnEngineWithoutARoleShowsNoTileForIt) {
  // Without hybrids, there is nothing to call hybrid encryption.
  const auto classical = ResolveKeyGenProfiles(
      MakeDefaultKeyGenProfiles(), KeyGenerateInfo::kPrimaryKeyAlgos,
      KeyGenerateInfo::kSubKeyAlgos, NoPairings);
  for (const auto& f : UI::FeaturedKeyGenProfiles(classical)) {
    EXPECT_NE(f.role, UI::KeyGenTileRole::kHybridEncryption);
  }
}

TEST(KeyGenerateSummaryTest, ATileShowsTheProfileChosenForIt) {
  using UI::KeyGenTileRole;
  const auto offered = ResolveKeyGenProfiles(
      MakeDefaultKeyGenProfiles(), PrimaryAlgos(), SubkeyAlgos(), AllPairings);
  const auto name_of = [&offered](const QString& primary) {
    for (const auto& r : offered) {
      if (r.primary.Id() == primary && !r.post_quantum) return r.profile.name;
    }
    return QString();
  };

  // Matched as the settings match names, ignoring case.
  const QMap<KeyGenTileRole, QString> chosen{
      {KeyGenTileRole::kModern, name_of(u"nistp384"_s)},
      {KeyGenTileRole::kCompatibility, name_of(u"rsa3072"_s).toUpper()},
  };
  const auto featured = UI::FeaturedKeyGenProfiles(offered, chosen);
  ASSERT_EQ(featured.size(), 3);
  EXPECT_EQ(offered.at(featured.at(0).index).primary.Id(), u"nistp384"_s);
  EXPECT_EQ(offered.at(featured.at(1).index).primary.Id(), u"rsa3072"_s);
  // Nothing chosen: the automatic choice.
  EXPECT_EQ(featured.at(2).role, KeyGenTileRole::kHybridEncryption);
  EXPECT_EQ(offered.at(featured.at(2).index).primary.Id(), u"ed448"_s);
}

TEST(KeyGenerateSummaryTest, AChoiceThatIsGoneOrOfAnotherKindIsIgnored) {
  using UI::KeyGenTileRole;
  const auto offered = ResolveKeyGenProfiles(
      MakeDefaultKeyGenProfiles(), PrimaryAlgos(), SubkeyAlgos(), AllPairings);
  QString rsa;
  for (const auto& r : offered) {
    if (r.primary.Id() == u"rsa3072"_s) rsa = r.profile.name;
  }
  ASSERT_FALSE(rsa.isEmpty());

  // RSA is not modern, and a deleted or hidden profile is not offered: each
  // tile shows what it would have without the choice.
  const QMap<KeyGenTileRole, QString> chosen{
      {KeyGenTileRole::kModern, rsa},
      {KeyGenTileRole::kCompatibility, u"Gone"_s},
  };
  const auto automatic = UI::FeaturedKeyGenProfiles(offered);
  const auto featured = UI::FeaturedKeyGenProfiles(offered, chosen);
  ASSERT_EQ(featured.size(), automatic.size());
  for (int i = 0; i < featured.size(); ++i) {
    EXPECT_EQ(featured.at(i).role, automatic.at(i).role);
    EXPECT_EQ(featured.at(i).index, automatic.at(i).index);
  }
  for (const auto role : kKeyGenTileRoles) {
    EXPECT_FALSE(UI::KeyGenTileRequirement(role).isEmpty());
  }
}

TEST(KeyGenerateSummaryTest, AProfileIsDescribedWhateverTheEngine) {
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

  const auto all = UI::DescribeKeyGenProfileFacts(modern, PrimaryAlgos(),
                                                  SubkeyAlgos(), AllPairings);
  EXPECT_EQ(all.signing, u"Ed25519"_s);
  EXPECT_EQ(all.encryption, u"X25519"_s);
  EXPECT_EQ(all.algorithms, u"Ed25519 \u00b7 X25519"_s);
  EXPECT_FALSE(all.validity.isEmpty());
  EXPECT_TRUE(all.missing.isEmpty());

  // A primary key that encrypts says so, rather than "None".
  const auto rsa_facts = UI::DescribeKeyGenProfileFacts(
      rsa, PrimaryAlgos(), SubkeyAlgos(), AllPairings);
  EXPECT_TRUE(rsa_facts.encryption.contains(u"RSA-4096"_s))
      << rsa_facts.encryption.toStdString();

  // An engine without hybrids names exactly what it lacks, and still says
  // what the profile is.
  const auto lacking =
      UI::DescribeKeyGenProfileFacts(hybrid, KeyGenerateInfo::kPrimaryKeyAlgos,
                                     KeyGenerateInfo::kSubKeyAlgos, NoPairings);
  EXPECT_EQ(lacking.encryption, u"ML-KEM-768 + X25519"_s);
  EXPECT_EQ(lacking.missing, QStringList{u"ML-KEM-768"_s});

  // Lifetimes that differ are both given.
  auto split = modern;
  split.s_key_validity = u"1y"_s;
  EXPECT_NE(UI::DescribeKeyGenProfileFacts(split, PrimaryAlgos(), SubkeyAlgos(),
                                           AllPairings)
                .validity,
            all.validity);
}

TEST(KeyGenerateSummaryTest, AlgorithmsGoByTheirOwnNames) {
  const auto none = KeyGenerateInfo::kNoneAlgo;
  EXPECT_EQ(
      UI::DescribeKeyAlgo(Find(u"ed25519"_s, u"EdDSA"_s, PrimaryAlgos()), none),
      u"Ed25519"_s);
  EXPECT_EQ(
      UI::DescribeKeyAlgo(Find(u"cv25519"_s, u"ECDH"_s, SubkeyAlgos()), none),
      u"X25519"_s);
  EXPECT_EQ(
      UI::DescribeKeyAlgo(Find(u"rsa4096"_s, u"RSA"_s, PrimaryAlgos()), none),
      u"RSA-4096"_s);
  EXPECT_EQ(UI::DescribeKeyAlgo(
                Find(u"brainpoolp256r1"_s, u"ECDSA"_s, PrimaryAlgos()), none),
            u"Brainpool P-256"_s);
  EXPECT_EQ(UI::DescribeKeyAlgo(Find(u"ky768"_s, {}, SubkeyAlgos()),
                                Find(u"cv25519"_s, u"ECDH"_s, SubkeyAlgos())),
            u"ML-KEM-768 + X25519"_s);
  EXPECT_EQ(UI::DescribeKeyAlgo(none, none), QObject::tr("None"));
}

TEST(KeyGenerateSummaryTest, TheReviewNamesWhatIsAboutToBeMade) {
  KeyGenerateInfo key;
  key.SetName(u"Alex Doe"_s);
  key.SetAlgo(Find(u"ed25519"_s, u"EdDSA"_s, PrimaryAlgos()));
  key.SetNonPassPhrase(true);

  const auto rows = UI::KeyGenerateReviewRows(key, nullptr, {}, false, true);
  QStringList values;
  bool warned = false;
  for (const auto& row : rows) {
    values << row.value;
    if (row.danger) warned = true;
  }
  EXPECT_TRUE(values.contains(key.GetUserid()));
  EXPECT_TRUE(warned) << "a key without a passphrase must be called out";
}

TEST(KeyGenerateSummaryTest, TheReviewMarksA256BitCurve) {
  KeyGenerateInfo key;
  key.SetName(u"Alex Doe"_s);
  key.SetAlgo(Find(u"ed25519"_s, u"EdDSA"_s, PrimaryAlgos()));
  auto subkey = QSharedPointer<KeyGenerateInfo>::create(true);
  subkey->SetAlgo(Find(u"x448"_s, u"ECDH"_s, SubkeyAlgos()));

  const auto marked = [](const QList<UI::MetaListRow>& rows,
                         const QString& caption) {
    for (const auto& row : rows) {
      if (row.caption != caption) continue;
      return row.degraded && row.detail == Curve256Warning();
    }
    ADD_FAILURE() << "no row " << caption.toStdString();
    return false;
  };

  auto rows = UI::KeyGenerateReviewRows(key, subkey, {}, false, true);
  EXPECT_TRUE(marked(rows, QObject::tr("Primary key")));
  EXPECT_FALSE(marked(rows, QObject::tr("Subkey")));

  key.SetAlgo(Find(u"ed448"_s, u"EdDSA"_s, PrimaryAlgos()));
  subkey->SetAlgo(Find(u"cv25519"_s, u"ECDH"_s, SubkeyAlgos()));
  rows = UI::KeyGenerateReviewRows(key, subkey, {}, false, true);
  EXPECT_FALSE(marked(rows, QObject::tr("Primary key")));
  EXPECT_TRUE(marked(rows, QObject::tr("Subkey")));
}

TEST(KeyGenerateHelperTest, AlgorithmListsNameEachEntryOnce) {
  // Widgets belong to the GUI thread; the test body does not run there.
  QStringList labels;
  RunOnMainThread([&labels]() {
    QComboBox combo;
    UI::PopulateAlgoComboBox(&combo, SubkeyAlgos());
    const auto* model = qobject_cast<QStandardItemModel*>(combo.model());
    for (int i = 0; i < combo.count(); ++i) {
      const auto* item = model != nullptr ? model->item(i) : nullptr;
      if (item != nullptr && !item->flags().testFlag(Qt::ItemIsSelectable)) {
        continue;  // a section header
      }
      labels << combo.itemText(i);
    }
  });

  ASSERT_FALSE(labels.isEmpty());
  EXPECT_EQ(QSet<QString>(labels.cbegin(), labels.cend()).size(), labels.size())
      << labels.join(u", "_s).toStdString();
  // The names they go by, without the family label said twice.
  EXPECT_TRUE(labels.contains(u"X25519"_s));
  EXPECT_TRUE(labels.contains(u"Ed25519"_s));
  EXPECT_TRUE(labels.contains(u"RSA"_s));
  EXPECT_FALSE(labels.contains(u"RSA (RSA)"_s));
}

// "Custom date" starts where the list was, never at its minimum (which made
// a one-day key); after "never" there is no date, and two years is offered.
TEST(KeyGenerateSummaryTest, ACustomExpiryStartsWhereTheListWas) {
  const auto now = QDateTime(QDate(2026, 3, 1), QTime(12, 0), QTimeZone::UTC);
  using UI::ExpiryPicker;
  EXPECT_EQ(ExpiryPicker::CustomStartFor(u"2y"_s, now), now.addYears(2));
  EXPECT_EQ(ExpiryPicker::CustomStartFor(u"90d"_s, now).date(),
            now.addDays(90).date());
  EXPECT_EQ(ExpiryPicker::CustomStartFor(u"forever"_s, now), now.addYears(2));
  EXPECT_EQ(ExpiryPicker::CustomStartFor({}, now), now.addYears(2));
}

}  // namespace GpgFrontend::Test
