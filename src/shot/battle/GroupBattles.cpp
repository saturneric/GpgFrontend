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
#include "shot/battle/prim/Battle.h"
#include "shot/battle/prim/Keys.h"

/**
 * @file GroupBattles.cpp
 * @brief Key groups: made from ticked keys, encrypted to, and changed in Key
 *        Group Management.
 */

namespace GpgFrontend::Screenshot {

namespace {

using Prim::Battle;
using Prim::Op;

const auto kTeam = u"Battle Team"_s;

/// A group of the own key and the peer's: a message to the group opens with
/// the own key.
auto EncryptToGroup(BattleContext& ctx) -> bool {
  Battle b(ctx, u"To the whole team.\n"_s);
  b.NewGroup(kTeam, {b.Own(), b.Peer()});
  b.TickGroup(kTeam);
  b.Do(Op::kENCRYPT);
  b.Do(Op::kDECRYPT);
  return b.Ok();
}

/// Grace joins the group and the peer leaves it.
auto ManageMembers(BattleContext& ctx) -> bool {
  const auto grace = Prim::Grace();
  Battle b(ctx);
  b.Import(grace);
  b.NewGroup(kTeam, {b.Own(), b.Peer()});
  auto group = b.OpenGroup(kTeam);
  group.Add(grace.email);
  group.Remove(b.Peer());
  group.Close();
  QStringList want{b.Own(), grace.email};
  want.sort();
  b.Expect(b.GroupMembersOf(kTeam) == want, u"group-holds-the-new-members"_s,
           b.GroupMembersOf(kTeam).join(u','));
  return b.Ok();
}

}  // namespace

void RegisterGroupBattles(QList<BattleScenario>& scenarios) {
  auto windows = BattleBaseWindows();
  windows.append(u"GpgFrontend::UI::KeyGroupManageDialog"_s);
  const QList<BattleEngine> both{BattleEngine::kGNUPG, BattleEngine::kRPGP};
  scenarios.append({u"group-encrypt-decrypt"_s,
                    {u"smoke"_s},
                    both,
                    windows,
                    EncryptToGroup});
  scenarios.append(
      {u"group-manage-members"_s, {u"full"_s}, both, windows, ManageMembers});
}

}  // namespace GpgFrontend::Screenshot
