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
#include "ui/dialog/KeyGroupMetadataRules.h"

namespace GpgFrontend::Test {

namespace {

using GpgFrontend::DescribeKeyGroupMetadataProblem;
using GpgFrontend::KeyGroupMetadataProblem;
using GpgFrontend::ValidateKeyGroupMetadata;
using UI::DescribeKeyGroupCreation;
using UI::DescribeKeyGroupMembership;

}  // namespace

TEST(KeyGroupMetadataRulesTest, MembershipSummaryCountsWhatIsThere) {
  EXPECT_FALSE(DescribeKeyGroupMembership(0, 0, 0).isEmpty());

  const auto many = DescribeKeyGroupMembership(8, 2, 1);
  EXPECT_TRUE(many.contains("8"));
  EXPECT_TRUE(many.contains("2"));
  EXPECT_TRUE(many.contains("1"));
}

TEST(KeyGroupMetadataRulesTest, MembershipSummarySpellsOutSingularAndPlural) {
  // The plural forms come from the English catalog, installed beneath every
  // language; an entry missing there would show the literal "(s)".
  for (const auto& text : {DescribeKeyGroupMembership(1, 0, 0),
                           DescribeKeyGroupMembership(2, 1, 0),
                           DescribeKeyGroupMembership(0, 0, 1)}) {
    EXPECT_FALSE(text.contains("(s)")) << text.toStdString();
    EXPECT_FALSE(text.contains("%n")) << text.toStdString();
  }

  EXPECT_TRUE(DescribeKeyGroupMembership(1, 0, 0).contains("1 key"));
  EXPECT_TRUE(DescribeKeyGroupMembership(3, 0, 0).contains("3 keys"));
  EXPECT_TRUE(DescribeKeyGroupMembership(2, 1, 0).contains("1 nested group"));
  EXPECT_TRUE(DescribeKeyGroupMembership(2, 4, 0).contains("4 nested groups"));
  EXPECT_TRUE(DescribeKeyGroupMembership(2, 0, 1).contains("1 member is "));
  EXPECT_TRUE(DescribeKeyGroupMembership(2, 0, 3).contains("3 members are "));
}

TEST(KeyGroupMetadataRulesTest, MembershipSummaryStaysQuietAboutAbsentParts) {
  const auto no_nesting = DescribeKeyGroupMembership(3, 0, 0);
  EXPECT_FALSE(no_nesting.contains("nested"));
  EXPECT_FALSE(no_nesting.contains("keyring"));
}

TEST(KeyGroupMetadataRulesTest, CreationSummarySpellsOutTheCount) {
  EXPECT_TRUE(DescribeKeyGroupCreation(1).contains("1 checked key "));
  EXPECT_TRUE(DescribeKeyGroupCreation(4).contains("4 checked keys"));

  for (const auto n : {0, 1, 2}) {
    const auto text = DescribeKeyGroupCreation(n);
    EXPECT_FALSE(text.isEmpty());
    EXPECT_FALSE(text.contains("(s)")) << text.toStdString();
  }
}

}  // namespace GpgFrontend::Test
