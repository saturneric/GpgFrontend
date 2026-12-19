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
#include "shot/battle/prim/Ui.h"

/**
 * @file TextBattles.cpp
 * @brief Text operations on the editor: each one and its way back.
 */

namespace GpgFrontend::Screenshot {

namespace {

using Prim::Battle;
using Prim::Op;
using Prim::Want;

const auto kPlainText =
    u"Battle test message.\n"
    u"Second line, with umlauts: äöü and a CJK word: 密码.\n"_s;

const auto kSymmetricPassphrase = u"battle-symmetric-1"_s;

auto EncryptDecrypt(BattleContext& ctx) -> bool {
  Battle b(ctx, kPlainText);
  b.Tick({b.Own()});
  Prim::RoundTripText(b, Op::kENCRYPT, Op::kDECRYPT);
  return b.Ok();
}

auto SignVerify(BattleContext& ctx) -> bool {
  Battle b(ctx, kPlainText);
  b.Tick({b.Own()});
  b.Do(Op::kSIGN);
  b.Do(Op::kVERIFY);
  return b.Ok();
}

auto EncryptSignDecryptVerify(BattleContext& ctx) -> bool {
  Battle b(ctx, kPlainText);
  b.Tick({b.Own()});
  Prim::RoundTripText(b, Op::kENCRYPT_SIGN, Op::kDECRYPT_VERIFY);
  return b.Ok();
}

/// A signed text changed after signing must not verify as good.
auto TamperedSignature(BattleContext& ctx) -> bool {
  Battle b(ctx, kPlainText);
  b.Tick({b.Own()});
  b.Do(Op::kSIGN);
  b.TextHas(u"Battle test message"_s, u"signed-text-is-cleartext"_s);
  b.SetText(
      b.Text().replace(u"Battle test message"_s, u"Battle test messagE"_s));
  b.Do(Op::kVERIFY, Want::kNOT_OK);
  return b.Ok();
}

/// No key ticked: the text is encrypted to a passphrase, and opens with it.
auto Symmetric(BattleContext& ctx) -> bool {
  Battle b(ctx, kPlainText);
  b.SymmetricEncrypt(kSymmetricPassphrase);
  b.SymmetricDecrypt(kSymmetricPassphrase);
  return b.Ok();
}

}  // namespace

void RegisterTextBattles(QList<BattleScenario>& scenarios) {
  const auto windows = BattleBaseWindows();
  scenarios.append({u"text-encrypt-decrypt"_s,
                    {u"smoke"_s},
                    {BattleEngine::kGNUPG, BattleEngine::kRPGP},
                    windows,
                    EncryptDecrypt});
  scenarios.append({u"text-sign-verify"_s,
                    {u"smoke"_s},
                    {BattleEngine::kGNUPG, BattleEngine::kRPGP},
                    windows,
                    SignVerify});
  scenarios.append({u"text-encrypt-sign-decrypt-verify"_s,
                    {u"smoke"_s},
                    {BattleEngine::kGNUPG, BattleEngine::kRPGP},
                    windows,
                    EncryptSignDecryptVerify});
  scenarios.append({u"text-symmetric"_s,
                    {u"smoke"_s, u"needs:pinentry"_s},
                    {BattleEngine::kGNUPG, BattleEngine::kRPGP},
                    windows,
                    Symmetric});
  scenarios.append({u"text-tampered-signature"_s,
                    {u"full"_s},
                    {BattleEngine::kGNUPG, BattleEngine::kRPGP},
                    windows,
                    TamperedSignature});
}

}  // namespace GpgFrontend::Screenshot
