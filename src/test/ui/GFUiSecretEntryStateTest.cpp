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
#include "ui/widgets/SecretEntryPanel.h"
#include "ui/widgets/SecretEntryState.h"

namespace GpgFrontend::Test {

namespace {

using UI::EvaluateSecretEntry;
using UI::SecretEntryInput;
using UI::SecretEntryProblem;

/// Entering a secret that already exists: one field, no floor.
auto Unlocking() -> SecretEntryInput {
  SecretEntryInput in;
  in.ask_current = true;
  in.ask_new = false;
  return in;
}

/// Choosing a new secret: a field, a confirmation, and the floor.
auto Choosing(int length, bool matches) -> SecretEntryInput {
  SecretEntryInput in;
  in.ask_new = true;
  in.min_length = 8;
  in.secret_length = length;
  in.confirm_length = matches ? length : length + 1;
  in.confirm_matches = matches;
  return in;
}

}  // namespace

// Clearing a secret field zeroes the field's own copy of the text, not only a
// copy of it: the field lets go first, so the wipe lands where it lay.
TEST(SecretEntryStateTest, ScrubbingAFieldZeroesItsOwnBuffer) {
  QMetaObject::invokeMethod(
      QCoreApplication::instance(),
      [] {
        for (const auto mode : {QLineEdit::Password, QLineEdit::Normal}) {
          QLineEdit edit;
          edit.setEchoMode(mode);
          // Built at run time, as typed text is: a literal is static data,
          // which no wipe can (or should) write to.
          edit.setText(QString(u"correct horse "_s) + u"battery staple"_s);
          int changes = 0;
          QObject::connect(&edit, &QLineEdit::textChanged,
                           [&changes]() { ++changes; });

          EXPECT_TRUE(UI::SecretEntryPanel::ScrubField(&edit))
              << "echo mode " << mode;
          EXPECT_TRUE(edit.text().isEmpty());
          EXPECT_FALSE(edit.isUndoAvailable());
          EXPECT_EQ(changes, 0) << "silent";
        }
      },
      Qt::BlockingQueuedConnection);
}

// A character outside the BMP is one character, not the two UTF-16 units it
// is stored as, so it cannot fill a minimum length on its own.
TEST(SecretEntryStateTest, LengthsCountCharactersNotUtf16Units) {
  EXPECT_EQ(UI::SecretCharacterCount(QString()), 0);
  EXPECT_EQ(UI::SecretCharacterCount(u"abc"_s), 3);
  const auto emoji = QString::fromUcs4(U"\U0001F511\U0001F511\U0001F511x");
  ASSERT_EQ(emoji.size(), 7);
  EXPECT_EQ(UI::SecretCharacterCount(emoji), 4);
  // A lone surrogate is still something typed.
  EXPECT_EQ(UI::SecretCharacterCount(QString(QChar(0xD800))), 1);
}

TEST(SecretEntryStateTest, AnUntouchedFormIsNotYetAMistake) {
  // The message row carries a dimmed hint while it has nothing to correct.
  // Reporting a problem against an empty form would replace that guidance with
  // a complaint before the user has done anything at all.
  const auto unlock = EvaluateSecretEntry(Unlocking());
  EXPECT_FALSE(unlock.acceptable);
  EXPECT_EQ(unlock.problem, SecretEntryProblem::kEmpty);

  SecretEntryInput setting;
  setting.ask_new = true;
  const auto set = EvaluateSecretEntry(setting);
  EXPECT_FALSE(set.acceptable);
  EXPECT_EQ(set.problem, SecretEntryProblem::kEmpty);
}

TEST(SecretEntryStateTest, UnlockAcceptsAnySingleCharacter) {
  // The floor governs choosing a secret, never entering one that exists. A
  // profile file sealed with four characters must stay openable, and the
  // application key's own PIN was accepted under whatever rule applied then.
  auto in = Unlocking();
  in.current_length = 1;

  const auto state = EvaluateSecretEntry(in);
  EXPECT_TRUE(state.acceptable);
  EXPECT_EQ(state.problem, SecretEntryProblem::kNone);
}

TEST(SecretEntryStateTest, ChoosingASecretRequiresTheFloor) {
  for (int length = 1; length < 8; ++length) {
    const auto state = EvaluateSecretEntry(Choosing(length, true));
    EXPECT_FALSE(state.acceptable) << "length " << length;
    EXPECT_EQ(state.problem, SecretEntryProblem::kTooShort)
        << "length " << length;
  }

  const auto at_floor = EvaluateSecretEntry(Choosing(8, true));
  EXPECT_TRUE(at_floor.acceptable);
  EXPECT_EQ(at_floor.problem, SecretEntryProblem::kNone);
}

TEST(SecretEntryStateTest, ACallerMayLowerTheFloor) {
  // The write-back prompt re-seals a file somebody already sealed, and the
  // process asking does not hold the old passphrase. Enforcing eight there
  // would make a file sealed with four impossible to write back without
  // silently giving it a new passphrase.
  auto in = Choosing(4, true);
  in.min_length = 1;

  const auto state = EvaluateSecretEntry(in);
  EXPECT_TRUE(state.acceptable);
  EXPECT_EQ(state.problem, SecretEntryProblem::kNone);
}

TEST(SecretEntryStateTest, MismatchWaitsForSomethingToCompareAgainst) {
  // Telling someone their two entries differ before they have finished typing
  // the second one is noise, not help.
  auto typing = Choosing(10, false);
  typing.confirm_length = 0;

  const auto quiet = EvaluateSecretEntry(typing);
  EXPECT_FALSE(quiet.acceptable);
  EXPECT_NE(quiet.problem, SecretEntryProblem::kMismatch);

  typing.confirm_length = 3;
  const auto loud = EvaluateSecretEntry(typing);
  EXPECT_FALSE(loud.acceptable);
  EXPECT_EQ(loud.problem, SecretEntryProblem::kMismatch);
}

TEST(SecretEntryStateTest, TooShortOutranksMismatch) {
  // Naming the deeper problem first stops the user fixing the wrong one:
  // making the two entries agree at three characters achieves nothing.
  const auto state = EvaluateSecretEntry(Choosing(3, false));
  EXPECT_FALSE(state.acceptable);
  EXPECT_EQ(state.problem, SecretEntryProblem::kTooShort);
}

TEST(SecretEntryStateTest, ChangingAlsoNeedsTheCurrentSecret) {
  auto in = Choosing(10, true);
  in.ask_current = true;

  const auto without = EvaluateSecretEntry(in);
  EXPECT_FALSE(without.acceptable);
  EXPECT_EQ(without.problem, SecretEntryProblem::kCurrentMissing);

  in.current_length = 1;
  const auto with = EvaluateSecretEntry(in);
  EXPECT_TRUE(with.acceptable);
  EXPECT_EQ(with.problem, SecretEntryProblem::kNone);
}

TEST(SecretEntryStateTest, NegativeLengthsAreTreatedAsEmpty) {
  // Nothing should ever hand this a negative length, but a rule that answers
  // an impossible input with an impossible verdict is harder to reason about
  // than one that simply treats it as the empty field it stands for.
  SecretEntryInput in;
  in.ask_new = true;
  in.secret_length = -1;
  in.confirm_length = -4;

  const auto state = EvaluateSecretEntry(in);
  EXPECT_FALSE(state.acceptable);
  EXPECT_EQ(state.problem, SecretEntryProblem::kEmpty);
}

TEST(SecretEntryStateTest, DeferredTooShortWaitsForTheCommit) {
  // The export wizard names a short passphrase once its field is left, not on
  // the first keystroke. Not acceptable either way.
  auto in = Choosing(3, true);
  in.defer_until_committed = true;

  const auto typing = EvaluateSecretEntry(in);
  EXPECT_FALSE(typing.acceptable);
  EXPECT_EQ(typing.problem, SecretEntryProblem::kPending);

  in.secret_committed = true;
  const auto left = EvaluateSecretEntry(in);
  EXPECT_FALSE(left.acceptable);
  EXPECT_EQ(left.problem, SecretEntryProblem::kTooShort);
}

TEST(SecretEntryStateTest, DeferredMismatchWaitsForAFullConfirmation) {
  auto in = Choosing(10, false);
  in.defer_until_committed = true;
  in.secret_committed = true;

  // Still typing the confirmation: shorter than the secret, not yet left.
  in.confirm_length = 4;
  EXPECT_EQ(EvaluateSecretEntry(in).problem, SecretEntryProblem::kPending);

  // As long as the secret: there is nothing more to wait for.
  in.confirm_length = 10;
  EXPECT_EQ(EvaluateSecretEntry(in).problem, SecretEntryProblem::kMismatch);

  // Left early: the user has said they are finished.
  in.confirm_length = 4;
  in.confirm_committed = true;
  EXPECT_EQ(EvaluateSecretEntry(in).problem, SecretEntryProblem::kMismatch);
}

TEST(SecretEntryStateTest, DeferralNeverChangesAcceptance) {
  for (int length = 0; length < 12; ++length) {
    for (const auto matches : {false, true}) {
      auto in = Choosing(length, matches);
      const auto eager = EvaluateSecretEntry(in);
      in.defer_until_committed = true;
      EXPECT_EQ(EvaluateSecretEntry(in).acceptable, eager.acceptable)
          << "length " << length;
    }
  }
}

TEST(SecretEntryStateTest, DeferralDoesNotScoldAnEmptyForm) {
  SecretEntryInput in;
  in.ask_new = true;
  in.defer_until_committed = true;
  in.secret_committed = true;
  in.confirm_committed = true;

  EXPECT_EQ(EvaluateSecretEntry(in).problem, SecretEntryProblem::kEmpty);
}

}  // namespace GpgFrontend::Test
