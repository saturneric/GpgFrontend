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

#include <gtest/gtest.h>

#include "shell/rules/SmartCardKeys.h"

// What a card's keys are to the user. Matching them with the key databases,
// linking and unlinking are tested with a card (RpgpCoreTestSmartCard.cpp).

namespace GpgFrontend::Test {

namespace {

using State = Shell::CardKeyState;

auto Rows(std::initializer_list<State> states) -> QList<Shell::CardKeyRow> {
  QList<Shell::CardKeyRow> rows;
  for (const auto state : states) {
    Shell::CardKeyRow row;
    row.state = state;
    rows.append(row);
  }
  return rows;
}

}  // namespace

TEST(ShellSmartCardKeysTest, ACardIsLinkedOnlyWhereThatChangesSomething) {
  EXPECT_FALSE(Shell::CanLinkCard({}));
  EXPECT_FALSE(Shell::CanLinkCard(
      Rows({State::kNO_KEY, State::kLINKED, State::kSECRET_HERE})));
  EXPECT_TRUE(Shell::CanLinkCard(Rows({State::kLINKED, State::kNOT_LINKED})));
  // The same keys on a second card: it can take the place of the first.
  EXPECT_TRUE(Shell::CanLinkCard(Rows({State::kOTHER_CARD})));
}

TEST(ShellSmartCardKeysTest, OnlyALinkedCardIsUnlinked) {
  EXPECT_FALSE(Shell::CanUnlinkCard({}));
  EXPECT_FALSE(
      Shell::CanUnlinkCard(Rows({State::kNO_KEY, State::kNOT_LINKED,
                                 State::kOTHER_CARD, State::kSECRET_HERE})));
  EXPECT_TRUE(Shell::CanUnlinkCard(Rows({State::kNO_KEY, State::kLINKED})));
}

TEST(ShellSmartCardKeysTest, KeysNoDatabaseHasAreListedToo) {
  GpgOpenPGPCard card;
  card.card_keys_info[3].fingerprint = u"CC"_s;
  card.card_keys_info[1].fingerprint = u"AA"_s;
  card.card_keys_info[1].algo = u"Ed25519"_s;
  card.card_keys_info[2] = {};  // an empty slot
  card.uif.auth = true;

  const auto rows = Shell::DescribeCardKeys(card, {});
  ASSERT_EQ(rows.size(), 2);
  EXPECT_EQ(rows[0].slot, 1);
  EXPECT_EQ(rows[0].algorithm, u"Ed25519"_s);
  EXPECT_EQ(rows[0].state, State::kNO_KEY);
  EXPECT_FALSE(rows[0].touch);
  EXPECT_EQ(rows[1].slot, 3);
  EXPECT_TRUE(rows[1].touch);
}

}  // namespace GpgFrontend::Test
