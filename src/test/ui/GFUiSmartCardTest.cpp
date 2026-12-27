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

#include "GpgFrontendTest.h"
#include "core/function/CoreSignalStation.h"
#include "core/function/openpgp/CardPromptService.h"
#include "ui/dialog/SmartCardPromptDialog.h"
#include "ui/dialog/controller/SmartCardControllerDialog.h"
#include "ui/function/SmartCards.h"

namespace GpgFrontend::Test {

namespace {

using State = Shell::CardKeyState;

const auto kFingerprint = u"3BEDAB48EAAAA195006330414DD9733454846D0C"_s;

auto MakeCard(const QString& number, int tries) -> GpgOpenPGPCard {
  GpgOpenPGPCard card;
  card.serial_number = u"D27600012401030400061234"_s + number + u"0000"_s;
  card.card_holder = u"Jane <b>Doe</b>"_s;
  card.manufacturer = u"Yubico"_s;
  card.chv_retry = {tries, 0, 3};
  card.card_keys_info[1].fingerprint = kFingerprint;
  card.card_keys_info[2].fingerprint = kFingerprint;
  return card;
}

auto MakeRow(int slot, State state) -> Shell::CardKeyRow {
  Shell::CardKeyRow row;
  row.slot = slot;
  row.fingerprint = kFingerprint;
  row.algorithm = u"NistP384r1"_s;
  row.state = state;
  if (state != State::kNO_KEY) row.key_name = u"Jane"_s;
  return row;
}

template <typename T>
auto Child(const QObject& parent, const char* name) -> T* {
  auto* child = parent.findChild<T*>(QString::fromLatin1(name));
  EXPECT_NE(child, nullptr) << name;
  return child;
}

}  // namespace

auto PageOf(const UI::SmartCardControllerDialog& dialog) -> QString {
  return Child<QStackedWidget>(dialog, "detailStackedWidget")
      ->currentWidget()
      ->objectName();
}

TEST(SmartCardControllerDialogTest, WithoutACardItSaysWhatToDo) {
  RunOnMainThread([] {
    UI::SmartCardControllerDialog dialog(kRpgpChannelForUnitTest);
    dialog.ShowNoCard();
    EXPECT_EQ(PageOf(dialog), u"noCardPage"_s);
    EXPECT_FALSE(Child<QLabel>(dialog, "noCardBodyLabel")->text().isEmpty());
    EXPECT_TRUE(Child<QLabel>(dialog, "noCardNoticeLabel")->isHidden());
    for (const auto* name : {"linkButton", "cardholderButton",
                             "accessCodesButton", "generateKeysButton"}) {
      EXPECT_FALSE(Child<QPushButton>(dialog, name)->isEnabled()) << name;
    }
    EXPECT_FALSE(Child<QAction>(dialog, "unlinkAction")->isEnabled());
    EXPECT_TRUE(Child<QPushButton>(dialog, "refreshButton")->isEnabled());
  });
}

// The engine of the key database decides what is offered. Both change a
// card's codes and its holder.
TEST(SmartCardControllerDialogTest, TheKeyDatabaseDecidesWhatIsOffered) {
  RunOnMainThread([] {
    const auto check = [](int channel, bool gnupg) {
      const UI::SmartCardControllerDialog dialog(channel);
      const auto offers = [&dialog](const char* name) {
        return !Child<QPushButton>(dialog, name)->isHidden();
      };
      EXPECT_EQ(offers("linkButton"), !gnupg);
      EXPECT_EQ(Child<QAction>(dialog, "unlinkAction")->isVisible(), !gnupg);
      for (const auto* name :
           {"generateKeysButton", "moveKeyToCardButton", "fetchButton"}) {
        EXPECT_EQ(offers(name), gnupg) << name;
      }
      EXPECT_TRUE(offers("cardholderButton"));
      EXPECT_TRUE(offers("accessCodesButton"));
    };
    check(kRpgpChannelForUnitTest, false);
#if GF_ENGINE_GNUPG
    if (OpenPGPContext::GetInstance(kGpgChannelForUnitTest).Engine() ==
        OpenPGPEngine::kGNUPG) {
      check(kGpgChannelForUnitTest, true);
    }
#endif
  });
}

TEST(SmartCardControllerDialogTest, ItShowsTheKeysAndWhatCanBeDone) {
  RunOnMainThread([] {
    UI::SmartCardControllerDialog dialog(kRpgpChannelForUnitTest);
    dialog.ShowCard(MakeCard(u"5678"_s, 3), {MakeRow(1, State::kNOT_LINKED),
                                             MakeRow(2, State::kNO_KEY)});

    EXPECT_EQ(PageOf(dialog), u"detailPage"_s);
    // What is written on a card is text, whatever it looks like.
    const auto* holder = Child<QLabel>(dialog, "cardHolderLabel");
    EXPECT_EQ(holder->text(), u"Jane <b>Doe</b>"_s);
    EXPECT_EQ(holder->textFormat(), Qt::PlainText);

    const auto* table = Child<QTableWidget>(dialog, "cardKeysTable");
    ASSERT_EQ(table->rowCount(), 2);
    EXPECT_EQ(table->item(0, 2)->text(), u"Jane"_s);
    EXPECT_NE(table->item(0, 3)->text(), table->item(1, 3)->text());
    // Only GnuPG tells the grips.
    EXPECT_TRUE(table->isColumnHidden(table->columnCount() - 1));

    const auto* hint = Child<QLabel>(dialog, "noCardKeysLabel");
    EXPECT_TRUE(Child<QPushButton>(dialog, "linkButton")->isEnabled());
    EXPECT_TRUE(Child<QPushButton>(dialog, "accessCodesButton")->isEnabled());
    EXPECT_FALSE(Child<QAction>(dialog, "unlinkAction")->isEnabled());
    EXPECT_FALSE(hint->text().isEmpty());

    dialog.ShowCard(MakeCard(u"5678"_s, 3), {MakeRow(1, State::kLINKED)});
    EXPECT_FALSE(Child<QPushButton>(dialog, "linkButton")->isEnabled());
    EXPECT_TRUE(Child<QAction>(dialog, "unlinkAction")->isEnabled());
    EXPECT_TRUE(hint->text().isEmpty());
  });
}

TEST(SmartCardControllerDialogTest, AFailureIsSaidInItsPlace) {
  RunOnMainThread([] {
    UI::SmartCardControllerDialog dialog(kRpgpChannelForUnitTest);
    const auto* title = Child<QLabel>(dialog, "noCardTitleLabel");
    dialog.ShowNoCard();
    QSet<QString> titles{title->text()};
    for (const auto code :
         {GFErrorCode::kCARD_BUSY, GFErrorCode::kCARD_DISABLED}) {
      dialog.ShowCard(MakeCard(u"5678"_s, 3), {MakeRow(1, State::kNOT_LINKED)});
      dialog.ShowNoCard(GFError::Application(code));
      EXPECT_EQ(PageOf(dialog), u"noCardPage"_s);
      EXPECT_FALSE(Child<QPushButton>(dialog, "linkButton")->isEnabled());
      titles.insert(title->text());
    }
    EXPECT_EQ(titles.size(), 3);
    // Taken out before it was read: there just is none.
    dialog.ShowNoCard(GFError::Application(GFErrorCode::kNO_CARD));
    EXPECT_TRUE(titles.contains(title->text()));
  });
}

// Giving up on a card ends the operation that waits for it. A card waiting
// for a touch cannot be told, so nothing is canceled there.
TEST(SmartCardPromptDialogTest, OnlyWaitingForACardIsCanceled) {
  RunOnMainThread([] {
    CardPromptService::Reset();
    UI::SmartCardPromptDialog dialog;
    dialog.SetPrompt(CardPrompt::kTOUCH, {});
    dialog.reject();
    EXPECT_FALSE(CardPromptService::IsCanceled());

    dialog.SetPrompt(CardPrompt::kINSERT, u"0006 12345678"_s);
    EXPECT_TRUE(Child<QLabel>(dialog, "cardPromptText")
                    ->text()
                    .contains(u"0006 12345678"_s));
    const auto title = Child<QLabel>(dialog, "cardPromptTitle")->text();
    dialog.SetPrompt(CardPrompt::kWRONG_CARD, u"0006 12345678"_s);
    EXPECT_NE(Child<QLabel>(dialog, "cardPromptTitle")->text(), title);
    dialog.reject();
    EXPECT_TRUE(CardPromptService::IsCanceled());
    CardPromptService::Reset();
  });
}

/// The prompt on screen; there must not be two.
auto ShownPrompt() -> UI::SmartCardPromptDialog* {
  UI::SmartCardPromptDialog* shown = nullptr;
  for (auto* widget : QApplication::topLevelWidgets()) {
    auto* dialog = qobject_cast<UI::SmartCardPromptDialog*>(widget);
    if (dialog == nullptr || !dialog->isVisible()) continue;
    EXPECT_EQ(shown, nullptr);
    shown = dialog;
  }
  return shown;
}

void Ask(CardPrompt prompt, const QString& serial = {}) {
  emit CoreSignalStation::GetInstance() -> SignalCardPrompt(prompt, 0, serial);
}

void DeleteWhatWasClosed() {
  QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
  QCoreApplication::processEvents();
}

// An operation that waits for a card always has a prompt with its Cancel on
// screen: one operation right after another, and when the window below goes.
TEST(SmartCardPromptDialogTest, AWaitingOperationNeverLosesItsPrompt) {
  RunOnMainThread([] {
    UI::InstallSmartCardPromptHandler();
    Ask(CardPrompt::kINSERT, u"0006 00000001"_s);
    ASSERT_NE(ShownPrompt(), nullptr);

    // Closed, and asked again before the closed one is deleted.
    Ask(CardPrompt::kNONE);
    EXPECT_EQ(ShownPrompt(), nullptr);
    Ask(CardPrompt::kINSERT, u"0006 00000002"_s);
    DeleteWhatWasClosed();
    auto* second = ShownPrompt();
    ASSERT_NE(second, nullptr);
    EXPECT_TRUE(Child<QLabel>(*second, "cardPromptText")
                    ->text()
                    .contains(u"0006 00000002"_s));
    Ask(CardPrompt::kNONE);
    DeleteWhatWasClosed();

    // Over a dialog that is deleted while the card is still waited for.
    auto below = std::make_unique<QDialog>();
    below->setModal(true);
    below->show();
    Ask(CardPrompt::kWRONG_CARD, u"0006 00000003"_s);
    const auto* over = ShownPrompt();
    ASSERT_NE(over, nullptr);
    ASSERT_EQ(over->parentWidget(), below.get());
    below.reset();
    DeleteWhatWasClosed();
    auto* again = ShownPrompt();
    ASSERT_NE(again, nullptr);
    EXPECT_TRUE(Child<QLabel>(*again, "cardPromptText")
                    ->text()
                    .contains(u"0006 00000003"_s));

    // Refused by the user: it stays away.
    CardPromptService::Reset();
    again->reject();
    EXPECT_TRUE(CardPromptService::IsCanceled());
    CardPromptService::Reset();
    DeleteWhatWasClosed();
    EXPECT_EQ(ShownPrompt(), nullptr);
  });
}

TEST(SmartCardPromptDialogTest, ACardAtWorkAsksForNothing) {
  EXPECT_TRUE(UI::SmartCardPromptDialog::Asks(CardPrompt::kINSERT));
  EXPECT_TRUE(UI::SmartCardPromptDialog::Asks(CardPrompt::kWRONG_CARD));
  EXPECT_TRUE(UI::SmartCardPromptDialog::Asks(CardPrompt::kTOUCH));
  EXPECT_FALSE(UI::SmartCardPromptDialog::Asks(CardPrompt::kWORKING));
  EXPECT_FALSE(UI::SmartCardPromptDialog::Asks(CardPrompt::kNONE));
}

}  // namespace GpgFrontend::Test
