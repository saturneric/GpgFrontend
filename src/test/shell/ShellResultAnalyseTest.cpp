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

// What an analysed result says, and how its cards travel: the verdicts both
// interfaces show.

#include <gtest/gtest.h>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <array>

#include "core/GpgCoreEngineTest.h"
#include "core/function/GFKeyDatabase.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/KeyGroupRepository.h"
#include "core/function/openpgp/KeyNoteRepository.h"
#include "core/function/openpgp/MessageCryptoOperation.h"
#include "core/function/openpgp/OpenPGPContext.h"
#include "core/function/rpgp/RpgpContext.h"
#include "core/model/DataObject.h"
#include "core/model/GpgDecryptResult.h"
#include "core/model/GpgEncryptResult.h"
#include "core/model/GpgKey.h"
#include "core/model/GpgKeyGroup.h"
#include "core/model/GpgSignResult.h"
#include "core/model/GpgSubKey.h"
#include "core/model/GpgVerifyResult.h"
#include "core/rpgp/RpgpCoreTest.h"
#include "core/utils/CommonUtils.h"
#include "shell/present/InfoBoardCardConverter.h"
#include "shell/present/InfoBoardReport.h"
#include "shell/present/ReportSealPainter.h"
#include "shell/result_analyse/GpgDecryptResultAnalyse.h"
#include "shell/result_analyse/GpgEncryptResultAnalyse.h"
#include "shell/result_analyse/GpgOpResultInfo.h"
#include "shell/result_analyse/GpgSignResultAnalyse.h"
#include "shell/result_analyse/GpgVerifyResultAnalyse.h"
#include "shell/result_analyse/InfoBoardCard.h"

namespace GpgFrontend::Test {

namespace {

/// A user ID from its parts: its constructors live in gf_core, unexported.
auto UserId(const QString& name, const QString& email) -> GFUserId {
  GFUserId uid;
  uid.name = name;
  uid.email = email;
  uid.is_primary = true;
  return uid;
}

// A channel nobody opened: no key is found on it.
constexpr int kUnusedChannel = 4099;

// The rPGP fixture key, which the rPGP test keyring holds.
constexpr auto kFixtureFpr = "3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497";

auto RpgpSignature(GFSignatureStatus status,
                   const QString& issuer = QString::fromLatin1(kFixtureFpr))
    -> GFSignature {
  GFSignature sig;
  sig.issuer_fpr = issuer;
  sig.status = status;
  sig.created_at = 1700000000U;
  sig.pub_algo = u"EdDSA"_s;
  sig.hash_algo = u"SHA256"_s;
  return sig;
}

auto Verify(int channel, const GFSignature& sig) -> GpgVerifyResultAnalyse* {
  GFVerifyResult result;
  result.signatures.append(sig);
  auto* analyse =
      new GpgVerifyResultAnalyse(channel, GFError{}, GpgVerifyResult(result));
  analyse->Analyse();
  return analyse;
}

auto RecipientKey(const QString& fpr, const QString& name)
    -> GpgAbstractKeyPtr {
  GFKeyMetadata meta;
  meta.fpr = fpr;
  meta.key_id = fpr.right(16);
  meta.user_ids.append(UserId(name, {}));
  GFSubKeyMetadata primary;
  primary.fpr = fpr;
  primary.key_id = meta.key_id;
  primary.can_encrypt = true;
  meta.subkeys = {primary};
  return QSharedPointer<GpgKey>::create(meta);
}

}  // namespace

// A signing key two key pairs carry was graded "Fully Valid" on the desktop
// and good on the phone, though who signed cannot be told.
TEST_F(RpgpCoreTest, ShellASharedSigningKeyIsNeverAGoodSignature) {
  const QString shared_key = "C0FFEE00C0FFEE00C0FFEE00C0FFEE00C0FFEE01";
  const QStringList owners = {"7777777777777777777777777777777777777777",
                              "8888888888888888888888888888888888888888"};

  auto key_db =
      RpgpKeyDatabase(OpenPGPContext::GetInstance(kRpgpChannelForUnitTest));
  ASSERT_NE(key_db, nullptr);
  auto& repo = GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest);

  struct Cleanup {
    QSharedPointer<GFKeyDatabase> db;
    QStringList fprs;
    GpgKeyRepository& repo;
    ~Cleanup() {
      for (const auto& fpr : fprs) db->DeleteKey(fpr);
      repo.FlushKeyCache();
    }
  } cleanup{key_db, owners, repo};

