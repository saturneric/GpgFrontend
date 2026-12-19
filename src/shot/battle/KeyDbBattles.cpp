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
#include "shot/battle/prim/App.h"
#include "shot/battle/prim/Battle.h"
#include "shot/battle/prim/Ui.h"

/**
 * @file KeyDbBattles.cpp
 * @brief Where keys live: key databases added, switched between, recycled
 *        and restored, and profiles made and deleted.
 */

namespace GpgFrontend::Screenshot {

namespace {

using Prim::Battle;
using Prim::KeyDatabasesPage;

constexpr auto kKeyDatabasesTab = "GpgFrontend::UI::KeyDatabasesTab";

/// Add the key database @p name from Settings, applied on OK.
auto AddDatabase(Battle& b, const QString& name) -> bool {
  auto settings = b.OpenSettings(kKeyDatabasesTab);
  KeyDatabasesPage(settings).Add(name);
  settings.Ok();
  return Prim::WaitFor(
      b.Ctx(), [&]() { return b.DatabaseOffered(name); },
      u"database-offered:"_s + name);
}

/**
 * @brief A new key database: switched to, it is empty and takes a key that
 *        the run's own database does not get.
 */
auto AddSwitch(BattleContext& ctx) -> bool {
  const auto name = u"Battle Second"_s;
  const auto grace = Prim::Grace();
  const auto home = ctx.Keys().database_name.isEmpty()
                        ? u"Built-in"_s
                        : ctx.Keys().database_name;
  Battle b(ctx);
  AddDatabase(b, name);
  b.SwitchDatabase(name, {});
  b.Expect(!b.InDatabase(b.Own()), u"new-database-is-empty"_s);
  b.Import(grace);
  b.SwitchDatabase(home, b.Own());
  b.Expect(!b.InDatabase(grace.email), u"key-stayed-in-new-database"_s);
  return b.Ok();
}

/// A key database moved to the Recycle Bin is no longer offered; restored,
/// it is offered again.
auto RecycleRestore(BattleContext& ctx) -> bool {
  const auto name = u"Battle Spare"_s;
  Battle b(ctx);
  AddDatabase(b, name);

  auto recycle = b.OpenSettings(kKeyDatabasesTab);
  KeyDatabasesPage(recycle).MoveToRecycleBin(name);
  recycle.Ok();
  Prim::WaitFor(
      ctx, [&]() { return !b.DatabaseOffered(name); },
      u"recycled-database-not-offered"_s);

  auto restore = b.OpenSettings(kKeyDatabasesTab);
  KeyDatabasesPage(restore).Restore(name);
  restore.Ok();
  Prim::WaitFor(
      ctx, [&]() { return b.DatabaseOffered(name); },
      u"restored-database-offered"_s);
  return b.Ok();
}

/// A new profile, not opened, then deleted from Profiles On This Computer.
auto ProfileNewDelete(BattleContext& ctx) -> bool {
  const auto name = u"Battle Spare Profile"_s;
  Battle b(ctx);
  Prim::CreateProfile(b, name);
  Prim::DeleteProfile(b, name);
  return b.Ok();
}

}  // namespace

void RegisterKeyDbBattles(QList<BattleScenario>& scenarios) {
  auto windows = BattleBaseWindows();
  windows.append(QString::fromLatin1(Prim::kSettingsDialogClass));
  const QList<BattleEngine> both{BattleEngine::kGNUPG, BattleEngine::kRPGP};
  scenarios.append(
      {u"keydb-add-switch"_s, {u"smoke"_s}, both, windows, AddSwitch});
  scenarios.append(
      {u"keydb-recycle-restore"_s, {u"full"_s}, both, windows, RecycleRestore});
  auto profile_windows = BattleBaseWindows();
  profile_windows.append(u"GpgFrontend::UI::ProfileManagerDialog"_s);
  // Profiles hold every engine's databases: one engine is enough.
  scenarios.append({u"profile-new-delete"_s,
                    {u"full"_s},
                    {BattleEngine::kRPGP},
                    profile_windows,
                    ProfileNewDelete});
}

}  // namespace GpgFrontend::Screenshot
