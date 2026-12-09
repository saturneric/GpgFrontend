/**
 * Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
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

#include "shot/battle/BattleScenario.h"
#include "shot/battle/BattleSteps.h"
#include "shot/scenarios/ScenarioHelpers.h"
#include "ui/main_window/MainWindow.h"

/**
 * @file ProfileBattles.cpp
 * @brief What a profile keeps from one start to the next. Each scenario here
 *        has stages, each a process of its own on the same profile.
 */

namespace GpgFrontend::Screenshot {

namespace {

/// On the mock key server and in no database a battle run starts with.
const auto kGraceEmail = u"grace@example.org"_s;
const auto kGraceKeyFile =
    u"../keyserver/3818A814A0DE75F628AF39C9F32819327EBEC29F.asc"_s;

/// Stage 1: import a key.
auto ImportBeforeRestart(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, u"before the restart"_s);
  const auto data = ReadFixture(ctx, kGraceKeyFile);
  if (window == nullptr || data.isEmpty()) return false;
  return ImportKeyData(ctx, data) &&
         WaitKeyListed(ctx, KeyTable(window), kGraceEmail, true,
                       u"imported-key-listed"_s);
}

/// Stage 2: the key is still there, and the demo keys with it.
auto KeyAfterRestart(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, u"after the restart"_s);
  if (window == nullptr) return false;
  return WaitKeyListed(ctx, KeyTable(window), kGraceEmail, true,
                       u"imported-key-kept"_s) &&
         WaitKeyListed(ctx, KeyTable(window), ctx.Keys().own_email, true,
                       u"demo-key-kept"_s);
}

}  // namespace

void RegisterProfileBattles(QList<BattleScenario>& scenarios) {
  BattleScenario keeps_key{u"profile-restart-keeps-key"_s,
                           {u"smoke"_s},
                           {BattleEngine::kGNUPG, BattleEngine::kRPGP},
                           BattleBaseWindows(),
                           ImportBeforeRestart};
  keeps_key.next_stages = {KeyAfterRestart};
  scenarios.append(keeps_key);
}

}  // namespace GpgFrontend::Screenshot