  for (const auto& fpr : owners) {
    GFKeyMetadata meta;
    meta.fpr = fpr;
    meta.key_id = fpr.right(16);
    meta.key_ver = 4;
    meta.algo = 22;
    meta.user_ids.append(
        UserId("Owner " + fpr.left(1), fpr.left(1) + "@example.org"));
    GFSubKeyMetadata primary;
    primary.fpr = fpr;
    primary.key_id = meta.key_id;
    GFSubKeyMetadata sub;
    sub.fpr = shared_key;
    sub.key_id = shared_key.right(16);
    sub.can_sign = true;
    meta.subkeys = {primary, sub};
    GFKeyBlocks blocks;
    blocks.public_key = GFBuffer(QString("not a real key"));
    ASSERT_TRUE(key_db->SaveKey(meta, blocks));
  }
  repo.FlushKeyCache();
  ASSERT_EQ(repo.KeyPairsSharingKey(shared_key).size(), 2);

  std::unique_ptr<GpgVerifyResultAnalyse> analyse(
      Verify(kRpgpChannelForUnitTest,
             RpgpSignature(GFSignatureStatus::kVALID, shared_key)));

  ASSERT_EQ(analyse->GetOpInfo().signatures.size(), 1);
  const auto& sig = analyse->GetOpInfo().signatures.front();
  EXPECT_EQ(sig.validity, GpgSigValidity::kVALID_WITH_ISSUES);
  EXPECT_NE(GradeSignature(sig.validity), GpgSigVerdict::kGOOD);
  const auto report = analyse->GetResultReport();
  EXPECT_FALSE(report.contains("Fully Valid")) << report.toStdString();
  EXPECT_TRUE(report.contains("Valid but with Issues")) << report.toStdString();
  EXPECT_FALSE(report.contains("Adjust trust level")) << report.toStdString();
}

// Valid when made, the key expired since: trust has nothing to do with it,
// yet the summary advised a higher trust level.
TEST_F(RpgpCoreTest, ShellAKeyExpiredSinceSigningIsNotATrustProblem) {
  std::unique_ptr<GpgVerifyResultAnalyse> analyse(
      Verify(kRpgpChannelForUnitTest,
             RpgpSignature(GFSignatureStatus::kKEY_EXPIRED_SINCE)));
  const auto description = analyse->GetOpInfo().description;
  EXPECT_GT(analyse->GetStatus(), 0) << description.toStdString();
  EXPECT_TRUE(description.contains("expired since"))
      << description.toStdString();
  EXPECT_FALSE(description.contains("trust")) << description.toStdString();
}

// GnuPG reports an unknown public-key algorithm as an unsupported algorithm
// too; only a hash known to be weak is blamed for it.
TEST(ShellResultAnalyseTest, OnlyAWeakHashIsCalledWeak) {
  auto strong = RpgpSignature(GFSignatureStatus::kWEAK_HASH);
  std::unique_ptr<GpgVerifyResultAnalyse> other(Verify(kUnusedChannel, strong));
  EXPECT_LT(other->GetStatus(), 0);
  EXPECT_FALSE(other->GetOpInfo().description.contains("weak"))
      << other->GetOpInfo().description.toStdString();

  auto weak = RpgpSignature(GFSignatureStatus::kWEAK_HASH);
  weak.hash_algo = u"SHA1"_s;
  std::unique_ptr<GpgVerifyResultAnalyse> sha1(Verify(kUnusedChannel, weak));
  EXPECT_TRUE(sha1->GetOpInfo().description.contains("weak"))
      << sha1->GetOpInfo().description.toStdString();
}

// A bad signature first does not hide the signatures after it.
TEST(ShellResultAnalyseTest, ABadSignatureLeavesTheOthersListed) {
  GFVerifyResult result;
  result.signatures.append(RpgpSignature(GFSignatureStatus::kBAD_SIGNATURE));
  result.signatures.append(RpgpSignature(GFSignatureStatus::kUNKNOWN_ERROR));
  result.signatures.append(RpgpSignature(GFSignatureStatus::kNO_KEY));
  GpgVerifyResultAnalyse analyse(kUnusedChannel, GFError{},
                                 GpgVerifyResult(result));
  analyse.Analyse();

  const auto report = analyse.GetResultReport();
  EXPECT_TRUE(report.contains("Signature [3]")) << report.toStdString();
  EXPECT_LT(analyse.GetStatus(), 0);
  EXPECT_EQ(analyse.GetOpInfo().signatures.size(), 3);
}

