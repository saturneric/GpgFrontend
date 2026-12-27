/*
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

#include <QScopeGuard>

#include "RpgpCoreTest.h"
#include "SmartCardEngineScope.h"
#include "SoftSmartCard.h"
#include "core/function/CoreSignalStation.h"
#include "core/function/KeyPackageOperator.h"
#include "core/function/openpgp/CardPromptService.h"
#include "core/function/openpgp/CardTransport.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/KeyImportExportOperation.h"
#include "core/function/openpgp/KeyManagementOperation.h"
#include "core/function/openpgp/MessageCryptoOperation.h"
#include "core/function/openpgp/PassphraseService.h"
#include "core/function/openpgp/SmartCardOperation.h"
#include "core/function/openpgp/UserIdOperation.h"
#include "core/model/DataObject.h"
#include "core/model/GpgKey.h"
#include "core/model/GpgPassphraseContext.h"
#include "core/model/GpgSubKey.h"
#include "core/utils/AsyncUtils.h"
#include "core/utils/IOUtils.h"
#include "shell/rules/KeyExportRules.h"
#include "shell/rules/SmartCardKeys.h"

// Smart cards from the rPGP engine up, with a card that holds no secrets
// (SoftSmartCard.h). What the engine does with a card's keys is tested in the
// engine (rust/src/card/tests.rs).

namespace GpgFrontend::Test {

namespace {

/// A fixture key whose parts a card can hold: ECDSA and ECDH on NIST P-384.
constexpr auto kCardPrimary = "3BEDAB48EAAAA195006330414DD9733454846D0C";
constexpr auto kCardSubkey = "3108FF583D1CDCD7582B186F89016DDB6DD5BE85";
constexpr auto kSerial = SoftCard::kSerial;
constexpr auto kIdent = "0006 12345678";

}  // namespace

class RpgpSmartCardTest : public RpgpCoreTest {
 protected:
  void SetUp() override {
    RpgpCoreTest::SetUp();
    if (IsSkipped() || HasFatalFailure()) return;

    engine_.emplace(OpenPGPEngine::kRPGP);

    card_ = std::make_shared<SoftCard>();
    card_->fingerprints = {QByteArray::fromHex(kCardPrimary),
                           QByteArray::fromHex(kCardSubkey), QByteArray()};
    RegisterCardTransport(std::make_unique<SoftTransport>(card_));
  }

  void TearDown() override {
    if (card_ != nullptr) {
      RegisterCardTransport(nullptr);
      CardPromptService::SetAnswered(false);
    }
    engine_.reset();
    RpgpCoreTest::TearDown();
  }

  static auto Cards() -> SmartCardOperation& {
    return SmartCardOperation::GetInstance(kRpgpChannelForUnitTest);
  }

  static auto Key() -> GpgKeyPtr {
    return GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
        .GetPubkeyPtr(kCardPrimary);
  }

  /// Leave only the public key, as someone has it who made it on the card.
  static void KeepPublicKeyOnly() {
    auto& transfer =
        KeyImportExportOperation::GetInstance(kRpgpChannelForUnitTest);
    const auto [err, block] = transfer.ExportKey(Key(), false, true, false);
    ASSERT_TRUE(err.Ok());
    ASSERT_TRUE(KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest)
                    .DeleteKeys({Key()}));
    ASSERT_NE(transfer.ImportKey(block), nullptr);
    ASSERT_NE(Key(), nullptr);
    ASSERT_FALSE(Key()->IsPrivateKey());
  }

  static auto ReadOne() -> GpgOpenPGPCard {
    const auto [err, card] = Cards().Read(QString::fromLatin1(kSerial));
    EXPECT_TRUE(err.Ok());
    return card;
  }

  /// An operation that waits for the card, and how it ended.
  static auto NeedTheCard() -> GFErrorCode {
    return std::get<0>(
               Cards().ChangeCode(QString::fromLatin1(kSerial), CardCode::kPIN))
        .code;
  }

  /// Answer what is asked for with @p codes, one after another; @p asked
  /// gets which ones that were.
  static void AnswerWith(QObject* receiver, QStringList codes,
                         QList<CardCode>* asked) {
    QObject::connect(
        CoreSignalStation::GetInstance(),
        &CoreSignalStation::SignalNeedUserInputPassphrase, receiver,
        [codes,
         asked](const QSharedPointer<GpgPassphraseContext>& context) mutable {
          EXPECT_TRUE(context->IsCardPin());
          asked->append(context->GetCardCode());
          AnswerPassphraseRequest(
              context, codes.isEmpty()
                           ? std::nullopt
                           : std::optional(GFBuffer(codes.takeFirst())));
        });
  }

  std::shared_ptr<SoftCard> card_;

 private:
  std::optional<SmartCardEngineScope> engine_;
};

TEST_F(RpgpSmartCardTest, ACardSaysWhatIsOnIt) {
  const auto [err, serials] = Cards().List();
  ASSERT_TRUE(err.Ok());
  EXPECT_EQ(serials, QStringList{QString::fromLatin1(kSerial)});

  const auto card = ReadOne();
  EXPECT_TRUE(card.good);
  EXPECT_EQ(card.serial_number, QString::fromLatin1(kSerial));
  EXPECT_EQ(card.app_version, 0x0304);
  EXPECT_EQ(card.manufacturer_id, 6);
  EXPECT_EQ(card.card_holder, u"Jane Doe"_s);
  EXPECT_EQ(card.sig_counter, 7);
  EXPECT_EQ(card.chv_retry, (std::array<int, 3>{3, 0, 3}));
  ASSERT_EQ(card.card_keys_info.size(), 2);
  EXPECT_EQ(card.card_keys_info[1].fingerprint,
            QString::fromLatin1(kCardPrimary));
  EXPECT_EQ(card.card_keys_info[2].fingerprint,
            QString::fromLatin1(kCardSubkey));

  // It lets go of the card every time.
  EXPECT_GT(card_->connections, 0);
  EXPECT_EQ(card_->connections, card_->resets);
}

TEST_F(RpgpSmartCardTest, NoCardIsNotAnErrorUnlessOneIsNeeded) {
  card_->present = false;
  const auto [err, cards] = Cards().List();
  EXPECT_TRUE(err.Ok());
  EXPECT_TRUE(cards.isEmpty());

  const auto serial = QString::fromLatin1(kSerial);
  EXPECT_EQ(std::get<0>(Cards().Read(serial)).code, GFErrorCode::kNO_CARD);
  // Nobody is there to put one in.
  EXPECT_EQ(NeedTheCard(), GFErrorCode::kNO_CARD);
}

TEST_F(RpgpSmartCardTest, ACardInUseElsewhereIsSaid) {
  card_->busy = true;
  EXPECT_EQ(std::get<0>(Cards().List()).code, GFErrorCode::kCARD_BUSY);
}

TEST_F(RpgpSmartCardTest, GivingUpOnACardInUseIsNoError) {
  card_->busy = true;
  card_->given_up = true;
  EXPECT_TRUE(std::get<0>(Cards().List()).Canceled());
}

TEST_F(RpgpSmartCardTest, AnExceptionEndsTheOperationOnly) {
  card_->throws = true;
  EXPECT_EQ(std::get<0>(Cards().List()).code, GFErrorCode::kCARD_FAILED);
  card_->throws = false;
  EXPECT_TRUE(std::get<0>(Cards().List()).Ok());
}

// The user is asked for the card, and the operation goes on once it is there.
TEST_F(RpgpSmartCardTest, ACardIsAskedForAndItsPinChanged) {
  card_->HoldSecrets();
  card_->present = false;
  CardPromptService::SetAnswered(true);
  QObject receiver;
  QList<CardPrompt> prompts;
  QObject::connect(
      CoreSignalStation::GetInstance(), &CoreSignalStation::SignalCardPrompt,
      &receiver,
      [&](CardPrompt prompt, int channel, const QString&) {
        EXPECT_EQ(channel, kRpgpChannelForUnitTest);
        prompts.append(prompt);
        if (prompt == CardPrompt::kINSERT) card_->present = true;
      },
      Qt::DirectConnection);
  QList<CardCode> asked;
  AnswerWith(&receiver, {u"123456"_s, u"newpin1"_s, u"newpin1"_s, u"123456"_s},
             &asked);

  const auto change = [] {
    return std::get<0>(
        Cards().ChangeCode(QString::fromLatin1(kSerial), CardCode::kPIN));
  };
  EXPECT_TRUE(change().Ok());
  EXPECT_EQ(asked, (QList<CardCode>{CardCode::kPIN, CardCode::kPIN}));
  EXPECT_EQ(prompts.first(), CardPrompt::kINSERT);
  EXPECT_EQ(prompts.last(), CardPrompt::kNONE);
  // The new one counts now, and the old one is as good as any wrong one.
  EXPECT_TRUE(change().Ok());
  EXPECT_EQ(card_->connections, card_->resets);
}

// The holder's data takes the Admin PIN, which is asked for each time.
TEST_F(RpgpSmartCardTest, TheHolderIsChangedWithTheAdminPin) {
  card_->HoldSecrets();
  QObject receiver;
  QList<CardCode> asked;
  AnswerWith(&receiver, {u"12345678"_s, u"87654321"_s}, &asked);
  const auto name = [](const QString& value) {
    return std::get<0>(Cards().SetAttribute(QString::fromLatin1(kSerial),
                                            u"DISP-NAME"_s, value));
  };

  EXPECT_TRUE(name(u"Lee<<Chris"_s).Ok());
  EXPECT_EQ(ReadOne().card_holder, u"Chris Lee"_s);
  EXPECT_EQ(name(u"Doe<<Jane"_s).code, GFErrorCode::kCARD_WRONG_PIN);
  EXPECT_EQ(ReadOne().card_holder, u"Chris Lee"_s);
  EXPECT_EQ(ReadOne().chv_retry, (std::array<int, 3>{3, 0, 2}));
  EXPECT_EQ(asked,
            (QList<CardCode>{CardCode::kADMIN_PIN, CardCode::kADMIN_PIN}));

  // Nothing is asked for what no card takes.
  EXPECT_FALSE(name(QString(40, u'x')).Ok());
  EXPECT_EQ(asked.size(), 2);
}

TEST_F(RpgpSmartCardTest, TheUserMayGiveUpWaiting) {
  card_->present = false;
  CardPromptService::SetAnswered(true);
  QObject receiver;
  QObject::connect(
      CoreSignalStation::GetInstance(), &CoreSignalStation::SignalCardPrompt,
      &receiver,
      [](CardPrompt prompt, int, const QString&) {
        if (prompt == CardPrompt::kINSERT) CardPromptService::Cancel();
      },
      Qt::DirectConnection);

  EXPECT_EQ(NeedTheCard(), GFErrorCode::kCANCELED);

  // Given up once, not for good.
  card_->present = true;
  EXPECT_EQ(std::get<1>(Cards().List()).size(), 1);
}

// At shutdown nothing may wait for a card that nobody will put in.
TEST_F(RpgpSmartCardTest, ClosingThePromptsEndsTheWait) {
  card_->present = false;
  CardPromptService::SetAnswered(true);
  const auto reopen = qScopeGuard([] { PassphraseService::ReopenPrompts(); });
  QObject receiver;
  QObject::connect(
      CoreSignalStation::GetInstance(), &CoreSignalStation::SignalCardPrompt,
      &receiver,
      [](CardPrompt prompt, int, const QString&) {
        if (prompt == CardPrompt::kINSERT) PassphraseService::ClosePrompts();
      },
      Qt::DirectConnection);

  EXPECT_EQ(NeedTheCard(), GFErrorCode::kCANCELED);
  EXPECT_FALSE(CardPromptService::Show(CardPrompt::kINSERT, 0, {}));
}

TEST_F(RpgpSmartCardTest, AKeyIsLinkedToItsCardAndUnlinked) {
  KeepPublicKeyOnly();
  const auto card = ReadOne();
  const auto keys = Cards().KeysOn(card);
  ASSERT_EQ(keys.size(), 1);
  ASSERT_EQ(keys.first()->Fingerprint(), QString::fromLatin1(kCardPrimary));

  const auto [err, result] = Cards().Link(card, keys.first());
  ASSERT_TRUE(err.Ok());
  EXPECT_EQ(result.linked, 2);
  EXPECT_EQ(result.kept, 0);

  // It signs and decrypts now, but cannot be changed.
  const auto linked = Key();
  EXPECT_TRUE(linked->IsPrivateKey());
  EXPECT_FALSE(linked->IsHasMasterKey());
  for (const auto& part : linked->SubKeys()) {
    EXPECT_TRUE(part.IsPrivateKey());
    EXPECT_TRUE(part.IsCardKey());
    EXPECT_EQ(part.SmartCardSerialNumber(), QString::fromLatin1(kSerial));
  }

  // Another card with the same keys on it was never linked.
  auto spare = card;
  spare.serial_number = u"D2760001240103040006999999990000"_s;
  EXPECT_EQ(Cards().Unlink(spare, linked).code, GFErrorCode::kNO_KEY);
  EXPECT_TRUE(Key()->IsPrivateKey());

  ASSERT_TRUE(Cards().Unlink(card, linked).Ok());
  const auto unlinked = Key();
  ASSERT_NE(unlinked, nullptr);
  EXPECT_FALSE(unlinked->IsPrivateKey());
  for (const auto& part : unlinked->SubKeys()) {
    EXPECT_FALSE(part.IsCardKey());
  }
  // There is nothing left to undo.
  EXPECT_EQ(Cards().Unlink(card, unlinked).code, GFErrorCode::kNO_KEY);
}

// The same through what the interfaces use, which looks in every database.
TEST_F(RpgpSmartCardTest, TheKeysOnACardAreShownWithWhatTheyAreHere) {
  KeepPublicKeyOnly();
  const QList<int> channels{kRpgpChannelForUnitTest};
  const auto card = ReadOne();
  auto rows = Shell::DescribeCardKeys(card, channels);
  ASSERT_EQ(rows.size(), 2);
  for (const auto& row : rows) {
    EXPECT_EQ(row.state, Shell::CardKeyState::kNOT_LINKED);
    EXPECT_EQ(row.channel, kRpgpChannelForUnitTest);
    EXPECT_EQ(row.primary_fpr, QString::fromLatin1(kCardPrimary));
    EXPECT_FALSE(row.key_name.isEmpty());
  }
  EXPECT_EQ(Shell::UnlinkCard(card, channels).code, GFErrorCode::kNO_KEY);

  const auto [err, result] = Shell::LinkCard(card, channels);
  EXPECT_TRUE(err.Ok());
  EXPECT_EQ(result.linked, 2);
  rows = Shell::DescribeCardKeys(card, channels);
  EXPECT_EQ(rows.at(0).state, Shell::CardKeyState::kLINKED);
  EXPECT_EQ(rows.at(1).state, Shell::CardKeyState::kLINKED);

  // Another card with the same keys, as a spare one has.
  auto spare = card;
  spare.serial_number = u"D2760001240103040006999999990000"_s;
  EXPECT_EQ(Shell::DescribeCardKeys(spare, channels).at(0).state,
            Shell::CardKeyState::kOTHER_CARD);
  EXPECT_EQ(Shell::UnlinkCard(spare, channels).code, GFErrorCode::kNO_KEY);

  EXPECT_TRUE(Shell::UnlinkCard(card, channels).Ok());
  EXPECT_FALSE(Key()->IsPrivateKey());
}

// The version of a card's software is part of its number, and a fingerprint is
// the same in either case. Neither makes it another card.
TEST_F(RpgpSmartCardTest, ACardIsTheSameAfterAnUpdateOfItsSoftware) {
  KeepPublicKeyOnly();
  const QList<int> channels{kRpgpChannelForUnitTest};
  const auto card = ReadOne();
  ASSERT_TRUE(std::get<0>(Shell::LinkCard(card, channels)).Ok());

  auto updated = card;
  updated.serial_number = u"D2760001240103070006123456780000"_s;
  for (auto& key : updated.card_keys_info) {
    key.fingerprint = key.fingerprint.toLower();
  }
  const auto rows = Shell::DescribeCardKeys(updated, channels);
  ASSERT_EQ(rows.size(), 2);
  EXPECT_EQ(rows.at(0).state, Shell::CardKeyState::kLINKED);
  EXPECT_EQ(rows.at(1).state, Shell::CardKeyState::kLINKED);
  EXPECT_TRUE(Shell::UnlinkCard(updated, channels).Ok());
  EXPECT_FALSE(Key()->IsPrivateKey());
}

// The card window looks for a card every few seconds. That must not take back
// the cancel of what runs on the same database.
TEST_F(RpgpSmartCardTest, LookingForACardUndoesNoCancel) {
  const GpgOperationCancelScope batch(kRpgpChannelForUnitTest);
  RequestCancelGpgOperation(kRpgpChannelForUnitTest);
  std::ignore = Cards().List();

  card_->present = false;
  CardPromptService::SetAnswered(true);
  EXPECT_EQ(NeedTheCard(), GFErrorCode::kCANCELED);
}

// Every file of a batch needs the same card: giving up on it once is enough.
TEST_F(RpgpSmartCardTest, GivingUpOnACardEndsTheWholeBatch) {
  KeepPublicKeyOnly();
  ASSERT_TRUE(std::get<0>(Cards().Link(ReadOne(), Key())).Ok());
  card_->present = false;
  CardPromptService::SetAnswered(true);

  std::atomic_int asked{0};
  std::atomic_int pins_asked{0};
  QObject receiver;
  QObject::connect(
      CoreSignalStation::GetInstance(), &CoreSignalStation::SignalCardPrompt,
      &receiver,
      [&asked](CardPrompt prompt, int, const QString&) {
        if (prompt != CardPrompt::kINSERT) return;
        ++asked;
        CardPromptService::Cancel();
      },
      Qt::DirectConnection);
  // Without a card in the reader the PIN comes first.
  QObject::connect(
      CoreSignalStation::GetInstance(),
      &CoreSignalStation::SignalNeedUserInputPassphrase, &receiver,
      [&pins_asked](const QSharedPointer<GpgPassphraseContext>& context) {
        ++pins_asked;
        AnswerPassphraseRequest(context, GFBuffer(u"654321"_s));
      });
  const auto sign = [] {
    const auto [err, data_object] =
        MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
            .SignSync({Key()}, GFBuffer(u"hello"_s), GpgSignMode::kDETACH,
                      true);
    return err.code;
  };

  {
    const GpgOperationCancelScope batch(kRpgpChannelForUnitTest);
    for (int i = 0; i < 3; ++i) EXPECT_EQ(sign(), GFErrorCode::kCANCELED);
    EXPECT_EQ(asked, 1);
    EXPECT_EQ(pins_asked, 1);
  }
  // The next one asks again, and so does each that is no part of a batch.
  EXPECT_EQ(sign(), GFErrorCode::kCANCELED);
  EXPECT_EQ(sign(), GFErrorCode::kCANCELED);
  EXPECT_EQ(asked, 3);
  EXPECT_FALSE(IsGpgOperationCancelRequested(kRpgpChannelForUnitTest));
}

// The same for its PIN: declining it once is enough for all files.
TEST_F(RpgpSmartCardTest, DecliningThePinEndsTheWholeBatch) {
  KeepPublicKeyOnly();
  ASSERT_TRUE(std::get<0>(Cards().Link(ReadOne(), Key())).Ok());

  std::atomic_int asked{0};
  QObject receiver;
  QObject::connect(
      CoreSignalStation::GetInstance(),
      &CoreSignalStation::SignalNeedUserInputPassphrase, &receiver,
      [&asked](const QSharedPointer<GpgPassphraseContext>& context) {
        ++asked;
        AnswerPassphraseRequest(context, std::nullopt);
      });
  const auto sign = [] {
    const auto [err, data_object] =
        MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
            .SignSync({Key()}, GFBuffer(u"hello"_s), GpgSignMode::kDETACH,
                      true);
    return err.code;
  };

  {
    const GpgOperationCancelScope batch(kRpgpChannelForUnitTest);
    for (int i = 0; i < 3; ++i) EXPECT_EQ(sign(), GFErrorCode::kCANCELED);
    EXPECT_EQ(asked, 1);
  }
  // The next one asks again.
  EXPECT_EQ(sign(), GFErrorCode::kCANCELED);
  EXPECT_EQ(asked, 2);
  EXPECT_EQ(card_->pins_shown, 0);
}

// A secret held here is never given up for the card's.
TEST_F(RpgpSmartCardTest, ASecretHeldHereStays) {
  constexpr auto kPrimary = "9490795B78F8AFE9F93BD09281704859182661FB";
  const auto [ok, block] = ReadFileGFBuffer(u":/test/gpg_keys/pv1.key"_s);
  ASSERT_TRUE(ok);
  ASSERT_NE(KeyImportExportOperation::GetInstance(kRpgpChannelForUnitTest)
                .ImportKey(block),
            nullptr);
  const auto key = [] {
    return GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
        .GetPubkeyPtr(kPrimary);
  };
  ASSERT_NE(key(), nullptr);
  ASSERT_TRUE(key()->IsPrivateKey());

  card_->fingerprints = {
      QByteArray::fromHex(kPrimary),
      QByteArray::fromHex("50D37E8F8EE7340A6794E0592B36803235B5E25B"),
      QByteArray()};
  const auto [err, result] = Cards().Link(ReadOne(), key());
  EXPECT_TRUE(err.Ok());
  EXPECT_EQ(result.linked, 0);
  EXPECT_EQ(result.kept, 2);
  EXPECT_TRUE(key()->IsHasMasterKey());
  EXPECT_FALSE(key()->SubKeys().front().IsCardKey());
}

TEST_F(RpgpSmartCardTest, AKeyThatIsNotOnTheCardIsNotLinked) {
  card_->fingerprints = {QByteArray(20, '\1'), QByteArray(), QByteArray()};
  const auto card = ReadOne();
  EXPECT_TRUE(Cards().KeysOn(card).isEmpty());
  EXPECT_EQ(std::get<0>(Cards().Link(card, Key())).code, GFErrorCode::kNO_KEY);
}

// A wrong PIN is told as one, is asked of the user as a PIN, and reaches the
// card once: a card blocks itself after three.
TEST_F(RpgpSmartCardTest, AWrongPinCostsOneTryAndIsSaid) {
  KeepPublicKeyOnly();
  ASSERT_TRUE(std::get<0>(Cards().Link(ReadOne(), Key())).Ok());

  std::atomic_int asked{0};
  std::atomic_bool as_pin{false};
  std::atomic_int tries_told{-1};
  const auto connection = QObject::connect(
      CoreSignalStation::GetInstance(),
      &CoreSignalStation::SignalNeedUserInputPassphrase,
      QCoreApplication::instance(),
      [&](const QSharedPointer<GpgPassphraseContext>& context) {
        ++asked;
        as_pin = context->IsCardPin() &&
                 context->GetCardSerial() == QString::fromLatin1(kIdent);
        tries_told = context->GetCardTriesLeft();
        AnswerPassphraseRequest(context, GFBuffer(u"654321"_s));
      });
  const auto disconnect =
      qScopeGuard([&connection] { QObject::disconnect(connection); });

  const auto sign = [] {
    const auto [err, data_object] =
        MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
            .SignSync({Key()}, GFBuffer(u"hello"_s), GpgSignMode::kDETACH,
                      true);
    return err.code;
  };
  EXPECT_EQ(sign(), GFErrorCode::kCARD_WRONG_PIN);
  EXPECT_EQ(asked, 1);
  EXPECT_TRUE(as_pin);
  EXPECT_EQ(tries_told, 3);
  EXPECT_EQ(card_->pins_shown, 1);

  // Not kept: asked for again, with what is left.
  EXPECT_EQ(sign(), GFErrorCode::kCARD_WRONG_PIN);
  EXPECT_EQ(asked, 2);
  EXPECT_EQ(tries_told, 2);

  // Used up, and then the card is not worth asking for.
  EXPECT_EQ(sign(), GFErrorCode::kCARD_PIN_BLOCKED);
  EXPECT_EQ(sign(), GFErrorCode::kCARD_PIN_BLOCKED);
  EXPECT_EQ(asked, 3);
  EXPECT_EQ(card_->pins_shown, 3);
}

// The whole way, with a card that signs and decrypts: one PIN is enough, and
// each use lets go of the card.
TEST_F(RpgpSmartCardTest, ACardSignsAndDecrypts) {
  card_->HoldSecrets();
  ASSERT_NE(KeyImportExportOperation::GetInstance(kRpgpChannelForUnitTest)
                .ImportKey(GFBuffer(SoftCard::kPublicKey)),
            nullptr);
  const QList<int> channels{kRpgpChannelForUnitTest};
  const auto [linked, result] = Shell::LinkCard(ReadOne(), channels);
  ASSERT_TRUE(linked.Ok());
  EXPECT_EQ(result.linked, 2);

  std::atomic_int asked{0};
  QObject receiver;
  QObject::connect(
      CoreSignalStation::GetInstance(),
      &CoreSignalStation::SignalNeedUserInputPassphrase, &receiver,
      [&asked](const QSharedPointer<GpgPassphraseContext>& context) {
        ++asked;
        AnswerPassphraseRequest(context,
                                GFBuffer(QString::fromLatin1(SoftCard::kPin)));
      });

  CardPromptService::SetAnswered(true);
  QList<CardPrompt> shown;
  QObject::connect(
      CoreSignalStation::GetInstance(), &CoreSignalStation::SignalCardPrompt,
      &receiver,
      [&shown](CardPrompt prompt, int, const QString&) { shown << prompt; },
      Qt::DirectConnection);
  const int before = card_->connections;

  const auto key =
      GpgKeyRepository::GetInstance(kRpgpChannelForUnitTest)
          .GetPubkeyPtr(u"B3FC1E9C18AC8BAF427FDF18B576BC0319284E8F"_s);
  ASSERT_NE(key, nullptr);
  auto& messages = MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest);
  const GFBuffer text(u"hello"_s);
  const auto [sealed_err, sealed] =
      messages.EncryptSignSync({key}, {key}, text, true);
  ASSERT_TRUE(sealed_err.Ok());
  const auto [err, opened] =
      messages.DecryptVerifySync(ExtractParams<GFBuffer>(sealed, 2));
  ASSERT_TRUE(err.Ok());
  EXPECT_EQ(ExtractParams<GFBuffer>(opened, 2), text);
  EXPECT_EQ(asked, 1);
  // Each looks for the card before it asks for the PIN, and then uses it once.
  EXPECT_EQ(card_->connections - before, 3);
  EXPECT_EQ(shown,
            (QList<CardPrompt>{CardPrompt::kWORKING, CardPrompt::kNONE,
                               CardPrompt::kWORKING, CardPrompt::kNONE}));
  EXPECT_EQ(card_->pins_shown, 2);
  EXPECT_EQ(card_->connections, card_->resets);
}

// Whatever needs the secret itself says at once that it is not here. Nobody is
// asked for a PIN in vain, and the key stays as it is.
TEST_F(RpgpSmartCardTest, WhatTakesTheSecretIsRefusedWithoutAPin) {
  KeepPublicKeyOnly();
  ASSERT_TRUE(std::get<0>(Cards().Link(ReadOne(), Key())).Ok());

  std::atomic_int asked{0};
  QObject receiver;
  QObject::connect(
      CoreSignalStation::GetInstance(),
      &CoreSignalStation::SignalNeedUserInputPassphrase, &receiver,
      [&asked](const QSharedPointer<GpgPassphraseContext>& context) {
        ++asked;
        AnswerPassphraseRequest(context, {});
      });
  const int before = card_->connections;

  const auto key = Key();
  auto& manage = KeyManagementOperation::GetInstance(kRpgpChannelForUnitTest);
  auto& uids = UserIdOperation::GetInstance(kRpgpChannelForUnitTest);
  auto& transfer =
      KeyImportExportOperation::GetInstance(kRpgpChannelForUnitTest);
  const auto other = u"Other <other@example.test>"_s;
  const auto uid = key->UIDs().front().GetUID();
  const auto soon = QDateTime::currentDateTime().addDays(9);
  QTemporaryDir folder;
  const auto certificate = folder.filePath("rev.asc");

  EXPECT_FALSE(manage.SetExpire(key, kCardPrimary, soon).Ok());
  EXPECT_FALSE(manage.SetExpire(key, kCardSubkey, soon).Ok());
  EXPECT_FALSE(manage.GenerateRevokeCert(key, certificate, 0, {}));
  EXPECT_FALSE(QFile::exists(certificate));
  EXPECT_FALSE(std::get<0>(manage.ModifyPasswordSync(key)).Ok());
  EXPECT_FALSE(
      std::get<0>(manage.SignKeySync(key, {key}, uid, std::nullopt)).Ok());
  EXPECT_FALSE(manage.RevokeSubkeySync(key, 1, 0, {}).Ok());
  EXPECT_FALSE(uids.AddUIDSync(key, other).Ok());
  EXPECT_FALSE(uids.SetPrimaryUIDSync(key, uid).Ok());
  EXPECT_FALSE(uids.RevokeUIDSync(key, uid, 0, {}).Ok());

  // Nothing to back up either: no file may look like a copy of the secret.
  EXPECT_FALSE(KeyPackageOperator::HasExportableSecret(*key));
  EXPECT_FALSE(Shell::CanExportSecret(key.get(), OpenPGPEngine::kRPGP));
  EXPECT_TRUE(Shell::CanExportSecret(key.get(), OpenPGPEngine::kGNUPG));
  EXPECT_EQ(std::get<0>(transfer.ExportKey(key, true, true, false)).code,
            GFErrorCode::kNO_SECRET_KEY);

  EXPECT_EQ(asked, 0);
  EXPECT_EQ(card_->connections, before);
  const auto after = Key();
  EXPECT_TRUE(after->IsPrivateKey());
  EXPECT_EQ(after->UIDs().size(), key->UIDs().size());
  EXPECT_TRUE(after->SubKeys().front().IsCardKey());
  EXPECT_FALSE(after->SubKeys().front().IsRevoked());
}

// With cards left to GnuPG, no reader is touched and no PIN asked for.
TEST_F(RpgpSmartCardTest, CardsAreLeftToTheEngineTheUserChose) {
  if (!CanChooseSmartCardEngine()) GTEST_SKIP() << "only one engine here";

  KeepPublicKeyOnly();
  ASSERT_TRUE(std::get<0>(Cards().Link(ReadOne(), Key())).Ok());

  SetSmartCardEngine(OpenPGPEngine::kGNUPG);
  EXPECT_EQ(SmartCardEngine(), OpenPGPEngine::kGNUPG);
  const int before = card_->connections;
  EXPECT_EQ(std::get<0>(Cards().List()).code, GFErrorCode::kCARD_DISABLED);
  const auto [err, data_object] =
      MessageCryptoOperation::GetInstance(kRpgpChannelForUnitTest)
          .SignSync({Key()}, GFBuffer(u"hello"_s), GpgSignMode::kDETACH, true);
  EXPECT_EQ(err.code, GFErrorCode::kCARD_DISABLED);
  EXPECT_EQ(card_->connections, before);
}

// Without a transport a key on a card is one whose secret is not here.
TEST_F(RpgpSmartCardTest, WithoutATransportThereIsNoCard) {
  RegisterCardTransport(nullptr);
  EXPECT_FALSE(std::get<0>(Cards().List()).Ok());
  EXPECT_TRUE(CardTransportProblem().isEmpty());
}

TEST(SmartCardIdentTest, ACardIsNamedAsItsMakerNamesIt) {
  EXPECT_EQ(CardIdent(u"D2760001240103040006123456780000"_s),
            u"0006 12345678"_s);
  // The version in it and its case do not name the card.
  EXPECT_EQ(CardIdent(u"d2760001240103070006123456780000"_s),
            u"0006 12345678"_s);
  // Not one of an OpenPGP card, or not one that the engine could open.
  for (const auto& other :
       {u"FF020001"_s, u"D27600012401030700061234567800FF"_s, QString()}) {
    EXPECT_EQ(CardIdent(other), other);
  }
}

}  // namespace GpgFrontend::Test
