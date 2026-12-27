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

#include "GpgCoreTest.h"
#include "SmartCardEngineScope.h"
#include "core/function/gpg/GpgAgentProcess.h"
#include "core/function/gpg/GpgAssuanHelper.h"
#include "core/function/openpgp/ChannelHandle.h"

// What GnuPG may do with smart cards while the user leaves them to the rPGP
// engine. Using a card with GnuPG needs a real one, so that is not tested here.

namespace GpgFrontend::Test {

namespace {

auto AgentPid() -> QString {
  auto& helper = GpgAssuanHelper::GetInstance(kGpgChannelForUnitTest);
  const auto [err, lines] =
      helper.SendDataCommand(GpgComponentType::kGPG_AGENT, u"GETINFO pid"_s);
  EXPECT_EQ(err, GPG_ERR_NO_ERROR);
  return lines.join(QString());
}

}  // namespace

TEST_F(GpgCoreTest, SmartCardsBelongToTheAgentOfTheDefaultDatabase) {
  if (!CanChooseSmartCardEngine()) GTEST_SKIP() << "only one engine here";

  const GpgAgentProcess of_default(DefaultChannelHandle(), {}, {});
  const GpgAgentProcess of_other(DefaultChannelHandle() + 1, {}, {});
  GpgAgentProcess told(DefaultChannelHandle() + 1, {}, {});
  told.SetSmartCards(true);
  {
    const SmartCardEngineScope engine(OpenPGPEngine::kGNUPG);
    EXPECT_TRUE(of_default.TalksToSmartCards());
    EXPECT_FALSE(of_other.TalksToSmartCards());
    EXPECT_TRUE(told.TalksToSmartCards());
  }
  const SmartCardEngineScope engine(OpenPGPEngine::kRPGP);
  EXPECT_FALSE(of_default.TalksToSmartCards());
  EXPECT_FALSE(of_other.TalksToSmartCards());
  EXPECT_FALSE(told.TalksToSmartCards());
}

// An agent does for its life what it was started with, so a change needs
// another one. Nothing else does.
TEST_F(GpgCoreTest, SmartCardsChangeHandsWithANewAgent) {
  if (!CanChooseSmartCardEngine()) GTEST_SKIP() << "only one engine here";

  const SmartCardEngineScope engine(OpenPGPEngine::kGNUPG);
  ASSERT_TRUE(ApplySmartCardEngine());
  const auto first = AgentPid();
  ASSERT_FALSE(first.isEmpty());
  ASSERT_TRUE(ApplySmartCardEngine());
  EXPECT_EQ(AgentPid(), first);

  SetSmartCardEngine(OpenPGPEngine::kRPGP);
  ASSERT_TRUE(ApplySmartCardEngine());
  const auto second = AgentPid();
  EXPECT_FALSE(second.isEmpty());
  EXPECT_NE(second, first);

  SetSmartCardEngine(OpenPGPEngine::kGNUPG);
  ASSERT_TRUE(ApplySmartCardEngine());
  EXPECT_NE(AgentPid(), second);
}

}  // namespace GpgFrontend::Test