// A signature dated ahead of now is refused for its date, by either engine,
// and said so rather than shown as a general error.
TEST(ShellResultAnalyseTest, ASignatureFromTheFutureSaysSo) {
  std::unique_ptr<GpgVerifyResultAnalyse> rpgp(Verify(
      kUnusedChannel, RpgpSignature(GFSignatureStatus::kFROM_THE_FUTURE)));
  EXPECT_LT(rpgp->GetStatus(), 0);
  EXPECT_TRUE(rpgp->GetResultReport().contains("in the Future"))
      << rpgp->GetResultReport().toStdString();
  ASSERT_EQ(rpgp->GetOpInfo().signatures.size(), 1);
  EXPECT_EQ(rpgp->GetOpInfo().signatures.front().validity,
            GpgSigValidity::kINVALID);

  // GnuPG's GPG_ERR_TIME_CONFLICT, as gpgme hands it over.
  auto gnupg = RpgpSignature(GFSignatureStatus::kUNKNOWN_ERROR);
  gnupg.engine_status =
      GFError{GFErrorCode::kGENERAL, GFErrorOrigin::kGNUPG, (2 << 24) | 39};
  EXPECT_TRUE(GpgSignature(gnupg).IsFromTheFuture());
  gnupg.engine_status = GFError{GFErrorCode::kGENERAL, GFErrorOrigin::kGNUPG,
                                (2 << 24) | 1};
  EXPECT_FALSE(GpgSignature(gnupg).IsFromTheFuture());
}

// rPGP has no trust model: its valid signature is valid, not "fully".
TEST(ShellResultAnalyseTest, AValidSignatureWithoutTrustModelIsNotFully) {
  GpgOpResultInfo info;
  GpgVerifySigInfo sig;
  sig.validity = GpgSigValidity::kFULLY_VALID;
  sig.trustModel = false;
  info.signatures.append(sig);
  auto cards = ConvertOpInfoToCards(info);
  ASSERT_FALSE(cards.isEmpty());
  EXPECT_FALSE(cards.front().title.contains("Fully"))
      << cards.front().title.toStdString();

  info.signatures.front().trustModel = true;
  cards = ConvertOpInfoToCards(info);
  EXPECT_TRUE(cards.front().title.contains("Fully Valid"));
}

// A recipient GnuPG refused was shown as a green recipient card.
TEST(ShellResultAnalyseTest, ARefusedRecipientIsNoRecipient) {
  const auto good =
      RecipientKey(u"1111111111111111111111111111111111111111"_s, u"Good"_s);
  const auto refused =
      RecipientKey(u"2222222222222222222222222222222222222222"_s, u"Refused"_s);

  GFEncryptResult raw;
  raw.invalid_recipients.append(
      {refused->Fingerprint(),
       GFError::Application(GFErrorCode::kUNUSABLE_PUBLIC_KEY)});

  GpgOpResultInfo info;
  info.status = 0;
  AttachEncryptRecipients(kUnusedChannel, info, GpgEncryptResult(raw),
                          {good, refused});
  ASSERT_EQ(info.recipients.size(), 1);
  EXPECT_EQ(info.recipients.front().uid, u"Good"_s);

  // Encrypted to nobody: nobody is named.
  GpgOpResultInfo failed;
  failed.status = -1;
  AttachEncryptRecipients(kUnusedChannel, failed,
                          GpgEncryptResult(GFEncryptResult{}), {good});
  EXPECT_TRUE(failed.recipients.isEmpty());
}

