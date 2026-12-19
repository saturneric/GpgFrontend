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
#include "shot/battle/prim/Flows.h"
#include "shot/battle/prim/KeyGen.h"

/**
 * @file KeyGenBattles.cpp
 * @brief Key pairs made with the Generate Key wizard, then used.
 */

namespace GpgFrontend::Screenshot {

namespace {

using Prim::Battle;
using Prim::Op;

/**
 * @brief The wizard as a person who reads nothing goes through it, with a
 *        passphrase; the key signs with that passphrase.
 */
auto GenerateWizard(BattleContext& ctx) -> bool {
  const Prim::KeyGenSpec spec{u"Battle Wizard Person"_s,
                              u"wizard@example.net"_s, u"battle-wizard-1"_s};
  Battle b(ctx, u"Signed by a key made just now.\n"_s);
  Prim::GenerateKey(b, spec);
  b.Tick({spec.email});
  b.Answer(u"sign-passphrase"_s, {spec.passphrase});
  b.Do(Op::kSIGN);
  return b.Ok();
}

/**
 * @brief Expert Mode, a v6 key without a passphrase: it encrypts to itself
 *        and decrypts.
 */
auto GenerateExpertV6(BattleContext& ctx) -> bool {
  Prim::KeyGenSpec spec{u"Battle Version Six"_s, u"v6@example.net"_s};
  spec.expert = true;
  spec.version = 6;
  Battle b(ctx, u"To a version 6 key.\n"_s);
  Prim::GenerateKey(b, spec);
  b.Tick({spec.email});
  Prim::RoundTripText(b, Op::kENCRYPT, Op::kDECRYPT);
  return b.Ok();
}

}  // namespace

void RegisterKeyGenBattles(QList<BattleScenario>& scenarios) {
  auto windows = BattleBaseWindows();
  windows.append(u"GpgFrontend::UI::KeyGenerateWizard"_s);
  scenarios.append({u"key-generate-wizard"_s,
                    {u"smoke"_s, u"needs:pinentry"_s},
                    {BattleEngine::kGNUPG, BattleEngine::kRPGP},
                    windows,
                    GenerateWizard});
  // Only rPGP offers the key format.
  scenarios.append({u"key-generate-expert-v6"_s,
                    {u"full"_s},
                    {BattleEngine::kRPGP},
                    windows,
                    GenerateExpertV6});
}

}  // namespace GpgFrontend::Screenshot
