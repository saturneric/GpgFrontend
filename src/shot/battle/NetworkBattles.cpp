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

#include <QTableWidget>

#include "shot/battle/BattleScenario.h"
#include "shot/battle/BattleSteps.h"
#include "shot/battle/prim/Battle.h"
#include "shot/battle/prim/Ui.h"
#include "shot/scenarios/ScenarioHelpers.h"

/**
 * @file NetworkBattles.cpp
 * @brief What reaches the network, against the runner's mock key server
 *        only.
 */

namespace GpgFrontend::Screenshot {

namespace {

using Prim::Battle;
using Prim::By;

/**
 * @brief Search the key server for Grace and import her key from the
 *        results.
 */
auto KeyServerImport(BattleContext& ctx) -> bool {
  // On the mock key server and in no database a battle run starts with.
  const auto grace = Prim::Grace().email;
  if (!UseDemoKeyServer(ctx)) return false;
  Battle b(ctx);
  auto* frame = b.Ok() ? SearchKeyServerIn(ctx, b.Window(), grace) : nullptr;
  auto* results = Prim::Await<QTableWidget>(
      ctx, frame, By::Name(u"tableWidget"_s), u"key-server-results"_s);
  const auto row = results != nullptr ? Prim::RowHolding(results, grace) : -1;
  if (!b.Expect(row >= 0, u"key-server-lists-grace"_s,
                results != nullptr ? Prim::ViewText(results) : QString())) {
    return false;
  }

  const auto reported = Prim::OnWindow(
      ctx, u"import-report"_s, u"GpgFrontend::UI::KeyImportDetailDialog"_s,
      [](QWidget* w) { w->close(); });
  emit results->cellActivated(row, 0);
  Prim::WaitFor(
      ctx, [reported]() { return *reported; }, u"key-server-import-reported"_s);
  b.Listed(grace, u"imported-key-listed"_s);
  return b.Ok();
}

}  // namespace

void RegisterNetworkBattles(QList<BattleScenario>& scenarios) {
  auto windows = BattleBaseWindows();
  windows.append(QString::fromLatin1(kNativeDialogClass));
  scenarios.append({u"key-server-search-import"_s,
                    {u"full"_s, u"needs:net"_s},
                    {BattleEngine::kGNUPG, BattleEngine::kRPGP},
                    windows,
                    KeyServerImport});
}

}  // namespace GpgFrontend::Screenshot