// A subkey picked for a recipient was not matched to the subkey the engine
// reported, so its card showed only a bare key ID.
TEST(ShellResultAnalyseTest, APickedSubkeyIsNamedForItsKeyPair) {
  const auto fpr = u"3333333333333333333333333333333333333333"_s;
  const auto sub_fpr = u"4444444444444444444444444444444444444444"_s;
  auto meta = QSharedPointer<GFKeyMetadata>::create();
  meta->fpr = fpr;
  meta->key_id = fpr.right(16);
  meta->user_ids.append(UserId(u"Picked"_s, u"picked@example.org"_s));
  GFSubKeyMetadata primary;
  primary.fpr = fpr;
  primary.key_id = meta->key_id;
  GFSubKeyMetadata encryption;
  encryption.fpr = sub_fpr;
  encryption.key_id = sub_fpr.right(16);
  encryption.can_encrypt = true;
  meta->subkeys = {primary, encryption};
  const GpgAbstractKeyPtr picked =
      QSharedPointer<GpgSubKey>::create(meta, encryption);

  GFEncryptResult raw;
  raw.recipients.append({encryption.key_id, u"ECDH"_s, GFError{}});

  GpgOpResultInfo info;
  info.status = 1;
  AttachEncryptRecipients(kUnusedChannel, info, GpgEncryptResult(raw),
                          {picked});
  ASSERT_EQ(info.recipients.size(), 1);
  EXPECT_EQ(info.recipients.front().uid, u"Picked <picked@example.org>"_s);
  EXPECT_EQ(info.recipients.front().fingerprint, sub_fpr);
}

// Encrypting to a key group named the group itself as one recipient, with no
// algorithm (GnuPG), or its members' subkeys by bare key ID (rPGP): the
// members are the recipients.
TEST_P(GpgCoreEngineTest, ShellAKeyGroupsRecipientsAreItsMembers) {
  auto member = GenerateFullKey("group_recipient");
  ASSERT_TRUE(member != nullptr);
  auto& groups = KeyGroupRepository::GetInstance(Channel());
  GpgKeyGroup group("recipients", {}, {}, {});
  const auto group_id = group.ID();
  groups.AddKeyGroup(group);
  const auto clean_up = qScopeGuard([&]() {
    groups.Remove(group_id);
    DeleteKey(member);
  });
  ASSERT_TRUE(groups.AddKey2KeyGroup(group_id, member));
  const GpgAbstractKeyPtr stored = groups.KeyGroup(group_id);
  ASSERT_TRUE(stored != nullptr);

  auto [err, data_object] =
      MessageCryptoOperation::GetInstance(Channel()).EncryptSync(
          {stored}, GFBuffer(QString("for the group")), true);
  ASSERT_TRUE(err.Ok());
  ASSERT_TRUE((data_object->Check<GpgEncryptResult, GFBuffer>()));

  GpgOpResultInfo info;
  info.status = 1;
  AttachEncryptRecipients(Channel(), info,
                          ExtractParams<GpgEncryptResult>(data_object, 0),
                          {stored});
  ASSERT_EQ(info.recipients.size(), 1);
  EXPECT_EQ(info.recipients.front().uid, member->UID());
  EXPECT_FALSE(info.recipients.front().pubkeyAlgo.isEmpty());
}

// A message encrypted to a passphrase names no recipients, and its file name
// and cipher were left out with them.
TEST(ShellResultAnalyseTest, APassphraseMessageKeepsItsFacts) {
  GFDecryptResult raw;
  raw.filename = u"notes.txt"_s;
  raw.symkey_algo = u"AES256.OCB"_s;
  GpgDecryptResultAnalyse analyse(kUnusedChannel, GFError{},
                                  GpgDecryptResult(raw));
  analyse.Analyse();
  EXPECT_EQ(analyse.GetOpInfo().filename, u"notes.txt"_s);
  EXPECT_EQ(analyse.GetOpInfo().symmetricAlgo, u"AES256.OCB"_s);
  EXPECT_TRUE(analyse.GetResultReport().contains(u"notes.txt"_s));
}

// A message whose sender hid its recipients lists each by the all-zero key
// ID. Decrypted fine, it was graded a warning that a recipient's key "could
// not be found in your keyring", though nothing was missing.
TEST(ShellResultAnalyseTest, AHiddenRecipientIsNoMissingKey) {
  GFDecryptResult raw;
  raw.symkey_algo = u"AES256.OCB"_s;
  raw.recipients.append({QString(16, QChar('0')), u"ECDH"_s, GFError{}});
  GpgDecryptResultAnalyse analyse(kUnusedChannel, GFError{},
                                  GpgDecryptResult(raw));
  analyse.Analyse();

  EXPECT_GT(analyse.GetStatus(), 0) << analyse.GetResultReport().toStdString();
  const auto& info = analyse.GetOpInfo();
  ASSERT_EQ(info.recipients.size(), 1);
  EXPECT_TRUE(info.recipients.front().hidden);
  EXPECT_FALSE(info.description.contains(u"could not be found"_s))
      << info.description.toStdString();

  const auto cards = ConvertOpInfoToCards(info);
  const auto recipient =
      std::find_if(cards.cbegin(), cards.cend(), [](const InfoBoardCard& c) {
        return c.kind == InfoBoardCardKind::kRECIPIENT;
      });
  ASSERT_NE(recipient, cards.cend());
  EXPECT_EQ(recipient->status, kINFO_ERROR_OK);

  // A key that is really not there still is.
  GFDecryptResult other;
  other.recipients.append({u"1234567890ABCDEF"_s, u"ECDH"_s, GFError{}});
  GpgDecryptResultAnalyse missing(kUnusedChannel, GFError{},
                                  GpgDecryptResult(other));
  missing.Analyse();
  EXPECT_EQ(missing.GetStatus(), 0);
  ASSERT_EQ(missing.GetOpInfo().recipients.size(), 1);
  EXPECT_FALSE(missing.GetOpInfo().recipients.front().hidden);
}

