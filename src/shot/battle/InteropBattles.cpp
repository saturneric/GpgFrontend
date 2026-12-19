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
#include "shot/scenarios/ScenarioHelpers.h"

/**
 * @file InteropBattles.cpp
 * @brief One key pair in a GnuPG and an rPGP database: what one engine makes,
 *        the other reads.
 */

namespace GpgFrontend::Screenshot {

namespace {

using Prim::Battle;
using Prim::Op;

/// The built-in database, in the key list's database menu.
const auto kGnuPGDatabase = u"Built-in"_s;
/// A key the built-in database is seeded with.
const auto kAliceEmail = u"alice@example.com"_s;

const auto kText = u"From one engine to the other.\n"_s;

auto AcrossEngines(BattleContext& ctx) -> bool {
  const auto peggy = Prim::Peggy();
  const auto rpgp_db = ctx.Keys().database_name;
  Battle b(ctx, kText);

  // The run starts on the rPGP database; the GnuPG one is the built-in.
  // Peggy is in both, so each switch waits on a key only the other has.
  b.Import(peggy);
  b.SwitchDatabase(kGnuPGDatabase, kAliceEmail);
  b.ImportAndTick(peggy);

  // GnuPG encrypts, rPGP decrypts.
  b.Do(Op::kENCRYPT);
  b.SwitchDatabase(rpgp_db, b.Own());
  b.Tick({peggy.email});
  b.Answer(u"rpgp-decrypt-passphrase"_s, {peggy.passphrase});
  b.Do(Op::kDECRYPT);

  // rPGP signs, GnuPG verifies. Signing unlocks another subkey: rPGP asks
  // again.
  b.Answer(u"rpgp-sign-passphrase"_s, {peggy.passphrase});
  b.Do(Op::kSIGN);
  b.SwitchDatabase(kGnuPGDatabase, kAliceEmail);
  b.Tick({peggy.email});
  b.Do(Op::kVERIFY);
  return b.Ok();
}

}  // namespace

void RegisterInteropBattles(QList<BattleScenario>& scenarios) {
  // Runs on the rPGP engine's database, with the built-in GnuPG one beside
  // it. No GnuPG step asks for a passphrase.
  scenarios.append({u"interop-gnupg-rpgp"_s,
                    {u"smoke"_s},
                    {BattleEngine::kRPGP},
                    BattleBaseWindows(),
                    AcrossEngines});
}

}  // namespace GpgFrontend::Screenshot
