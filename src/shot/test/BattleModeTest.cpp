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

// The battle mode's registry and the parts of its context a scenario relies
// on: which window an expectation takes, how often, and a check failing the
// run. Widget work runs on the GUI thread; gtest bodies do not.

#include <gtest/gtest.h>

#include <QCoreApplication>
#include <QDialog>
#include <QDir>
#include <QMessageBox>
#include <QSet>
#include <QTemporaryDir>

#include "GpgFrontendTest.h"
#include "shot/ScreenshotOptions.h"
#include "shot/battle/BattleScenario.h"
#include "shot/battle/BattleSteps.h"

namespace GpgFrontend::Test {

namespace {

using namespace GpgFrontend::Screenshot;  // NOLINT

constexpr int kTimeoutMs = 1000;

auto Context(BattleEngine engine = BattleEngine::kGNUPG) -> BattleContext {
  return {Options{}, engine, kTimeoutMs};
}

}  // namespace

TEST(BattleModeTest, EngineNamesRoundTrip) {
  for (const auto engine : {BattleEngine::kGNUPG, BattleEngine::kRPGP}) {
    EXPECT_EQ(ParseBattleEngine(BattleEngineName(engine)), engine);
  }
  EXPECT_FALSE(ParseBattleEngine(u"GnuPG"_s).has_value());
  EXPECT_FALSE(ParseBattleEngine({}).has_value());
}

// The rPGP runs use the demo "lab" database; the GnuPG runs the built-in one.
TEST(BattleModeTest, EachEngineHasItsOwnKeys) {
  const auto gnupg = BattleKeysFor(BattleEngine::kGNUPG);
  EXPECT_TRUE(gnupg.demo_database.isEmpty());
  EXPECT_FALSE(gnupg.own_email.isEmpty());
  const auto rpgp = BattleKeysFor(BattleEngine::kRPGP);
  EXPECT_EQ(rpgp.demo_database, u"lab"_s);
  EXPECT_NE(rpgp.own_email, gnupg.own_email);
  EXPECT_NE(rpgp.own_email, rpgp.peer_email);
}

TEST(BattleModeTest, RegistryListsScenariosButNotSelfTests) {
  QSet<QString> names;
  for (const auto& s : BattleScenarios()) {
    EXPECT_FALSE(names.contains(s.name)) << s.name.toStdString();
    names.insert(s.name);
    EXPECT_TRUE(s.run) << s.name.toStdString();
    EXPECT_FALSE(s.engines.isEmpty()) << s.name.toStdString();
    if (s.listed) {
      EXPECT_TRUE(s.tags.contains(u"smoke"_s) || s.tags.contains(u"full"_s))
          << s.name.toStdString() << " needs a tier";
    }
  }
  const auto listing = BattleListText();
  EXPECT_TRUE(
      listing.contains(u"text-encrypt-decrypt\tsmoke\tgnupg,rpgp\t1\n"_s));
  EXPECT_TRUE(listing.contains(u"\tgnupg,rpgp\t2\n"_s))
      << "a scenario of two stages";
  EXPECT_FALSE(listing.contains(u"battle-selftest"_s));
  EXPECT_NE(FindBattleScenario(u"battle-selftest-respond"_s), nullptr);
  EXPECT_EQ(FindBattleScenario(u"no-such-battle"_s), nullptr);
}

// Stage 1 is run; a later stage is one of next_stages, in order.
TEST(BattleModeTest, StagesRunInOrder) {
  BattleScenario s;
  s.run = [](BattleContext&) { return true; };
  EXPECT_EQ(s.StageCount(), 1);
  EXPECT_TRUE(s.StageRun(1));
  EXPECT_FALSE(s.StageRun(2));
  s.next_stages = {[](BattleContext&) { return false; }};
  EXPECT_EQ(s.StageCount(), 2);
  auto ctx = Context();
  EXPECT_TRUE(s.StageRun(1)(ctx));
  EXPECT_FALSE(s.StageRun(2)(ctx));
  EXPECT_FALSE(s.StageRun(0));
  EXPECT_FALSE(s.StageRun(3));
}

// The same tag on every scenario a scripted pinentry has to answer, so a
// platform without one can skip exactly those.
TEST(BattleModeTest, PassphraseScenariosNeedThePinentry) {
  for (const auto& s : BattleScenarios()) {
    // A key package with a private key asks GnuPG's agent for the key's
    // passphrase before it exports it.
    if (s.name.startsWith(u"passphrase-"_s) ||
        s.name.startsWith(u"key-package-"_s)) {
      EXPECT_TRUE(s.tags.contains(u"needs:pinentry"_s)) << s.name.toStdString();
    }
  }
}

// Key packages once went out in a stable release unable to export at all
// (#297): the round trip through the wizards' own buttons runs on every
// release candidate, on both engines.
TEST(BattleModeTest, TheSmokeTierMovesKeysInAKeyPackage) {
  const auto* s = FindBattleScenario(u"key-package-roundtrip"_s);
  ASSERT_NE(s, nullptr);
  EXPECT_TRUE(s->listed);
  EXPECT_TRUE(s->tags.contains(u"smoke"_s));
  EXPECT_TRUE(s->engines.contains(BattleEngine::kGNUPG));
  EXPECT_TRUE(s->engines.contains(BattleEngine::kRPGP));
}

// The smoke tier, run on every release candidate, reaches each major area.
TEST(BattleModeTest, TheSmokeTierCoversEveryArea) {
  QSet<QString> areas;
  for (const auto& s : BattleScenarios()) {
    if (s.listed && s.tags.contains(u"smoke"_s)) {
      areas.insert(s.name.section(u'-', 0, 0));
    }
  }
  for (const auto* area :
       {"text", "file", "key", "group", "keydb", "workspace", "passphrase",
        "profile", "interop", "settings", "modules", "wizard", "about",
        "inspect", "im", "mail"}) {
    EXPECT_TRUE(areas.contains(QString::fromLatin1(area))) << area;
  }
}

// The runner fails a run that reaches the network without this tag.
TEST(BattleModeTest, KeyServerScenariosMayUseTheNetwork) {
  int found = 0;
  for (const auto& s : BattleScenarios()) {
    if (s.name.startsWith(u"key-server-"_s)) {
      ++found;
      EXPECT_TRUE(s.tags.contains(u"needs:net"_s)) << s.name.toStdString();
    }
    if (s.tags.contains(u"smoke"_s)) {
      EXPECT_FALSE(s.tags.contains(u"needs:net"_s)) << s.name.toStdString();
    }
  }
  EXPECT_GT(found, 0);
}

// Scenario files go beside the pinentry's answer, in the run's output.
TEST(BattleModeTest, FilesGoToTheRunsOwnFolder) {
  QTemporaryDir out;
  ASSERT_TRUE(out.isValid());
  const auto old = qgetenv(kBattlePinentryAnswerEnv);
  qputenv(kBattlePinentryAnswerEnv,
          QDir(out.path()).filePath(u"pinentry-answer"_s).toUtf8());
  auto ctx = Context();
  const auto path =
      WriteBattleFile(ctx, u"plain.bin"_s, QByteArray("\0\1x", 3));
  EXPECT_EQ(path, QDir(out.path()).filePath(u"files/plain.bin"_s));
  EXPECT_EQ(ReadBattleFile(path), QByteArray("\0\1x", 3));
  EXPECT_TRUE(ReadBattleFile(path + u".missing"_s).isEmpty());
  EXPECT_FALSE(ctx.GetFailure().has_value());

  qunsetenv(kBattlePinentryAnswerEnv);
  EXPECT_TRUE(BattleFilesDir(ctx).isEmpty());
  ASSERT_TRUE(ctx.GetFailure().has_value());
  EXPECT_EQ(ctx.GetFailure()->reason, u"files-dir-unavailable"_s);
  if (!old.isNull()) qputenv(kBattlePinentryAnswerEnv, old);
}

TEST(BattleModeTest, ARestartRequestIsRecorded) {
  auto ctx = Context();
  EXPECT_FALSE(ctx.RestartRequested().has_value());
  ctx.SetRestartRequested(1001);
  EXPECT_EQ(ctx.RestartRequested(), 1001);
  EXPECT_EQ(ctx.Stage(), 1);
  ctx.SetStage(2);
  EXPECT_EQ(ctx.Stage(), 2);
}

TEST(BattleModeTest, ACheckFailsTheRunWithItsLabel) {
  auto ctx = Context();
  EXPECT_TRUE(ctx.Check(true, u"first"_s));
  EXPECT_FALSE(ctx.GetFailure().has_value());
  EXPECT_FALSE(ctx.Check(false, u"second"_s, u"status=2"_s));
  ASSERT_TRUE(ctx.GetFailure().has_value());
  EXPECT_EQ(ctx.GetFailure()->exit_code, int{kEXIT_CHECK_FAILED});
  EXPECT_EQ(ctx.GetFailure()->reason, u"check-failed"_s);
  EXPECT_EQ(ctx.GetFailure()->detail, u"second: status=2"_s);
  ASSERT_EQ(ctx.Checks().size(), 2);
  EXPECT_FALSE(ctx.Checks().at(1).toObject().value("ok").toBool());
}

// An expectation takes only the windows of its class whose title and text
// match, as many as it asks for; its handler runs once the window's loop
// does.
TEST(BattleModeTest, AnExpectationTakesTheMatchingWindowsItAsksFor) {
  RunOnMainThread([]() {
    auto ctx = Context();
    int handled = 0;
    ctx.Expect({u"confirm"_s, u"QMessageBox"_s,
                QRegularExpression(u"[Dd]elete"_s),
                [&handled](QWidget*) { ++handled; }, 2});

    QDialog plain;
    plain.setWindowTitle(u"Delete"_s);
    EXPECT_FALSE(ctx.Respond(&plain)) << "a QDialog is not a QMessageBox";

    QMessageBox other(QMessageBox::Question, u"Title"_s, u"Keep the key?"_s);
    EXPECT_FALSE(ctx.Respond(&other)) << "the text does not match";

    QMessageBox box(QMessageBox::Question, u"Title"_s, u"Delete the key?"_s);
    EXPECT_TRUE(ctx.Respond(&box));
    EXPECT_EQ(ctx.UnmetExpectations(), QStringList{u"confirm (1/2)"_s});
    EXPECT_TRUE(ctx.Respond(&box));
    EXPECT_FALSE(ctx.Respond(&box)) << "asked for two";
    EXPECT_TRUE(ctx.UnmetExpectations().isEmpty());

    EXPECT_EQ(handled, 0) << "handlers wait for the event loop";
    QCoreApplication::processEvents();
    EXPECT_EQ(handled, 2);
    EXPECT_TRUE(ctx.Steps().contains(u"window:confirm"_s));
  });
}

// A window closed before its handler's turn is left alone.
TEST(BattleModeTest, AHandlerSkipsAWindowAlreadyGone) {
  RunOnMainThread([]() {
    auto ctx = Context();
    int handled = 0;
    ctx.Expect({u"any"_s, {}, {}, [&handled](QWidget*) { ++handled; }});
    auto* window = new QDialog();
    EXPECT_TRUE(ctx.Respond(window));
    delete window;
    QCoreApplication::processEvents();
    EXPECT_EQ(handled, 0);
  });
}

// The modules' own features are exercised offline: a run without the mock
// servers still covers mail, instant messages and the inspector.
TEST(BattleModeTest, ModuleScenariosNeedNoNetwork) {
  for (const auto& s : BattleScenarios()) {
    if (s.name.startsWith(u"mail-"_s) || s.name.startsWith(u"im-"_s) ||
        s.name.startsWith(u"inspect-"_s)) {
      EXPECT_FALSE(s.tags.contains(u"needs:net"_s)) << s.name.toStdString();
    }
  }
}

}  // namespace GpgFrontend::Test