// The reason field's role was lost on the way through JSON, so a module's
// failure showed its reason twice.
TEST(ShellResultAnalyseTest, ACardKeepsWhichFieldIsTheReason) {
  InfoBoardCard card;
  card.title = u"Outcome"_s;
  card.kind = InfoBoardCardKind::kOUTCOME;
  card.outcome = InfoBoardOutcome::kFAILED;
  card.AddField(u"Grund"_s, u"the key is gone"_s,
                {{},
                 false,
                 InfoBoardFieldGroup::kPRIMARY,
                 InfoBoardFieldRole::kREASON,
                 true});
  card.AddField(u"Note"_s, u"plain"_s);

  const auto encoded = encode_info_board_cards({card});
  const auto payload = QJsonDocument(
      QJsonObject{{u"cards"_s, QJsonDocument::fromJson(encoded).array()}});
  const auto decoded = decode_info_board_cards(payload.toJson());
  ASSERT_TRUE(decoded.valid);
  ASSERT_EQ(decoded.cards.size(), 1);
  const auto& back = decoded.cards.front();
  EXPECT_EQ(back.MetaAt(0).role, InfoBoardFieldRole::kREASON);
  EXPECT_TRUE(back.MetaAt(0).summarized);
  EXPECT_EQ(back.MetaAt(1).role, InfoBoardFieldRole::kNONE);

  // Found by its role, whatever the label's language.
  const auto report = BuildReportFromCards({}, kINFO_ERROR_CRITICAL,
                                           decoded.cards, {}, {}, {}, {});
  ASSERT_EQ(report.objects.size(), 1);
  EXPECT_EQ(report.objects.front().reason, u"the key is gone"_s);
}

TEST(ShellResultAnalyseTest, NothingPostedCountsNothing) {
  const auto report = BuildReportFromResults({});
  EXPECT_FALSE(report.summary.contains(u"0 of 0"_s))
      << report.summary.toStdString();
}

// The counts were "%1 failed" with arg(): no plural form a translator could
// give. Every one is a %n string now, and the number is filled in.
TEST(ShellResultAnalyseTest, EveryCountIsAPluralWithItsNumber) {
  const auto plural = [](const char* text, int n) {
    return QCoreApplication::translate("GpgFrontend::UI::InfoBoardReport", text,
                                       nullptr, n);
  };
  InfoBoardOutcomeCounts counts;
  counts.succeeded = 2;
  counts.not_saved = 1;
  counts.failed = 3;
  counts.cancelled = 1;
  counts.not_supported = 1;
  counts.not_reported = 1;

  const auto text = CountSummaryText(counts);
  EXPECT_EQ(
      text,
      QStringList({plural("%n completed", 2), plural("%n not saved", 1),
                   plural("%n failed", 3), plural("%n cancelled", 1),
                   plural("%n not supported", 1), plural("%n not reported", 1)})
          .join(u" · "_s));
  EXPECT_FALSE(text.contains(u'%')) << text.toStdString();
}

TEST(ShellResultAnalyseTest, ColoursMixedByNothingStayTheFirst) {
  EXPECT_EQ(BlendReportColor(Qt::red, Qt::blue, 0, 0), QColor(Qt::red));
  EXPECT_EQ(
      BlendReportColor(QColor(0, 0, 0, 0), QColor(0, 0, 0, 255), 1, 1).alpha(),
      127);
}

