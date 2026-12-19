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
 * @file FileBattles.cpp
 * @brief File operations, each with its way back, on files the run writes.
 */

namespace GpgFrontend::Screenshot {

namespace {

using Prim::Battle;
using Prim::Op;
using Prim::Want;

const auto kSymmetricPassphrase = u"battle-symmetric-1"_s;

auto EncryptDecrypt(BattleContext& ctx) -> bool {
  Battle b(ctx, u"file encrypt"_s);
  b.Tick({b.Own()});
  Prim::RoundTripFile(b, Op::kENCRYPT, Op::kDECRYPT, true,
                      Prim::BinaryFileData());
  return b.Ok();
}

auto SignVerify(BattleContext& ctx) -> bool {
  Battle b(ctx, u"file sign"_s);
  b.Tick({b.Own()});
  const auto [plain, signature] =
      Prim::SignFileDetached(b, Prim::BinaryFileData());
  b.DoFiles(Op::kVERIFY, {signature}, {plain});
  return b.Ok();
}

/// A file changed after it was signed must not verify as good.
auto TamperedDetached(BattleContext& ctx) -> bool {
  Battle b(ctx, u"file tampered"_s);
  b.Tick({b.Own()});
  auto data = Prim::BinaryFileData();
  const auto [plain, signature] = Prim::SignFileDetached(b, data);
  data[0] = 'b';
  b.WriteFile(u"plain.bin"_s, data);
  b.DoFiles(Op::kVERIFY, {signature}, {plain}, true, Want::kNOT_OK);
  return b.Ok();
}

auto EncryptSignDecryptVerify(BattleContext& ctx) -> bool {
  Battle b(ctx, u"file encrypt sign"_s);
  b.Tick({b.Own()});
  Prim::RoundTripFile(b, Op::kENCRYPT_SIGN, Op::kDECRYPT_VERIFY, false,
                      Prim::BinaryFileData());
  return b.Ok();
}

/// No key ticked: the file is encrypted to a passphrase, and opens with it.
auto Symmetric(BattleContext& ctx) -> bool {
  Battle b(ctx, u"file symmetric"_s);
  b.TickNone();
  const auto data = Prim::BinaryFileData();
  const auto plain = b.WriteFile(u"plain.bin"_s, data);
  const auto sealed = plain + u".asc"_s;
  b.Answer(u"symmetric-new"_s, {kSymmetricPassphrase});
  b.DoFiles(Op::kENCRYPT, {plain}, {sealed});
  // GnuPG's agent may still hold the passphrase and not ask again.
  b.Answer(u"symmetric-open"_s, {kSymmetricPassphrase});
  const auto opened = plain + u".out"_s;
  b.DoFiles(Op::kDECRYPT, {sealed}, {opened});
  b.FileIs(opened, data, u"decrypted-bytes-match"_s);
  return b.Ok();
}

}  // namespace

void RegisterFileBattles(QList<BattleScenario>& scenarios) {
  const auto windows = BattleBaseWindows();
  const QList<BattleEngine> both{BattleEngine::kGNUPG, BattleEngine::kRPGP};
  scenarios.append(
      {u"file-encrypt-decrypt"_s, {u"smoke"_s}, both, windows, EncryptDecrypt});
  scenarios.append(
      {u"file-sign-verify"_s, {u"smoke"_s}, both, windows, SignVerify});
  scenarios.append({u"file-encrypt-sign-decrypt-verify"_s,
                    {u"full"_s},
                    both,
                    windows,
                    EncryptSignDecryptVerify});
  scenarios.append({u"file-tampered-detached"_s,
                    {u"full"_s},
                    both,
                    windows,
                    TamperedDetached});
  scenarios.append({u"file-symmetric"_s,
                    {u"full"_s, u"needs:pinentry"_s},
                    both,
                    windows,
                    Symmetric});
}

}  // namespace GpgFrontend::Screenshot
