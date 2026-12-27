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
#include "ui/function/SmartCards.h"

namespace GpgFrontend::Test {

namespace {

template <typename T>
auto Child(const QObject& parent, const char* name) -> T* {
  auto* child = parent.findChild<T*>(QString::fromLatin1(name));
  EXPECT_NE(child, nullptr) << name;
  return child;
}

}  // namespace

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