// The four analysers wrote their heading each on its own, and the copies had
// drifted: signing left out the colon after "Failed", verifying put a space
// in front of the dash.
TEST(ShellResultAnalyseTest, EveryOperationHeadsAFailureAlike) {
  const GFError failed{GFErrorCode::kGENERAL, GFErrorOrigin::kRPGP, 0};
  const auto detail = u"the engine said why"_s;

  GFEncryptResult encrypted;
  encrypted.error_detail = detail;
  GFDecryptResult decrypted;
  decrypted.error_detail = detail;
  GFSignResult signed_result;
  signed_result.error_detail = detail;
  GFVerifyResult verified;
  verified.error_detail = detail;

  GpgEncryptResultAnalyse encrypt(kUnusedChannel, failed,
                                  GpgEncryptResult(encrypted));
  GpgDecryptResultAnalyse decrypt(kUnusedChannel, failed,
                                  GpgDecryptResult(decrypted));
  GpgSignResultAnalyse sign(kUnusedChannel, failed,
                            GpgSignResult(signed_result));
  GpgVerifyResultAnalyse verify(kUnusedChannel, failed,
                                GpgVerifyResult(verified));
  for (GpgResultAnalyse* analyse :
       std::array<GpgResultAnalyse*, 4>{&encrypt, &decrypt, &sign, &verify}) {
    analyse->Analyse();
    const auto heading = analyse->GetResultReport().section(u'\n', 0, 1);
    EXPECT_TRUE(heading.contains(u") - Failed: "_s)) << heading.toStdString();
    EXPECT_TRUE(heading.contains(u"    - Detail: "_s + detail))
        << heading.toStdString();
    EXPECT_EQ(analyse->GetStatus(), -1);
  }
  // The one-sentence description names the engine's reason.
  EXPECT_TRUE(sign.GetOpInfo().description.contains(detail))
      << sign.GetOpInfo().description.toStdString();
}

// A report adds the user's nickname to the signer and never puts it in the
// place of the user ID, which is what the signature speaks for.
TEST_F(RpgpCoreTest, ShellAReportAddsTheNicknameBesideTheSigner) {
  const auto channel = kRpgpChannelForUnitTest;
  const auto fpr = QString::fromLatin1(kFixtureFpr);
  auto& notes = KeyNoteRepository::GetInstance(channel);
  const auto report = [&] {
    const QScopedPointer<GpgVerifyResultAnalyse> analyse(
        Verify(channel, RpgpSignature(GFSignatureStatus::kVALID)));
    return analyse->GetOpInfo();
  };

  const auto plain = report();
  ASSERT_EQ(plain.signatures.size(), 1);
  ASSERT_FALSE(plain.signatures.first().signer.uid.isEmpty());
  EXPECT_FALSE(plain.report.contains(u"Nickname"_s));

  ASSERT_TRUE(notes.SetNickname(fpr, u"Zebra Bob"_s));
  const auto cleanup = qScopeGuard([&] { notes.RemoveNotes({fpr}); });
  const auto named = report();
  ASSERT_EQ(named.signatures.size(), 1);
  EXPECT_EQ(named.signatures.first().signer.uid,
            plain.signatures.first().signer.uid);
  EXPECT_EQ(named.signatures.first().signer.nickname, u"Zebra Bob"_s);
  EXPECT_EQ(named.details, plain.details);
  EXPECT_EQ(named.description, plain.description);
  EXPECT_TRUE(named.report.contains(plain.signatures.first().signer.uid));
  EXPECT_TRUE(named.report.contains(u"- Nickname: Zebra Bob"_s))
      << named.report.toStdString();

  const auto cards_say = [](const GpgOpResultInfo& info) {
    int said = 0;
    for (const auto& card : ConvertOpInfoToCards(info)) {
      for (const auto& field : card.fields) {
        if (field.second == u"Zebra Bob"_s) ++said;
      }
    }
    return said;
  };
  EXPECT_EQ(cards_say(named), 1);

  // A key without a user ID has nothing else to be known by.
  auto nameless = named;
  nameless.op = GpgOperation::kENCRYPT;
  nameless.signatures.first().signer.uid.clear();
  GpgRecipientInfo recipient;
  recipient.nickname = u"Zebra Bob"_s;
  recipient.keyFound = true;
  nameless.recipients.append(recipient);
  EXPECT_EQ(cards_say(nameless), 2);
}

}  // namespace GpgFrontend::Test
