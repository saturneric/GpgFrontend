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

#include <QLineEdit>
#include <QMessageBox>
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
using Prim::Op;
using Prim::Want;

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

/// The key server's search, opened by the app for a missing signer: search
/// for the fingerprint it filled in, and import the one result.
auto ImportFromOfferedSearch(Battle& b, const QString& email) -> bool {
  auto& ctx = b.Ctx();
  QWidget* frame = nullptr;
  Prim::WaitFor(
      ctx,
      [&]() {
        frame = FrameHolding(u"SearchKeyDialog"_s);
        return frame != nullptr;
      },
      u"key-server-search-offered"_s);
  auto* edit = Prim::Await<QLineEdit>(ctx, frame, By::Name(u"searchEdit"_s),
                                      u"search-edit"_s);
  auto* results = Prim::Await<QTableWidget>(
      ctx, frame, By::Name(u"tableWidget"_s), u"key-server-results"_s);
  if (!b.Expect(edit != nullptr && !edit->text().isEmpty(),
                u"fingerprint-filled-in"_s)) {
    return false;
  }
  Prim::Click(ctx, frame, By::Name(u"searchButton"_s), u"search"_s);
  Prim::WaitFor(
      ctx, [&]() { return Prim::RowHolding(results, email) >= 0; },
      u"key-server-lists-signer"_s, [&]() { return Prim::ViewText(results); });
  if (!b.Ok()) return false;
  const auto reported = Prim::OnWindow(
      ctx, u"import-report"_s, u"GpgFrontend::UI::KeyImportDetailDialog"_s,
      [](QWidget* w) { w->close(); });
  emit results->cellActivated(Prim::RowHolding(results, email), 0);
  Prim::WaitFor(
      ctx, [reported]() { return *reported; }, u"signer-import-reported"_s);
  return b.Listed(email, u"signer-listed"_s);
}

/**
 * @brief Publish the own key to the key server, then refresh Grace's from
 *        it: each reports back.
 */
auto PublishRefresh(BattleContext& ctx) -> bool {
  const auto grace = Prim::Grace();
  if (!UseDemoKeyServer(ctx)) return false;
  Battle b(ctx);
  b.Select(b.Own());
  // The mock server speaks HKP only.
  Prim::OnMessageBox(ctx, u"publish-without-verification"_s,
                     u"does not support verified publishing"_s,
                     QMessageBox::Ok);
  const auto published =
      Prim::OnDone(ctx, u"published"_s, u"uploaded to the key server"_s);
  Prim::Trigger(ctx, b.ModuleAction(u"publish_selected"_s), u"publish"_s);
  Prim::Came(ctx, published, u"publish-reported"_s);

  b.Import(grace);
  b.Select(grace.email);
  const auto refreshed = Prim::OnWindow(
      ctx, u"refresh-report"_s, u"GpgFrontend::UI::KeyImportDetailDialog"_s,
      [](QWidget* w) { w->close(); });
  Prim::Trigger(ctx, b.ModuleAction(u"refresh_selected"_s), u"refresh"_s);
  Prim::WaitFor(
      ctx, [refreshed]() { return *refreshed; }, u"refresh-reported"_s);
  b.Listed(grace.email, u"refreshed-key-listed"_s);
  return b.Ok();
}

/**
 * @brief A text signed by Grace, whose key is not here: the app offers the
 *        key server, finds her key there, and the text verifies.
 */
auto MissingSigner(BattleContext& ctx) -> bool {
  const auto grace = Prim::Grace();
  if (!UseDemoKeyServer(ctx)) return false;
  Battle b(ctx);
  b.SetText(QString::fromUtf8(b.Fixture(u"battle/signed-by-grace.asc"_s)));
  b.TickNone();
  Prim::OnMessageBox(ctx, u"missing-keys"_s, u"keys are missing"_s,
                     QMessageBox::Yes);
  b.Do(Op::kVERIFY, Want::kSIGNER_MISSING);
  // Verified again from the signed text as it was.
  b.SetText(QString::fromUtf8(b.Fixture(u"battle/signed-by-grace.asc"_s)));
  ImportFromOfferedSearch(b, grace.email);
  b.Do(Op::kVERIFY);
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
  scenarios.append({u"key-server-publish-refresh"_s,
                    {u"full"_s, u"needs:net"_s},
                    {BattleEngine::kGNUPG, BattleEngine::kRPGP},
                    windows,
                    PublishRefresh});
  scenarios.append({u"key-server-missing-signer"_s,
                    {u"full"_s, u"needs:net"_s},
                    {BattleEngine::kGNUPG, BattleEngine::kRPGP},
                    windows,
                    MissingSigner});
}

}  // namespace GpgFrontend::Screenshot
