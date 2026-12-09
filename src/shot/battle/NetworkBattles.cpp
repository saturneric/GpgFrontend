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
#include "shot/scenarios/ScenarioHelpers.h"
#include "ui/main_window/MainWindow.h"

/**
 * @file NetworkBattles.cpp
 * @brief What reaches the network, against the runner's mock key server
 *        only.
 */

namespace GpgFrontend::Screenshot {

namespace {

/// On the mock key server and in no database a battle run starts with.
const auto kGraceEmail = u"grace@example.org"_s;

/**
 * @brief Search the key server for Grace and import her key from the
 *        results.
 */
auto KeyServerImport(BattleContext& ctx) -> bool {
  if (!UseDemoKeyServer(ctx)) return false;
  auto* window = OpenBattleWindow(ctx, QString());
  if (window == nullptr) return false;
  auto* frame = SearchKeyServerIn(ctx, window, kGraceEmail);
  if (frame == nullptr) return false;
  ctx.Step(u"key-server-searched"_s);

  auto* results = frame->findChild<QTableWidget*>(u"tableWidget"_s);
  int grace = -1;
  for (int row = 0; row < results->rowCount() && grace < 0; ++row) {
    for (int col = 0; col < results->columnCount(); ++col) {
      if (const auto* item = results->item(row, col);
          item != nullptr && item->text().contains(kGraceEmail)) {
        grace = row;
      }
    }
  }
  if (!ctx.Check(grace >= 0, u"key-server-lists-grace"_s)) return false;

  auto reported = QSharedPointer<bool>::create(false);
  ctx.Expect({u"import-report"_s, u"GpgFrontend::UI::KeyImportDetailDialog"_s,
              QRegularExpression(), [reported](QWidget* w) {
                *reported = true;
                w->close();
              }});
  if (!ctx.WaitUntil([&]() { emit results->cellActivated(grace, 0); },
                     [reported]() { return *reported; }, {},
                     u"key-server-import-reported"_s)) {
    return false;
  }
  return WaitKeyListed(ctx, KeyTable(window), kGraceEmail, true,
                       u"imported-key-listed"_s);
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
