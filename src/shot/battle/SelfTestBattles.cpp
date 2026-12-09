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

#include <QMessageBox>

#include "shot/battle/BattleScenario.h"
#include "shot/battle/BattleSteps.h"

/**
 * @file SelfTestBattles.cpp
 * @brief Battle scenarios that exist to prove the harness: one per way a run
 *        can end. Not listed by --battle-list.
 */

namespace GpgFrontend::Screenshot {

namespace {

/// A message box run with exec(), as the application runs most of its own.
auto ExecMessageBox(const QString& text) -> int {
  QMessageBox box(QMessageBox::Information, u"Battle Self-Test"_s, text,
                  QMessageBox::Ok | QMessageBox::Cancel);
  return box.exec();
}

}  // namespace

void RegisterSelfTestBattles(QList<BattleScenario>& scenarios) {
  const QList<BattleEngine> one{BattleEngine::kGNUPG};
  const auto selftest = [&](const QString& name, auto run) {
    BattleScenario s{name, {u"selftest"_s}, one, {}, run};
    s.listed = false;
    scenarios.append(s);
  };

  // The responder answers a dialog inside its own exec() loop: exit 0.
  selftest(u"battle-selftest-respond"_s, [](BattleContext& ctx) {
    ExpectMessageBox(ctx, u"selftest-box"_s, u"answer me"_s, QMessageBox::Ok);
    return ctx.Check(ExecMessageBox(u"answer me"_s) == QMessageBox::Ok,
                     u"box-answered-ok"_s);
  });
  // A window nobody expected: exit 5, naming it.
  selftest(u"battle-selftest-modal"_s, [](BattleContext&) {
    ExecMessageBox(u"nobody expects me"_s);
    return true;
  });
  // A failed check: exit 7, naming it.
  selftest(u"battle-selftest-check"_s, [](BattleContext& ctx) {
    return ctx.Check(false, u"selftest-false"_s, u"on purpose"_s);
  });
  // A window expected and never shown: exit 7.
  selftest(u"battle-selftest-unmet"_s, [](BattleContext& ctx) {
    ExpectMessageBox(ctx, u"never-shown"_s, u"never"_s, QMessageBox::Ok);
    return true;
  });
  // A wait that never ends: exit 3, naming the wait.
  selftest(u"battle-selftest-timeout"_s, [](BattleContext& ctx) {
    return ctx.WaitUntil({}, [] { return false; }, {}, u"selftest-never"_s);
  });
}

}  // namespace GpgFrontend::Screenshot
