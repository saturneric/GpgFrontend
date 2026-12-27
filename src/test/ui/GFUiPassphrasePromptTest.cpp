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
#include "core/model/GpgPassphraseContext.h"
#include "shell/rules/PassphraseEntryRules.h"
#include "ui/dialog/PassphraseDialog.h"
#include "ui/function/PassphrasePrompt.h"

namespace GpgFrontend::Test {

namespace {

using Context = QSharedPointer<GpgPassphraseContext>;

auto MakeRequest() -> Context {
  return QSharedPointer<GpgPassphraseContext>::create(0, nullptr);
}

}  // namespace

// Operations running at once each ask; a second prompt waits for the first to
// close instead of stacking on top of it.
TEST(SerialPromptQueueTest, ARequestWhileOneIsShownWaitsForItToClose) {
  const auto a = MakeRequest();
  const auto b = MakeRequest();
  const auto c = MakeRequest();
  QList<Context> shown;
  int depth = 0;
  int max_depth = 0;

  UI::SerialPromptQueue* queue_ptr = nullptr;
  UI::SerialPromptQueue queue([&](const Context& ctx) {
    max_depth = std::max(max_depth, ++depth);
    shown.append(ctx);
    // What the modal loop of a shown prompt delivers.
    if (ctx == a) {
      queue_ptr->Request(b);
      queue_ptr->Request(c);
      EXPECT_EQ(queue_ptr->Waiting(), 2);
    }
    --depth;
  });
  queue_ptr = &queue;

  queue.Request(a);

  EXPECT_EQ(shown, (QList<Context>{a, b, c}));
  EXPECT_EQ(max_depth, 1);
  EXPECT_EQ(queue.Waiting(), 0);
}

// A request the service closed while it waited (its operation gave up, or the
// prompts were closed) is never shown.
TEST(SerialPromptQueueTest, ARequestClosedWhileItWaitedIsNeverShown) {
  const auto a = MakeRequest();
  const auto b = MakeRequest();
  const auto c = MakeRequest();
  QList<Context> shown;

  UI::SerialPromptQueue* queue_ptr = nullptr;
  UI::SerialPromptQueue queue([&](const Context& ctx) {
    shown.append(ctx);
    if (ctx == a) {
      queue_ptr->Request(b);
      queue_ptr->Request(c);
      queue_ptr->Drop(b);
    }
  });
  queue_ptr = &queue;

  queue.Request(a);

  EXPECT_EQ(shown, (QList<Context>{a, c}));
}

// Once idle again, the next request is shown at once.
TEST(SerialPromptQueueTest, ARequestToAnIdleQueueIsShownAtOnce) {
  const auto a = MakeRequest();
  const auto b = MakeRequest();
  QList<Context> shown;
  UI::SerialPromptQueue queue([&](const Context& ctx) { shown.append(ctx); });

  queue.Request(a);
  EXPECT_EQ(shown, (QList<Context>{a}));
  queue.Request(b);
  EXPECT_EQ(shown, (QList<Context>{a, b}));

  // Dropping what is not waiting changes nothing.
  queue.Drop(a);
  EXPECT_EQ(queue.Waiting(), 0);
}

// The prompt for a smart card's PIN names the card, sends nothing that is too
// short to be one, and says when wrong ones were used up. A wrong passphrase
// costs nothing, so its prompt says less.
TEST(PassphraseDialogTest, APinPromptNamesTheCardAndTheTriesLeft) {
  RunOnMainThread([] {
    const auto request = MakeRequest();
    request->SetCardPin(u"0006 12345678"_s, 1);
    const UI::PassphraseDialog dialog(request);

    const auto labels = dialog.findChildren<QLabel*>();
    EXPECT_TRUE(std::any_of(labels.begin(), labels.end(), [](auto* label) {
      return label->text().contains(u"0006 12345678"_s);
    }));
    // Not the passphrase of a message, which is the other thing asked for
    // without a key.
    EXPECT_FALSE(std::any_of(labels.begin(), labels.end(), [](auto* label) {
      return label->text().contains(
          Shell::DescribePassphrasePurpose(false, false, {}));
    }));
    const auto* tries = dialog.findChild<QLabel*>(u"retryLabel"_s);
    ASSERT_NE(tries, nullptr);
    EXPECT_FALSE(tries->text().isEmpty());

    auto* edit = dialog.findChild<QLineEdit*>(u"passwordEdit"_s);
    const auto* ok = dialog.findChild<QPushButton*>(u"okButton"_s);
    ASSERT_NE(edit, nullptr);
    ASSERT_NE(ok, nullptr);
    EXPECT_FALSE(ok->isEnabled());
    edit->setText(u"12345"_s);
    EXPECT_FALSE(ok->isEnabled());
    edit->setText(u"123456"_s);
    EXPECT_TRUE(ok->isEnabled());
  });
}

// Each code of a card goes by its name. A new one is typed twice, and is not
// sent while it is too short or the two differ.
TEST(PassphraseDialogTest, TheCodesOfACardAreToldApart) {
  RunOnMainThread([] {
    QSet<QString> titles;
    for (const auto code :
         {CardCode::kPIN, CardCode::kRESET_CODE, CardCode::kADMIN_PIN}) {
      const auto request = MakeRequest();
      request->SetCardPin(u"0006 12345678"_s, 3, code);
      const UI::PassphraseDialog dialog(request);
      titles.insert(dialog.windowTitle());
      auto* edit = dialog.findChild<QLineEdit*>(u"passwordEdit"_s);
      const auto* ok = dialog.findChild<QPushButton*>(u"okButton"_s);
      ASSERT_NE(edit, nullptr);
      ASSERT_NE(ok, nullptr);
      edit->setText(u"1234567"_s);
      EXPECT_EQ(ok->isEnabled(), code == CardCode::kPIN);
      edit->setText(u"12345678"_s);
      EXPECT_TRUE(ok->isEnabled());
    }
    EXPECT_EQ(titles.size(), 3);
  });
}

TEST(PassphraseDialogTest, APinPromptIsQuietUntilATryWasUsed) {
  RunOnMainThread([] {
    const auto request = MakeRequest();
    request->SetCardPin(u"0006 12345678"_s, 3);
    const UI::PassphraseDialog dialog(request);
    EXPECT_EQ(dialog.findChild<QLabel*>(u"retryLabel"_s), nullptr);

    // An ordinary prompt sends an empty passphrase if the user wants to.
    const UI::PassphraseDialog plain(MakeRequest());
    const auto* ok = plain.findChild<QPushButton*>(u"okButton"_s);
    ASSERT_NE(ok, nullptr);
    EXPECT_TRUE(ok->isEnabled());
  });
}

}  // namespace GpgFrontend::Test
