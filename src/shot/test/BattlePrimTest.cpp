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

// The battle primitives' parts that need no window: how they match labels
// and menu entries, what they know of each engine, and that a run which has
// failed does nothing more. Widget work runs on the GUI thread; gtest bodies
// do not, so only plain QObjects are made here.

#include <gtest/gtest.h>

#include <QAction>
#include <QMessageBox>

#include "GpgFrontendTest.h"
#include "shot/ScreenshotOptions.h"
#include "shot/battle/BattleScenario.h"
#include "shot/battle/prim/Adapt.h"
#include "shot/battle/prim/Ui.h"

namespace GpgFrontend::Test {

namespace {

using namespace GpgFrontend::Screenshot;        // NOLINT
using namespace GpgFrontend::Screenshot::Prim;  // NOLINT

constexpr int kTimeoutMs = 1000;

auto Context(BattleEngine engine = BattleEngine::kGNUPG) -> BattleContext {
  return {Options{}, engine, kTimeoutMs};
}

}  // namespace

TEST(BattlePrimTest, LabelsMatchAsAPersonReadsThem) {
  EXPECT_EQ(PlainText(u"&Import Key"_s), u"Import Key"_s);
  EXPECT_EQ(PlainText(u"Save && Close"_s), u"Save & Close"_s);
  EXPECT_TRUE(SameLabel(u"&Settings..."_s, u"Settings"_s));
  EXPECT_TRUE(SameLabel(u"New Category…"_s, u"New Category..."_s));
  EXPECT_TRUE(SameLabel(u"Export"_s, u"Export"_s));
  EXPECT_FALSE(SameLabel(u"Export Public Key"_s, u"Export"_s));
  EXPECT_FALSE(SameLabel(u"Export"_s, QString()));
}

TEST(BattlePrimTest, ByFindsByNameTextAndClass) {
  QAction action(u"&Encrypt..."_s);
  action.setObjectName(u"encrypt_act"_s);
  EXPECT_TRUE(By::Name(u"encrypt_act"_s).Matches(&action));
  EXPECT_TRUE(By::Text(u"Encrypt"_s).Matches(&action));
  EXPECT_TRUE(By::Class(u"QAction"_s).Matches(&action));
  EXPECT_FALSE(By::Text(u"Decrypt"_s).Matches(&action));
  EXPECT_FALSE(By::Placeholder(u"Encrypt"_s).Matches(&action));
  EXPECT_FALSE(By::Name(u"x"_s).Matches(nullptr));
}

// Entries are found by label or object name; where a path leads nowhere the
// last label is looked for anywhere, as macOS moves some entries.
TEST(BattlePrimTest, MenuPathsFindTheirEntry) {
  QAction keys(u"&Keys"_s);
  QAction settings(u"&Settings..."_s);
  settings.setObjectName(u"settings"_s);
  QAction separator;
  separator.setSeparator(true);
  const QList<QAction*> bar{&keys, &separator, &settings};

  EXPECT_EQ(ActionAtPath(bar, {u"Keys"_s}), &keys);
  EXPECT_EQ(ActionAtPath(bar, {u"settings"_s}), &settings);
  EXPECT_EQ(ActionAtPath(bar, {u"Edit"_s, u"Settings"_s}), &settings);
  EXPECT_EQ(ActionAtPath(bar, {u"Edit"_s, u"Nothing"_s}), nullptr);
  EXPECT_EQ(ActionAtPath(bar, {}), nullptr);
  EXPECT_EQ(ActionLabels(bar), (QStringList{u"Keys"_s, u"Settings..."_s}));
}

TEST(BattlePrimTest, EachEngineHasItsTraits) {
  const auto gnupg = TraitsFor(BattleEngine::kGNUPG);
  EXPECT_TRUE(gnupg.prompts_through_pinentry);
  EXPECT_TRUE(gnupg.reprompts_wrong_passphrase);
  EXPECT_TRUE(gnupg.has_owner_trust);
  EXPECT_TRUE(gnupg.revokes_certifications);
  const auto rpgp = TraitsFor(BattleEngine::kRPGP);
  EXPECT_FALSE(rpgp.prompts_through_pinentry);
  EXPECT_FALSE(rpgp.reprompts_wrong_passphrase);
  EXPECT_FALSE(rpgp.has_owner_trust);
  EXPECT_FALSE(rpgp.revokes_certifications);
}

// Once a step has failed, the atoms after it neither check, nor expect
// windows, nor act: the failure stays the first one, and the run's record
// ends where it went wrong.
TEST(BattlePrimTest, FailureIsSticky) {
  auto ctx = Context();
  EXPECT_TRUE(Live(ctx));
  EXPECT_TRUE(Expect(ctx, true, u"fine"_s));
  EXPECT_FALSE(Expect(ctx, false, u"first-failure"_s));
  EXPECT_FALSE(Live(ctx));
  ASSERT_TRUE(ctx.GetFailure().has_value());
  const auto checks = ctx.Checks().size();

  EXPECT_FALSE(Expect(ctx, true, u"after"_s));
  OnMessageBox(ctx, u"never"_s, u"never"_s, QMessageBox::Ok);
  const auto done = OnDone(ctx, u"never-done"_s, u"never"_s);
  QAction action(u"Act"_s);
  int fired = 0;
  QObject::connect(&action, &QAction::triggered, [&fired]() { ++fired; });
  EXPECT_FALSE(Trigger(ctx, &action, u"trigger-after"_s));
  EXPECT_FALSE(Prim::WaitFor(ctx, []() { return true; }, u"wait-after"_s));

  EXPECT_EQ(ctx.Checks().size(), checks);
  EXPECT_TRUE(ctx.UnmetExpectations().isEmpty());
  EXPECT_EQ(fired, 0);
  EXPECT_TRUE(done->isEmpty());
  EXPECT_TRUE(ctx.GetFailure()->detail.contains(u"first-failure"_s));
}

// An atom given nothing to act on fails the run with what was missing.
TEST(BattlePrimTest, ActingOnNothingFails) {
  auto ctx = Context();
  EXPECT_FALSE(Trigger(ctx, nullptr, u"no-action"_s));
  ASSERT_TRUE(ctx.GetFailure().has_value());
  EXPECT_TRUE(ctx.GetFailure()->detail.contains(u"no-action"_s));

  auto disabled_ctx = Context();
  QAction action(u"Off"_s);
  action.setEnabled(false);
  EXPECT_FALSE(Trigger(disabled_ctx, &action, u"disabled-action"_s));
  ASSERT_TRUE(disabled_ctx.GetFailure().has_value());
  EXPECT_TRUE(disabled_ctx.GetFailure()->detail.contains(u"disabled"_s));
}

}  // namespace GpgFrontend::Test
