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

// The words and rules both interfaces show about a key, judged on keys made
// from plain metadata: no engine, no keyring.

#include <gtest/gtest.h>

#include "SmartCardEngineScope.h"
#include "core/model/GpgKey.h"
#include "core/model/GpgKeyGroup.h"
#include "core/model/GpgSubKey.h"
#include "core/utils/GpgUtils.h"
#include "shell/models/GpgKeyTreeModel.h"
#include "shell/models/KeyDatabaseSettingsModel.h"
#include "shell/present/KeyPresentation.h"
#include "shell/present/KeyStatus.h"
#include "shell/rules/PassphraseEntryRules.h"
#include "shell/rules/RecipientRules.h"

namespace GpgFrontend::Test {

namespace {

using Shell::CapabilityLetters;
using Shell::CapabilityWords;
using Shell::CheckOwnKeyChange;
using Shell::DescribeKeyDeletion;
using Shell::DescribeOwnKeyChange;
using Shell::ExpiryOrNull;
using Shell::FingerprintGroups;
using Shell::FormatFingerprint;
using Shell::IsSecondaryUserId;
using Shell::KeyCapabilitiesOf;
using Shell::KeyDeletionFacts;
using Shell::KeyIdOfFingerprint;
using Shell::KeySecretStateOf;
using Shell::KeyTypeMark;
using Shell::OwnKeyChange;
using Shell::SubkeyPositions;

/// A user ID from its parts: its constructors live in gf_core, unexported.
auto UserId(const QString& name, const QString& email) -> GFUserId {
  GFUserId uid;
  uid.name = name;
  uid.email = email;
  uid.is_primary = true;
  return uid;
}

constexpr auto kPrimaryFpr = "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA";

auto Part(const QString& fpr, bool certify, bool sign, bool encrypt,
          bool secret) -> GFSubKeyMetadata {
  GFSubKeyMetadata part;
  part.fpr = fpr;
  part.key_id = fpr.right(16);
  part.can_certify = certify;
  part.can_sign = sign;
  part.can_encrypt = encrypt;
  part.has_secret = secret;
  return part;
}

/// Someone else's key: a certify-and-sign primary and an encryption subkey,
/// no secret anywhere.
auto PublicKeyMeta() -> GFKeyMetadata {
  GFKeyMetadata meta;
  meta.fpr = QString::fromLatin1(kPrimaryFpr);
  meta.key_id = meta.fpr.right(16);
  meta.key_ver = 4;
  meta.user_ids.append(UserId(u"Ann"_s, u"ann@example.org"_s));
  meta.subkeys = {
      Part(meta.fpr, true, true, false, false),
      Part(u"BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB"_s, false, false, true,
           false),
  };
  return meta;
}

auto KeyOf(const GFKeyMetadata& meta) -> GpgKeyPtr {
  return QSharedPointer<GpgKey>::create(meta);
}

}  // namespace

TEST(ShellKeyPresentationTest, NeverExpiringIsNoDate) {
  EXPECT_TRUE(ExpiryOrNull(QDateTime::fromSecsSinceEpoch(0)).isNull());
  EXPECT_TRUE(ExpiryOrNull(QDateTime()).isNull());
  const auto when = QDateTime(QDate(2030, 1, 2), QTime(3, 4), QTimeZone::UTC);
  EXPECT_EQ(ExpiryOrNull(when), when);

  // A subkey the engines give 0 for was shown "valid until 1970-01-01".
  auto meta = PublicKeyMeta();
  const auto key = KeyOf(meta);
  for (const auto& part : key->SubKeys()) {
    EXPECT_TRUE(ExpiryOrNull(&part).isNull());
  }
  meta.subkeys[1].expires_at = when.toSecsSinceEpoch();
  EXPECT_EQ(ExpiryOrNull(&KeyOf(meta)->SubKeys().at(1)), when);
  EXPECT_TRUE(
      ExpiryOrNull(static_cast<const GpgAbstractKey*>(nullptr)).isNull());
}

// IsKeyNeverExpires tested == 0 and ExpiryOrNull <= 0: a key with a negative
// timestamp was "never expires" in one place and dated 1969 in the other.
TEST(ShellKeyPresentationTest, NeverExpiringMeansOneThing) {
  auto meta = PublicKeyMeta();
  for (const qint64 never : {qint64{0}, qint64{-1}}) {
    meta.expires_at = never;
    const auto key = KeyOf(meta);
    EXPECT_TRUE(IsKeyNeverExpires(key.get())) << never;
    EXPECT_TRUE(ExpiryOrNull(key.get()).isNull()) << never;
  }

  const auto when = QDateTime(QDate(2030, 1, 2), QTime(3, 4), QTimeZone::UTC);
  meta.expires_at = when.toSecsSinceEpoch();
  const auto dated = KeyOf(meta);
  EXPECT_FALSE(IsKeyNeverExpires(dated.get()));
  EXPECT_EQ(ExpiryOrNull(dated.get()), when);
  EXPECT_TRUE(IsKeyNeverExpires(nullptr));
}

// The key's own getters ask what this device can do; someone else's key read
// as encrypt-only on the phone and "CES" on the desktop.
TEST(ShellKeyPresentationTest, CapabilitiesAreWhatTheUsablePartsCanDo) {
  auto meta = PublicKeyMeta();
  const auto key = KeyOf(meta);
  const auto caps = KeyCapabilitiesOf(key.get());
  EXPECT_EQ(CapabilityLetters(caps), u"CES"_s);
  EXPECT_EQ(CapabilityWords(caps),
            (QStringList{u"Certify"_s, u"Encrypt"_s, u"Sign"_s}));

  // A revoked subkey does nothing; a revoked key nothing at all.
  meta.subkeys[1].is_revoked = true;
  EXPECT_EQ(CapabilityLetters(KeyCapabilitiesOf(KeyOf(meta).get())), u"CS"_s);
  meta.is_revoked = true;
  EXPECT_TRUE(KeyCapabilitiesOf(KeyOf(meta).get()).None());

  // An ADSK re-encrypts; it is not the owner's own encryption key.
  auto adsk_meta = PublicKeyMeta();
  adsk_meta.subkeys[1].can_encrypt = false;
  adsk_meta.subkeys[1].can_renc = true;
  EXPECT_EQ(CapabilityLetters(KeyCapabilitiesOf(KeyOf(adsk_meta).get())),
            u"CSR"_s);

  // A subkey answers for itself; a group encrypts.
  const auto parts = KeyOf(PublicKeyMeta())->SubKeys();
  EXPECT_EQ(CapabilityLetters(KeyCapabilitiesOf(&parts.at(1))), u"E"_s);
  GpgKeyGroup group(u"Team"_s, {}, {}, {});
  EXPECT_EQ(CapabilityLetters(KeyCapabilitiesOf(&group)), u"E"_s);
  EXPECT_TRUE(KeyCapabilitiesOf(nullptr).None());
}

TEST(ShellKeyPresentationTest, FingerprintsAreGroupedAsGnuPGPrintsThem) {
  const auto v4 = u"0123456789ABCDEF0123456789ABCDEF01234567"_s;
  EXPECT_EQ(FingerprintGroups(v4).size(), 10);
  EXPECT_EQ(FingerprintGroups(v4).front(), u"0123"_s);
  EXPECT_EQ(FormatFingerprint(u"0123 4567 89AB CDEF 0123  4567 89AB CDEF "
                              "0123 4567"_s),
            u"0123 4567 89AB CDEF 0123 4567 89AB CDEF 0123 4567"_s);

  const auto v6 = QString(64, QLatin1Char('A'));
  const auto groups = FingerprintGroups(v6);
  ASSERT_EQ(groups.size(), 13);
  EXPECT_EQ(groups.front().size(), 5);
  EXPECT_EQ(groups.back().size(), 4);
  EXPECT_TRUE(FingerprintGroups({}).isEmpty());
}

TEST(ShellKeyPresentationTest, AKeyIdIsTakenFromWhereTheVersionPutsIt) {
  // v4: the low 64 bits, the end of the fingerprint.
  EXPECT_EQ(KeyIdOfFingerprint(u"0123456789ABCDEF0123456789ABCDEF01234567"_s),
            u"89ABCDEF01234567"_s);
  // v6: the high 64 bits, the start.
  const auto v6 =
      u"2AF4BAD3BE19D8FA33AFDA4472A5BA339C93622CA315EB0BD7A2644DBEECD6E0"_s;
  EXPECT_EQ(KeyIdOfFingerprint(v6), u"2AF4BAD3BE19D8FA"_s);
  // As printed, in groups.
  EXPECT_EQ(KeyIdOfFingerprint(FormatFingerprint(v6)), u"2AF4BAD3BE19D8FA"_s);
  // Neither length: kept, spaces dropped.
  EXPECT_EQ(KeyIdOfFingerprint(u"AB CD"_s), u"ABCD"_s);
  EXPECT_TRUE(KeyIdOfFingerprint({}).isEmpty());
}

// The desktop let a key with its primary secret offline, or a revoked one,
// have its expiry changed; the phone did not.
TEST(ShellKeyPresentationTest, OnlyAnOwnKeyWithItsPrimarySecretIsChanged) {
  auto meta = PublicKeyMeta();
  EXPECT_EQ(CheckOwnKeyChange(KeyOf(meta).get()), OwnKeyChange::kNotOwn);

  meta.has_secret = true;
  meta.subkeys[1].has_secret = true;
  EXPECT_EQ(CheckOwnKeyChange(KeyOf(meta).get()),
            OwnKeyChange::kPrimaryOffline);

  meta.subkeys[0].has_secret = true;
  EXPECT_EQ(CheckOwnKeyChange(KeyOf(meta).get()), OwnKeyChange::kAllowed);
  EXPECT_TRUE(DescribeOwnKeyChange(OwnKeyChange::kAllowed).isEmpty());

  // On a smart card that only signs: said, as the key does have its secret.
  meta.subkeys[0].is_card_key = true;
  meta.primary_has_secret = false;
  EXPECT_EQ(CheckOwnKeyChange(KeyOf(meta).get()), OwnKeyChange::kPrimaryOnCard);
  // GnuPG certifies with the card as well, if cards are its to use.
  meta.primary_has_secret = true;
  if (CanChooseSmartCardEngine()) {
    EXPECT_EQ(CheckOwnKeyChange(KeyOf(meta).get()), OwnKeyChange::kAllowed);
    const SmartCardEngineScope engine(OpenPGPEngine::kRPGP);
    EXPECT_EQ(CheckOwnKeyChange(KeyOf(meta).get()),
              OwnKeyChange::kCardsElsewhere);
    EXPECT_FALSE(DescribeOwnKeyChange(OwnKeyChange::kCardsElsewhere).isEmpty());
    // A card with only a subkey certifies nothing.
    meta.subkeys[0].is_card_key = false;
    meta.subkeys[1].is_card_key = true;
    EXPECT_EQ(CheckOwnKeyChange(KeyOf(meta).get()), OwnKeyChange::kAllowed);
    meta.subkeys[1].is_card_key = false;
  }
  meta.subkeys[0].is_card_key = false;

  meta.is_revoked = true;
  EXPECT_EQ(CheckOwnKeyChange(KeyOf(meta).get()), OwnKeyChange::kRevoked);

  GpgKeyGroup group(u"Team"_s, {}, {}, {});
  EXPECT_EQ(CheckOwnKeyChange(&group), OwnKeyChange::kNotAKey);
  EXPECT_EQ(CheckOwnKeyChange(nullptr), OwnKeyChange::kNotAKey);
  for (const auto change :
       {OwnKeyChange::kNotAKey, OwnKeyChange::kNotOwn,
        OwnKeyChange::kPrimaryOffline, OwnKeyChange::kPrimaryOnCard,
        OwnKeyChange::kRevoked}) {
    EXPECT_FALSE(DescribeOwnKeyChange(change).isEmpty());
  }
}

// Both interfaces offer a change only where the key may be changed at all;
// the engine is not asked then.
TEST(ShellKeyPresentationTest, AKeyThatMayNotBeChangedOffersNoChange) {
  const auto none = [](const Shell::KeyEditCapabilities& c) {
    return !(c.add_subkey || c.set_expiration || c.revoke_subkey ||
             c.delete_subkey || c.change_passphrase || c.revoke_key ||
             c.save_revocation || c.add_uid || c.set_primary_uid ||
             c.revoke_uid || c.delete_uid);
  };
  auto offline = PublicKeyMeta();
  offline.has_secret = true;
  offline.subkeys[1].has_secret = true;
  auto revoked = PublicKeyMeta();
  revoked.has_secret = true;
  revoked.subkeys[0].has_secret = true;
  revoked.is_revoked = true;
  auto on_card = PublicKeyMeta();
  on_card.has_secret = true;
  on_card.primary_has_secret = false;
  on_card.subkeys[0].has_secret = true;
  on_card.subkeys[0].is_card_key = true;
  for (const auto& meta : {PublicKeyMeta(), offline, revoked, on_card}) {
    EXPECT_TRUE(none(Shell::KeyEditCapabilitiesOf(KeyOf(meta).get(), 0)));
  }
  GpgKeyGroup group(u"Team"_s, {}, {}, {});
  EXPECT_TRUE(none(Shell::KeyEditCapabilitiesOf(&group, 0)));
  EXPECT_TRUE(none(Shell::KeyEditCapabilitiesOf(nullptr, 0)));
}

// The desktop's confirmation said nothing of the secret key going too, and
// left out keys it could not read.
TEST(ShellKeyPresentationTest, DeletingAnOwnKeyWarnsOfTheSecret) {
  const auto public_only = DescribeKeyDeletion({{u"Bob"_s, false, false}});
  EXPECT_FALSE(public_only.removes_secret);
  EXPECT_EQ(public_only.question, u"Delete this key?"_s);
  EXPECT_EQ(public_only.keys, QStringList{u"Bob"_s});
  EXPECT_TRUE(public_only.consequence.contains(u"import it again"_s));

  const auto own = DescribeKeyDeletion(
      {{u"Ann <ann@example.org>"_s, true, false}, {u"Bob"_s, false, false}});
  EXPECT_TRUE(own.removes_secret);
  EXPECT_EQ(own.keys.size(), 2);
  EXPECT_TRUE(own.consequence.contains(u"secret"_s))
      << own.consequence.toStdString();
  EXPECT_TRUE(own.consequence.contains(u"cannot be undone"_s));

  const auto groups = DescribeKeyDeletion({{u"Team"_s, false, true}});
  EXPECT_TRUE(groups.consequence.contains(u"stay"_s));
  EXPECT_TRUE(DescribeKeyDeletion({}).question.isEmpty());

  // Read off keys: every one, whatever its state.
  auto meta = PublicKeyMeta();
  meta.has_secret = true;
  const auto facts =
      Shell::KeyDeletionFactsOf({KeyOf(meta), nullptr, KeyOf(PublicKeyMeta())});
  ASSERT_EQ(facts.size(), 2);
  EXPECT_TRUE(facts.at(0).secret);
  EXPECT_EQ(facts.at(0).label, u"Ann <ann@example.org>"_s);
  EXPECT_FALSE(facts.at(1).secret);
}

TEST(ShellKeyPresentationTest, ErrorsAreToldInPlainWords) {
  EXPECT_EQ(Shell::DescribeErrorForPeople(
                GFError::Application(GFErrorCode::kBAD_PASSPHRASE))
                .reason,
            u"bad_passphrase"_s);
  EXPECT_EQ(Shell::DescribeErrorForPeople(
                GFError::Application(GFErrorCode::kCANCELED))
                .reason,
            u"cancelled"_s);
  EXPECT_EQ(Shell::DescribeErrorForPeople(
                GFError::Application(GFErrorCode::kINVALID_ARGUMENT))
                .reason,
            u"invalid"_s);
  // Success with nothing to show for it is still a failure.
  const auto ok = Shell::DescribeErrorForPeople(GFError{});
  EXPECT_EQ(ok.reason, u"failed"_s);
  EXPECT_FALSE(ok.text.isEmpty());
}

// One classing of failures for every interface: a passphrase that could not
// be accepted is not a wrong one, in an operation's report or a key sheet.
TEST(ShellKeyPresentationTest, FailuresAreClassedOnce) {
  const auto kind = [](GFErrorCode code) {
    return Shell::FailureKindOf(GFError::Application(code));
  };
  EXPECT_EQ(kind(GFErrorCode::kBAD_PASSPHRASE), u"bad_passphrase"_s);
  EXPECT_EQ(kind(GFErrorCode::kNO_PASSPHRASE), u"no_passphrase"_s);
  EXPECT_EQ(kind(GFErrorCode::kUNUSABLE_SECRET_KEY), u"no_secret_key"_s);
  EXPECT_EQ(kind(GFErrorCode::kBAD_ARMOR), u"not_openpgp"_s);
  EXPECT_TRUE(kind(GFErrorCode::kINVALID_PASSPHRASE).isEmpty());
  EXPECT_TRUE(kind(GFErrorCode::kGENERAL).isEmpty());

  // A key sheet says the same kinds.
  for (const auto code :
       {GFErrorCode::kBAD_PASSPHRASE, GFErrorCode::kNO_PASSPHRASE}) {
    EXPECT_EQ(Shell::DescribeErrorForPeople(GFError::Application(code)).reason,
              kind(code));
  }
  EXPECT_EQ(Shell::DescribeErrorForPeople(
                GFError::Application(GFErrorCode::kINVALID_PASSPHRASE))
                .reason,
            u"failed"_s);
}

// GnuPG has numbers for both that mean something else to it: a file in use,
// and a card daemon that is not installed.
TEST(ShellKeyPresentationTest, GnuPGsOwnErrorsAreNotBlamedOnACard) {
  const auto kind = [](GFErrorCode code) {
    return Shell::FailureKindOf({code, GFErrorOrigin::kGNUPG, 0});
  };
  EXPECT_TRUE(kind(GFErrorCode::kCARD_BUSY).isEmpty());
  EXPECT_EQ(kind(GFErrorCode::kNO_CARD), u"no_card"_s);
  if (!CanChooseSmartCardEngine()) GTEST_SKIP() << "only one engine here";
  {
    const SmartCardEngineScope engine(OpenPGPEngine::kGNUPG);
    EXPECT_TRUE(kind(GFErrorCode::kCARD_DISABLED).isEmpty());
  }
  // Refused by us, as the user gave the cards to the other engine.
  const SmartCardEngineScope engine(OpenPGPEngine::kRPGP);
  EXPECT_EQ(kind(GFErrorCode::kCARD_DISABLED), u"card_disabled"_s);
  EXPECT_EQ(
      DescribeGFError({GFErrorCode::kCARD_DISABLED, GFErrorOrigin::kGNUPG, 0}),
      GpgErrorDesc(
          u"GpgFrontend"_s,
          DescribeGFError(GFError::Application(GFErrorCode::kCARD_DISABLED))
              .second));
}

// Every kind FailureKindOf() names has a sentence; nothing else has one.
TEST(ShellKeyPresentationTest, EveryFailureKindIsExplained) {
  for (const auto code :
       {GFErrorCode::kNO_SECRET_KEY,  GFErrorCode::kNO_PUBLIC_KEY,
        GFErrorCode::kNO_KEY,         GFErrorCode::kBAD_PASSPHRASE,
        GFErrorCode::kNO_PASSPHRASE,  GFErrorCode::kBAD_ARMOR,
        GFErrorCode::kBAD_DATA,       GFErrorCode::kDECRYPT_FAILED,
        GFErrorCode::kBAD_SIGNATURE,  GFErrorCode::kKEY_EXPIRED,
        GFErrorCode::kKEY_REVOKED,    GFErrorCode::kUNSUPPORTED_ALGORITHM,
        GFErrorCode::kNO_CARD,        GFErrorCode::kCARD_REMOVED,
        GFErrorCode::kWRONG_CARD,     GFErrorCode::kCARD_BUSY,
        GFErrorCode::kCARD_WRONG_PIN, GFErrorCode::kCARD_PIN_BLOCKED,
        GFErrorCode::kCARD_FAILED,    GFErrorCode::kCARD_DISABLED}) {
    const auto kind = Shell::FailureKindOf(GFError::Application(code));
    ASSERT_FALSE(kind.isEmpty()) << static_cast<int>(code);
    EXPECT_FALSE(Shell::FailureExplanation(kind).isEmpty())
        << kind.toStdString();
  }
  EXPECT_TRUE(Shell::FailureExplanation({}).isEmpty());
  EXPECT_TRUE(Shell::FailureExplanation(u"no_such_kind"_s).isEmpty());
}

// A GnuPG stub primary or a public-only subkey was offered for signing and
// failed when used.
TEST(ShellKeyPresentationTest, OnlySubkeysWithTheirSecretHereSign) {
  auto meta = PublicKeyMeta();
  meta.has_secret = true;
  meta.subkeys.append(Part(u"CCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCC"_s, false,
                           true, false, true));
  auto disabled = Part(u"DDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDD"_s, false,
                       true, false, true);
  disabled.is_disabled = true;
  meta.subkeys.append(disabled);

  const auto key = KeyOf(meta);
  const auto signing = UsableSigningSubkeys(key);
  ASSERT_EQ(signing.size(), 1);
  EXPECT_EQ(signing.front().Fingerprint(),
            u"CCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCC"_s);
  EXPECT_FALSE(HasAmbiguousSigningSubkey({key}));

  // Encrypting needs no secret.
  EXPECT_EQ(UsableEncryptionSubkeys(KeyOf(PublicKeyMeta())).size(), 1);
}

// rPGP imports keys without any user ID; the picker took the first of none.
TEST(ShellKeyPresentationTest, AKeyWithoutUserIdsGetsARow) {
  auto meta = PublicKeyMeta();
  meta.user_ids.clear();
  GpgKeyTreeModel model(4099, {KeyOf(meta)},
                        [](GpgAbstractKey*) { return true; });
  ASSERT_EQ(model.rowCount({}), 1);
  const auto row = model.index(0, 0, {});
  EXPECT_EQ(model.rowCount(row), 1) << "the encryption subkey";
  EXPECT_TRUE(
      model.data(model.index(0, 2, {}), Qt::DisplayRole).toString().isEmpty());

  // What the key can do, though none of its secret is here.
  EXPECT_EQ(model.data(model.index(0, 4, {}), Qt::DisplayRole).toString(),
            u"CES"_s);

  // A checked key outlives the model it was checked in.
  ASSERT_TRUE(model.setData(row, Qt::Checked, Qt::CheckStateRole));
  auto checked = model.GetAllCheckedKeys();
  ASSERT_EQ(checked.size(), 1);
  EXPECT_EQ(checked.front()->Fingerprint(), QString::fromLatin1(kPrimaryFpr));
}

// A subkey that can certify was labelled "primary", beside the real primary.
TEST(ShellKeyPresentationTest, EverySubkeyRowSaysSub) {
  auto meta = PublicKeyMeta();
  meta.subkeys.append(Part(u"CCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCC"_s, true,
                           false, false, false));
  GpgKeyTreeModel model(4099, {KeyOf(meta)},
                        [](GpgAbstractKey*) { return true; });
  const auto row = model.index(0, 0, {});
  ASSERT_EQ(model.rowCount(row), 2);
  for (int i = 0; i < 2; ++i) {
    EXPECT_EQ(model.data(model.index(i, 1, row), Qt::DisplayRole).toString(),
              u"sub"_s)
        << i;
  }
}

// How much of a key's secret is here was worked out by the desktop's table,
// its tree and the phone each on its own. One reading now; each keeps its
// notation (the phone's "sec>" is for a primary on a card, the desktop's "^"
// for any part on one).
TEST(ShellKeyPresentationTest, TheSecretStateIsReadOnce) {
  auto meta = PublicKeyMeta();
  const auto public_only = KeySecretStateOf(KeyOf(meta).get());
  EXPECT_FALSE(public_only.secret);
  EXPECT_EQ(KeyTypeMark(public_only), u"pub"_s);

  meta.has_secret = true;
  meta.subkeys[0].has_secret = true;
  meta.subkeys[1].has_secret = true;
  const auto full = KeySecretStateOf(KeyOf(meta).get());
  EXPECT_TRUE(full.secret);
  EXPECT_TRUE(full.primary_secret);
  EXPECT_FALSE(full.any_on_card);
  EXPECT_EQ(KeyTypeMark(full), u"pub/sec"_s);

  meta.subkeys[1].is_card_key = true;
  const auto subkey_on_card = KeySecretStateOf(KeyOf(meta).get());
  EXPECT_FALSE(subkey_on_card.primary_on_card);
  EXPECT_TRUE(subkey_on_card.any_on_card);
  EXPECT_EQ(KeyTypeMark(subkey_on_card), u"pub/sec^"_s);

  meta.subkeys[0].is_card_key = true;
  EXPECT_TRUE(KeySecretStateOf(KeyOf(meta).get()).primary_on_card);

  // Also where the engine cannot certify with the card: it is not missing.
  meta.primary_has_secret = false;
  const auto primary_on_card = KeySecretStateOf(KeyOf(meta).get());
  EXPECT_TRUE(primary_on_card.primary_secret);
  EXPECT_TRUE(primary_on_card.primary_on_card);
  EXPECT_EQ(KeyTypeMark(primary_on_card), u"pub/sec^"_s);
  EXPECT_FALSE(MatchesBuiltinKeyCategory(BuiltinKeyCategory::kNoPrimaryKey,
                                         KeyOf(meta).get()));
  meta.primary_has_secret = true;

  meta.subkeys[0].is_card_key = false;
  meta.subkeys[0].has_secret = false;
  const auto offline = KeySecretStateOf(KeyOf(meta).get());
  EXPECT_FALSE(offline.primary_secret);
  EXPECT_FALSE(offline.primary_on_card);
  EXPECT_EQ(KeyTypeMark(offline), u"pub/sec#^"_s);

  // The tree shows the same mark.
  GpgKeyTreeModel model(4099, {KeyOf(meta)},
                        [](GpgAbstractKey*) { return true; });
  EXPECT_EQ(model.data(model.index(0, 1, {}), Qt::DisplayRole).toString(),
            u"pub/sec#^"_s);

  EXPECT_FALSE(KeySecretStateOf(nullptr).secret);
}

TEST(ShellKeyPresentationTest, ARowThatCannotBeCheckedStaysUnchecked) {
  GpgKeyTreeModel model(4099, {KeyOf(PublicKeyMeta())},
                        [](GpgAbstractKey*) { return false; });
  const auto row = model.index(0, 0, {});
  EXPECT_FALSE(model.setData(row, Qt::Checked, Qt::CheckStateRole));
  EXPECT_TRUE(model.GetAllCheckedKeys().isEmpty());
}

// A picker rebuilt its model on every key refresh, and the user's checks
// went with the old one. They are carried by kind and ID, and only onto rows
// that may still be checked.
TEST(ShellKeyPresentationTest, ChecksOutliveARebuiltModel) {
  const auto anyone = [](GpgAbstractKey*) { return true; };
  GpgKeyTreeModel before(4099, {KeyOf(PublicKeyMeta())}, anyone);
  const auto row = before.index(0, 0, {});
  ASSERT_EQ(before.rowCount(row), 1);
  ASSERT_TRUE(before.setData(row, Qt::Checked, Qt::CheckStateRole));
  ASSERT_TRUE(
      before.setData(before.index(0, 0, row), Qt::Checked, Qt::CheckStateRole));
  const auto checked = before.GetAllCheckedKeys();
  ASSERT_EQ(checked.size(), 2);

  GpgKeyTreeModel after(4099, {KeyOf(PublicKeyMeta())}, anyone);
  after.RestoreCheckedKeys(checked);
  EXPECT_EQ(after.GetAllCheckedKeys().size(), 2);
  const auto subkeys = after.GetAllCheckedSubKey();
  ASSERT_EQ(subkeys.size(), 1);
  EXPECT_EQ(subkeys.front().Fingerprint(),
            u"BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB"_s);

  // A subkey that may no longer be checked stays unchecked; its key does not.
  GpgKeyTreeModel keys_only(
      4099, {KeyOf(PublicKeyMeta())}, [](GpgAbstractKey* key) {
        return key->KeyType() != GpgAbstractKeyType::kGPG_SUBKEY;
      });
  keys_only.RestoreCheckedKeys(checked);
  const auto kept = keys_only.GetAllCheckedKeys();
  ASSERT_EQ(kept.size(), 1);
  EXPECT_EQ(kept.front()->KeyType(), GpgAbstractKeyType::kGPG_KEY);

  // A key that is gone leaves nothing checked.
  auto other = PublicKeyMeta();
  other.fpr = u"DDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDD"_s;
  other.key_id = other.fpr.right(16);
  other.subkeys = {Part(other.fpr, true, true, true, false)};
  GpgKeyTreeModel without(4099, {KeyOf(other)}, anyone);
  without.RestoreCheckedKeys(checked);
  EXPECT_TRUE(without.GetAllCheckedKeys().isEmpty());
}

TEST(ShellKeyPresentationTest, PassphraseStrengthPenalisesPatterns) {
  using Shell::CalculatePassphraseStrength;
  using Shell::PassphraseStrengthLevel;
  using Shell::PassphraseStrengthLevelOf;
  EXPECT_EQ(CalculatePassphraseStrength({}), 0);
  EXPECT_LT(CalculatePassphraseStrength(u"abcdefgh"_s),
            CalculatePassphraseStrength(u"qmzwkxpr"_s));
  EXPECT_LT(CalculatePassphraseStrength(u"aaaaaaaa"_s),
            CalculatePassphraseStrength(u"qmzwkxpr"_s));
  EXPECT_EQ(PassphraseStrengthLevelOf(
                CalculatePassphraseStrength(u"Tr0ub4dor&3-horse-Battery"_s)),
            PassphraseStrengthLevel::kStrong);
  EXPECT_EQ(PassphraseStrengthLevelOf(0), PassphraseStrengthLevel::kVeryWeak);
  EXPECT_EQ(Shell::PassphraseStrengthDescription(0), u"Very weak"_s);
  EXPECT_EQ(Shell::PassphraseStrengthColor(100), u"#43a047"_s);
}

// A database whose folder cannot be resolved is skipped when the list is
// opened; offering it as the default chose what would never be used.
TEST(ShellKeyPresentationTest, AnUnusableDatabaseIsNotOfferedAsDefault) {
  const auto db = [](const QString& id, const QString& path) {
    KeyDatabaseInfo info;
    info.id = id;
    info.name = id;
    info.kind = KeyDatabaseKind::kEXTERNAL;
    info.path = path;
    info.origin_path = path;
    info.backend_type = u"gnupg"_s;
    return info;
  };
  KeyDatabaseSettingsModel model;
  model.Load({db(u"id-here"_s, u"/somewhere"_s), db(u"id-usb"_s, u"/usb"_s),
              db(u"id-gone"_s, {})},
             {}, u"gnupg"_s);
  EXPECT_TRUE(model.CanUseAsDefault(u"id-usb"_s));
  EXPECT_FALSE(model.CanUseAsDefault(u"id-gone"_s));
  EXPECT_FALSE(model.UseAsDefault(u"id-gone"_s));
}

// The post-quantum mix rule was tested only on bools: a pinned subkey, a
// recipient with both kinds and a key group were not.
TEST(ShellKeyPresentationTest, ThePostQuantumMixIsJudgedOnRealSubkeys) {
  const auto recipient = [](const QString& fpr,
                            const QList<std::pair<QString, bool>>& subkeys) {
    GFKeyMetadata meta;
    meta.fpr = fpr;
    meta.key_id = fpr.right(16);
    meta.subkeys.append(Part(fpr, true, true, false, false));
    int n = 0;
    for (const auto& [algo, marked] : subkeys) {
      auto part =
          Part(fpr.left(39) + QString::number(n++), false, false, true, false);
      part.algo_string = algo;
      part.marked = marked;
      meta.subkeys.append(part);
    }
    return GpgAbstractKeyPtr(QSharedPointer<GpgKey>::create(meta));
  };
  const auto pq = recipient(QString(40, u'1'), {{u"ky768_cv25519"_s, false}});
  const auto classical = recipient(QString(40, u'2'), {{u"cv25519"_s, false}});
  const auto both = recipient(
      QString(40, u'3'), {{u"ky768_cv25519"_s, false}, {u"cv25519"_s, false}});
  const auto pinned_pq = recipient(
      QString(40, u'4'), {{u"ky768_cv25519"_s, true}, {u"cv25519"_s, false}});

  // Keys alone: nothing is looked up on the channel.
  const auto mixes = [](const GpgAbstractKeyPtrList& keys) {
    return RecipientsMixPostQuantumAndClassical(kGpgFrontendDefaultChannel,
                                                keys);
  };
  EXPECT_TRUE(mixes({pq, classical}));
  EXPECT_FALSE(mixes({pq}));
  // Both kinds count as classical: the engine may pick either.
  EXPECT_TRUE(mixes({pq, both}));
  EXPECT_FALSE(mixes({classical, both}));
  // A pinned subkey stands alone.
  EXPECT_FALSE(mixes({pq, pinned_pq}));
  EXPECT_TRUE(mixes({classical, pinned_pq}));
  // A key group's members are judged too: see
  // CoreRecipientMixIsReadFromKeyAlgoMetadataTest, which has real keys.
}

// The mix check kept its own copy of the usable-subkey rule, without the
// disabled check: a disabled classical subkey still counted as one the engine
// might use, and a post-quantum-only recipient read as mixed.
TEST(ShellKeyPresentationTest, ADisabledSubkeyIsNotCountedInTheMix) {
  const auto recipient = [](const QString& fpr, bool with_classical) {
    GFKeyMetadata meta;
    meta.fpr = fpr;
    meta.key_id = fpr.right(16);
    meta.subkeys.append(Part(fpr, true, true, false, false));
    auto pq = Part(fpr.left(39) + u"a"_s, false, false, true, false);
    pq.algo_string = u"ky768_cv25519"_s;
    meta.subkeys.append(pq);
    if (with_classical) {
      auto classical = Part(fpr.left(39) + u"b"_s, false, false, true, false);
      classical.algo_string = u"cv25519"_s;
      classical.is_disabled = true;
      meta.subkeys.append(classical);
    }
    return GpgAbstractKeyPtr(QSharedPointer<GpgKey>::create(meta));
  };

  EXPECT_FALSE(RecipientsMixPostQuantumAndClassical(
      kGpgFrontendDefaultChannel, {recipient(QString(40, u'5'), false),
                                   recipient(QString(40, u'6'), true)}));
}

// A subkey is named by its fingerprint until it is deleted or revoked, and
// its position is read from the key as it is then: a position taken from an
// older reading named the next subkey once one before it had gone.
TEST(ShellKeyPresentationTest, ASubkeyIsFoundWhereItIsNow) {
  constexpr auto kS1 = "1111111111111111111111111111111111111111";
  constexpr auto kS2 = "2222222222222222222222222222222222222222";
  constexpr auto kS3 = "3333333333333333333333333333333333333333";
  auto meta = PublicKeyMeta();
  meta.subkeys = {meta.subkeys.front(),
                  Part(QString::fromLatin1(kS1), false, false, true, false),
                  Part(QString::fromLatin1(kS2), false, true, false, false),
                  Part(QString::fromLatin1(kS3), false, false, true, false)};
  const auto before = KeyOf(meta);
  EXPECT_EQ(SubkeyPositions(*before, {QString::fromLatin1(kS2)}),
            QList<int>{2});

  // S1 deleted: S2 is now where S1 was.
  meta.subkeys.removeAt(1);
  const auto after = KeyOf(meta);
  EXPECT_EQ(SubkeyPositions(*after, {QString::fromLatin1(kS2)}), QList<int>{1});
  EXPECT_EQ(SubkeyPositions(*after, {QString::fromLatin1(kS3),
                                     QString::fromLatin1(kS2).toLower()}),
            (QList<int>{2, 1}))
      << "in the order asked, whatever the case of the fingerprint";
  EXPECT_EQ(SubkeyPositions(*after, {QString::fromLatin1(kPrimaryFpr)}),
            QList<int>{0});

  // Gone: nothing is changed in its place.
  EXPECT_FALSE(SubkeyPositions(*after, {QString::fromLatin1(kS1)}));
  EXPECT_FALSE(SubkeyPositions(
      *after, {QString::fromLatin1(kS2), QString::fromLatin1(kS1)}));
}

// A user ID is deleted, revoked or made primary on its own only while the key
// still has it and it is not the primary one; the list it was picked from may
// have been read again while the confirmation was open.
TEST(ShellKeyPresentationTest, OnlyAPresentNonPrimaryUserIdIsChangedAlone) {
  auto meta = PublicKeyMeta();
  meta.user_ids.append(UserId(u"Ann Work"_s, u"ann@work.example"_s));
  meta.user_ids.back().is_primary = false;
  const auto key = KeyOf(meta);
  const auto uids = key->UIDs();
  ASSERT_EQ(uids.size(), 2);

  EXPECT_FALSE(IsSecondaryUserId(*key, uids.at(0).GetUID())) << "primary";
  EXPECT_TRUE(IsSecondaryUserId(*key, uids.at(1).GetUID()));
  EXPECT_FALSE(IsSecondaryUserId(*key, u"Bob <bob@example.org>"_s));

  // Made primary elsewhere meanwhile.
  std::swap(meta.user_ids[0], meta.user_ids[1]);
  EXPECT_FALSE(IsSecondaryUserId(*KeyOf(meta), uids.at(1).GetUID()));

  meta.user_ids.clear();
  EXPECT_FALSE(IsSecondaryUserId(*KeyOf(meta), uids.at(1).GetUID()));
}

}  // namespace GpgFrontend::Test
