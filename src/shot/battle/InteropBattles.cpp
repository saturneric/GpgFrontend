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
 * @file InteropBattles.cpp
 * @brief One key pair in a GnuPG and an rPGP database: what one engine makes,
 *        the other reads.
 */

namespace GpgFrontend::Screenshot {

namespace {

using UI::MainWindow;

const auto kPeggyEmail = u"peggy@example.org"_s;
const auto kPeggyPassphrase = u"battle-secret"_s;
const auto kPeggyKeyFile = u"battle/protected-secret.asc"_s;
/// The built-in database, in the key list's database menu.
const auto kGnuPGDatabase = u"Built-in"_s;
/// A key the built-in database is seeded with.
const auto kAliceEmail = u"alice@example.com"_s;

const auto kText = u"From one engine to the other.\n"_s;

auto Status(const std::optional<BattleStatus>& status) -> QString {
  return status ? QString::number(*status) : u"none"_s;
}

/// Peggy's key pair imported into the database the list shows, and ticked.
auto ImportPeggyHere(BattleContext& ctx, MainWindow* window,
                     const QByteArray& data, const QString& where) -> bool {
  return ImportKeyData(ctx, data) &&
         WaitKeyListed(ctx, KeyTable(window), kPeggyEmail, true,
                       u"key-listed-in-"_s + where) &&
         CheckOnly(ctx, window, kPeggyEmail);
}

/// Switch to database @p name, which @p only_there tells apart: Peggy is in
/// both, and a wait on her would end before the list was refilled.
auto SwitchTo(BattleContext& ctx, MainWindow* window, const QString& name,
              const QString& only_there) -> bool {
  if (!SwitchDatabaseIn(ctx, window, KeyTable(window), name, only_there)) {
    return false;
  }
  ctx.Step(u"database:"_s + name);
  return CheckOnly(ctx, window, kPeggyEmail);
}

auto AcrossEngines(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, kText);
  const auto data = ReadFixture(ctx, kPeggyKeyFile);
  if (window == nullptr || data.isEmpty()) return false;
  const auto rpgp_db = ctx.Keys().database_name;

  // The run starts on the rPGP database; the GnuPG one is the built-in.
  if (!ImportPeggyHere(ctx, window, data, u"rpgp"_s) ||
      !SwitchDatabaseIn(ctx, window, KeyTable(window), kGnuPGDatabase,
                        kAliceEmail) ||
      !ImportPeggyHere(ctx, window, data, u"gnupg"_s)) {
    return false;
  }

  // GnuPG encrypts, rPGP decrypts.
  const auto encrypted =
      RunTextOperation(ctx, window, &MainWindow::SlotEncrypt, u"encrypt"_s);
  if (!ctx.Check(encrypted == kINFO_ERROR_OK, u"gnupg-encrypt-ok"_s,
                 Status(encrypted)) ||
      !SwitchTo(ctx, window, rpgp_db, ctx.Keys().own_email)) {
    return false;
  }
  AnswerPassphrases(ctx, u"rpgp-decrypt-passphrase"_s, {kPeggyPassphrase});
  const auto decrypted =
      RunTextOperation(ctx, window, &MainWindow::SlotDecrypt, u"decrypt"_s);
  if (!ctx.Check(decrypted == kINFO_ERROR_OK, u"rpgp-decrypt-ok"_s,
                 Status(decrypted)) ||
      !ctx.Check(EditorText(window).contains(kText.trimmed()),
                 u"rpgp-decrypted-text"_s, EditorText(window).left(80))) {
    return false;
  }

  // rPGP signs, GnuPG verifies. Signing unlocks another subkey: rPGP asks
  // again.
  AnswerPassphrases(ctx, u"rpgp-sign-passphrase"_s, {kPeggyPassphrase});
  const auto signed_status =
      RunTextOperation(ctx, window, &MainWindow::SlotSign, u"sign"_s);
  if (!ctx.Check(signed_status == kINFO_ERROR_OK, u"rpgp-sign-ok"_s,
                 Status(signed_status)) ||
      !SwitchTo(ctx, window, kGnuPGDatabase, kAliceEmail)) {
    return false;
  }
  const auto verified =
      RunTextOperation(ctx, window, &MainWindow::SlotVerify, u"verify"_s);
  return ctx.Check(verified == kINFO_ERROR_OK, u"gnupg-verify-ok"_s,
                   Status(verified));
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
