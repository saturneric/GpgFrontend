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
 * @file PassphraseBattles.cpp
 * @brief A key protected by a passphrase: the right one, a wrong one first,
 *        and a prompt cancelled.
 */

namespace GpgFrontend::Screenshot {

namespace {

using UI::MainWindow;

/// Peggy's key pair, from scripts/battle/gen_fixtures.sh.
const auto kPeggyEmail = u"peggy@example.org"_s;
const auto kPeggyPassphrase = u"battle-secret"_s;
const auto kPeggyKeyFile = u"battle/protected-secret.asc"_s;

const auto kText = u"Signed with a protected key.\n"_s;

auto Snapshot(BattleContext& ctx, const QString& label) {
  const auto log = ReadPinentryLog();
  ctx.Step(u"%1 pinentry=%2/%3"_s.arg(label).arg(log.answered).arg(log.asked));
}

/**
 * @brief The main window with Peggy's protected key pair imported and ticked.
 */
auto OpenWithPeggy(BattleContext& ctx) -> MainWindow* {
  auto* window = OpenBattleWindow(ctx, kText);
  const auto data = ReadFixture(ctx, kPeggyKeyFile);
  if (window == nullptr || data.isEmpty()) return nullptr;
  if (!ImportKeyData(ctx, data) ||
      !WaitKeyListed(ctx, KeyTable(window), kPeggyEmail, true,
                     u"protected-key-listed"_s) ||
      !CheckOnly(ctx, window, kPeggyEmail)) {
    return nullptr;
  }
  Snapshot(ctx, u"imported"_s);
  return window;
}

auto Sign(BattleContext& ctx, MainWindow* window)
    -> std::optional<BattleStatus> {
  auto status = RunTextOperation(ctx, window, &MainWindow::SlotSign, u"sign"_s);
  Snapshot(ctx, u"signed"_s);
  return status;
}

auto SignProtected(BattleContext& ctx) -> bool {
  auto* window = OpenWithPeggy(ctx);
  if (window == nullptr) return false;
  AnswerPassphrases(ctx, u"sign-passphrase"_s, {kPeggyPassphrase});
  const auto status = Sign(ctx, window);
  return ctx.Check(status == kINFO_ERROR_OK, u"sign-ok"_s,
                   status ? QString::number(*status) : u"none"_s);
}

/**
 * @brief A wrong passphrase, then the right one.
 *
 * GnuPG's agent asks again within the same operation. rPGP asks once per
 * operation: the wrong passphrase fails it, and signing again with the right
 * one works.
 */
auto WrongThenRight(BattleContext& ctx) -> bool {
  auto* window = OpenWithPeggy(ctx);
  if (window == nullptr) return false;
  const auto wrong = u"not-the-passphrase"_s;
  if (ctx.Engine() == BattleEngine::kRPGP) {
    AnswerPassphrases(ctx, u"wrong-passphrase"_s, {wrong});
    const auto refused = Sign(ctx, window);
    if (!ctx.Check(refused.has_value() && *refused != kINFO_ERROR_OK,
                   u"wrong-passphrase-refused"_s,
                   refused ? QString::number(*refused) : u"none"_s) ||
        !ctx.Check(EditorText(window) == kText, u"text-unchanged"_s,
                   EditorText(window).left(80))) {
      return false;
    }
    AnswerPassphrases(ctx, u"right-passphrase"_s, {kPeggyPassphrase});
    const auto status = Sign(ctx, window);
    return ctx.Check(status == kINFO_ERROR_OK, u"sign-ok-after-retry"_s,
                     status ? QString::number(*status) : u"none"_s);
  }

  AnswerPassphrases(ctx, u"sign-passphrase"_s, {wrong, kPeggyPassphrase});
  const auto status = Sign(ctx, window);
  if (!ctx.Check(status == kINFO_ERROR_OK, u"sign-ok-after-retry"_s,
                 status ? QString::number(*status) : u"none"_s)) {
    return false;
  }
  const auto log = ReadPinentryLog();
  return ctx.Check(log.answered == 2, u"asked-twice"_s,
                   u"%1 answered of %2"_s.arg(log.answered).arg(log.asked));
}

/// A cancelled prompt fails the signing, and leaves the text as it was.
auto Cancelled(BattleContext& ctx) -> bool {
  auto* window = OpenWithPeggy(ctx);
  if (window == nullptr) return false;
  AnswerPassphrases(ctx, u"sign-cancelled"_s,
                    {QString::fromLatin1(kCancelPassphrase)});
  const auto status = Sign(ctx, window);
  if (!ctx.Check(status.has_value() && *status != kINFO_ERROR_OK,
                 u"sign-not-ok"_s,
                 status ? QString::number(*status) : u"none"_s)) {
    return false;
  }
  return ctx.Check(EditorText(window) == kText, u"text-unchanged"_s,
                   EditorText(window).left(80));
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
