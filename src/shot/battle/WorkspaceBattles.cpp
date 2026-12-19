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
#include "shot/battle/prim/Ui.h"

/**
 * @file WorkspaceBattles.cpp
 * @brief The editor's tabs as a workspace: closing one with unsaved work,
 *        and unsaved work coming back after a restart.
 */

namespace GpgFrontend::Screenshot {

namespace {

using Prim::Battle;

const auto kDraft = u"A draft that was never saved."_s;
const auto kUnsavedQuestion = u"has been modified"_s;

/**
 * @brief Closing a tab with unsaved changes asks first: Cancel keeps the
 *        tab and its text, Discard closes it.
 */
auto CloseUnsaved(BattleContext& ctx) -> bool {
  Battle b(ctx);
  const auto tabs = b.TabCount();
  b.NewTab();
  b.TypeText(kDraft);
  Prim::OnMessageBox(ctx, u"unsaved-kept"_s, kUnsavedQuestion,
                     QMessageBox::Cancel);
  b.CloseTab();
  b.Expect(b.TabCount() == tabs + 1 && b.Text().contains(kDraft),
           u"cancel-kept-the-tab"_s, QString::number(b.TabCount()));
  Prim::OnMessageBox(ctx, u"unsaved-discarded"_s, kUnsavedQuestion,
                     QMessageBox::Discard);
  b.CloseTab();
  Prim::WaitFor(
      ctx, [&]() { return b.TabCount() == tabs; }, u"discard-closed-the-tab"_s,
      [&]() { return QString::number(b.TabCount()); });
  return b.Ok();
}

/// Stage 1: unsaved text in a new tab, written to the recovery cache.
auto CacheTyped(BattleContext& ctx) -> bool {
  Battle b(ctx);
  b.NewTab();
  b.TypeText(kDraft);
  b.TabsCached();
  return b.Ok();
}

/// Stage 2: the tab is back, with its text.
auto CacheRestored(BattleContext& ctx) -> bool {
  Battle b(ctx);
  b.TabHolds(kDraft, u"unsaved-tab-restored"_s);
  return b.Ok();
}

}  // namespace

void RegisterWorkspaceBattles(QList<BattleScenario>& scenarios) {
  const auto windows = BattleBaseWindows();
  // The editor is the same whichever engine the database runs on.
  scenarios.append({u"workspace-close-unsaved"_s,
                    {u"smoke"_s},
                    {BattleEngine::kRPGP},
                    windows,
                    CloseUnsaved});
  scenarios.append({u"workspace-cache-restart"_s,
                    {u"full"_s},
                    {BattleEngine::kRPGP},
                    windows,
                    CacheTyped,
                    true,
                    {CacheRestored}});
}

}  // namespace GpgFrontend::Screenshot
