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
#include "shot/battle/prim/Battle.h"
#include "shot/scenarios/ScenarioHelpers.h"

/**
 * @file PassphraseBattles.cpp
 * @brief A key protected by a passphrase: the right one, a wrong one first,
 *        and a prompt cancelled.
 */

namespace GpgFrontend::Screenshot {

namespace {

using Prim::Battle;
using Prim::Op;
using Prim::Want;

const auto kText = u"Signed with a protected key.\n"_s;
const auto kWrong = u"not-the-passphrase"_s;

void Snapshot(BattleContext& ctx, const QString& label) {
  const auto log = ReadPinentryLog();
  ctx.Step(u"%1 pinentry=%2/%3"_s.arg(label).arg(log.answered).arg(log.asked));
}

/// Sign with Peggy's protected key, as @p want says it ends.
auto Sign(Battle& b, Want want = Want::kOK) -> bool {
  const auto done = b.Do(Op::kSIGN, want);
  Snapshot(b.Ctx(), u"signed"_s);
  return done;
}

auto SignProtected(BattleContext& ctx) -> bool {
  const auto peggy = Prim::Peggy();
  Battle b(ctx, kText);
  b.ImportAndTick(peggy);
  b.Answer(u"sign-passphrase"_s, {peggy.passphrase});
  Sign(b);
  return b.Ok();
}

/**
 * @brief A wrong passphrase, then the right one.
 *
 * GnuPG's agent asks again within the same operation. rPGP asks once per
 * operation: the wrong passphrase fails it, and signing again with the right
 * one works.
 */
auto WrongThenRight(BattleContext& ctx) -> bool {
  const auto peggy = Prim::Peggy();
  Battle b(ctx, kText);
  b.ImportAndTick(peggy);
  if (b.Traits().reprompts_wrong_passphrase) {
    b.Answer(u"sign-passphrase"_s, {kWrong, peggy.passphrase});
    Sign(b);
    const auto log = ReadPinentryLog();
    b.Expect(log.answered == 2, u"asked-twice"_s,
             u"%1 answered of %2"_s.arg(log.answered).arg(log.asked));
    return b.Ok();
  }
  b.Answer(u"wrong-passphrase"_s, {kWrong});
  Sign(b, Want::kNOT_OK);
  b.Answer(u"right-passphrase"_s, {peggy.passphrase});
  Sign(b);
  return b.Ok();
}

/// A cancelled prompt fails the signing, and leaves the text as it was.
auto Cancelled(BattleContext& ctx) -> bool {
  Battle b(ctx, kText);
  b.ImportAndTick(Prim::Peggy());
  b.Answer(u"sign-cancelled"_s, {QString::fromLatin1(kCancelPassphrase)});
  Sign(b, Want::kNOT_OK);
  return b.Ok();
}

}  // namespace

void RegisterPassphraseBattles(QList<BattleScenario>& scenarios) {
  const auto windows = BattleBaseWindows();
  scenarios.append({u"passphrase-sign-protected"_s,
                    {u"smoke"_s, u"needs:pinentry"_s},
                    {BattleEngine::kGNUPG, BattleEngine::kRPGP},
                    windows,
                    SignProtected});
  scenarios.append({u"passphrase-wrong-then-right"_s,
                    {u"full"_s, u"needs:pinentry"_s},
                    {BattleEngine::kGNUPG, BattleEngine::kRPGP},
                    windows,
                    WrongThenRight});
  scenarios.append({u"passphrase-cancelled"_s,
                    {u"full"_s, u"needs:pinentry"_s},
                    {BattleEngine::kGNUPG, BattleEngine::kRPGP},
                    windows,
                    Cancelled});
}

}  // namespace GpgFrontend::Screenshot
