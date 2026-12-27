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

#include "shell/rules/PassphraseEntryRules.h"

namespace GpgFrontend::Test {

using Shell::CheckPassphraseEntry;
using Shell::DescribePassphraseEntryProblem;
using Shell::PassphraseEntryProblem;

TEST(ShellPassphraseEntryRulesTest, AnOrdinaryPromptSendsWhatWasTyped) {
  // An empty answer included: whether it unlocks anything is the engine's.
  EXPECT_EQ(CheckPassphraseEntry({}, {}, false), PassphraseEntryProblem::kNone);
  EXPECT_EQ(CheckPassphraseEntry(u"a"_s, u"b"_s, false),
            PassphraseEntryProblem::kNone);
}

TEST(ShellPassphraseEntryRulesTest, ANewPassphraseIsTypedTwiceAlike) {
  EXPECT_EQ(CheckPassphraseEntry({}, {}, true), PassphraseEntryProblem::kEmpty);
  EXPECT_EQ(CheckPassphraseEntry(u"one"_s, u"two"_s, true),
            PassphraseEntryProblem::kMismatch);
  EXPECT_EQ(CheckPassphraseEntry(u"same"_s, u"same"_s, true),
            PassphraseEntryProblem::kNone);
}

TEST(ShellPassphraseEntryRulesTest, EveryProblemIsSaid) {
  EXPECT_TRUE(DescribePassphraseEntryProblem(PassphraseEntryProblem::kNone)
                  .text.isEmpty());
  for (const auto problem :
       {PassphraseEntryProblem::kEmpty, PassphraseEntryProblem::kMismatch}) {
    const auto words = DescribePassphraseEntryProblem(problem);
    EXPECT_FALSE(words.title.isEmpty());
    EXPECT_FALSE(words.text.isEmpty());
  }
}

TEST(ShellPassphraseEntryRulesTest, AKeyWithoutPassphraseIsWarnedOf) {
  EXPECT_TRUE(Shell::NoPassphraseKeyWarning().contains(u"passphrase"_s));
}

// A smart card blocks its PIN after three wrong ones: said once there was one,
// and not in a prompt that has nothing to warn of.
TEST(ShellPassphraseEntryRulesTest, APinPromptSaysHowManyTriesAreLeft) {
  using Shell::CardPinTriesLine;
  EXPECT_TRUE(CardPinTriesLine(3).isEmpty());
  EXPECT_TRUE(CardPinTriesLine(-1).isEmpty()) << "not known";
  EXPECT_TRUE(CardPinTriesLine(2).contains(u"2"_s));
  EXPECT_FALSE(CardPinTriesLine(1).isEmpty());
  EXPECT_NE(CardPinTriesLine(1), CardPinTriesLine(2));
}

// A card has three codes, and one blocked is not the others.
TEST(ShellPassphraseEntryRulesTest, EachCodeOfACardHasItsNameAndLength) {
  QSet<QString> names;
  QSet<QString> blocked;
  for (const auto code :
       {CardCode::kPIN, CardCode::kRESET_CODE, CardCode::kADMIN_PIN}) {
    names.insert(Shell::CardCodeName(code));
    blocked.insert(Shell::CardPinTriesLine(1, code));
    EXPECT_EQ(Shell::CardCodeMinLength(code), code == CardCode::kPIN ? 6 : 8);
  }
  EXPECT_EQ(names.size(), 3);
  EXPECT_EQ(blocked.size(), 3);
}

// What a prompt asks for, said in words rather than the engine's own name
// for it, which the desktop showed as it was ("Passphrase info: ...").
TEST(ShellPassphraseEntryRulesTest, APromptSaysWhatThePassphraseIsFor) {
  using Shell::DescribePassphrasePurpose;
  // An existing key's: the key is shown instead.
  EXPECT_TRUE(
      DescribePassphrasePurpose(false, true, u"DECRYPTION"_s).isEmpty());
  EXPECT_EQ(DescribePassphrasePurpose(false, false, u"DECRYPTION"_s),
            u"The passphrase this message was encrypted with."_s);
  EXPECT_EQ(DescribePassphrasePurpose(true, true, {}),
            u"To set a new passphrase for this key"_s);
  EXPECT_EQ(DescribePassphrasePurpose(true, false, u"Generate Primary Key"_s),
            u"To protect the new key"_s);
  EXPECT_EQ(DescribePassphrasePurpose(true, false, u"Generate Subkey"_s),
            u"To protect the new subkey"_s);
  // Never the engine's words themselves.
  EXPECT_FALSE(DescribePassphrasePurpose(true, false, u"Generate Primary Key"_s)
                   .contains(u"Generate"_s));
  EXPECT_FALSE(Shell::PassphraseRetryLine().isEmpty());
}

}  // namespace GpgFrontend::Test
