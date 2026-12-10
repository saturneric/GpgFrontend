/**
 * Copyright (C) 2021-2024 Saturneric <eric@bktus.com>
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

#include <gtest/gtest.h>

#include <QDirIterator>
#include <QFile>
#include <QProcess>
#include <QRegularExpression>
#include <QSet>
#include <atomic>
#include <thread>
#include <vector>

#include "GpgFrontendTest.h"
#include "core/module/ModuleEventRegistry.h"

/**
 * @file GpgCoreTestModuleEventRegistry.cpp
 * @brief The event catalogue as a contract, and the boundary as a fact.
 *
 * Two unrelated subjects share this file because they are the two halves of
 * the same question -- what may a module observe, and what may it do -- and
 * neither is large enough to be worth its own.
 */

namespace GpgFrontend::Test {

// ------------------------------------------------------------- the catalogue

TEST(ModuleEventRegistryTest, EveryEntryIsUsableAsAContract) {
  const auto& catalog = Module::ModuleEventCatalog();
  ASSERT_FALSE(catalog.isEmpty());

  QSet<QString> ids;
  for (const auto& spec : catalog) {
    const auto id = QString::fromLatin1(spec.id);
    EXPECT_FALSE(id.isEmpty());
    EXPECT_FALSE(ids.contains(id))
        << id.toStdString()
        << " is listed twice; a second entry silently "
           "loses to the first";
    ids.insert(id);

    // A summary is not decoration: it is what the controller shows a user
    // deciding whether to approve a module that subscribes to this.
    ASSERT_NE(spec.summary, nullptr) << id.toStdString();
    EXPECT_FALSE(QString::fromLatin1(spec.summary).isEmpty())
        << id.toStdString();

    if ((spec.flags & GF_EVENT_PATTERN) != 0) {
      EXPECT_TRUE(id.contains('<')) << id.toStdString()
                                    << " is flagged as a pattern but has no "
                                       "placeholder to substitute";
    } else {
      EXPECT_TRUE(QRegularExpression("^[A-Z][A-Z0-9_]*$").match(id).hasMatch())
          << id.toStdString()
          << " is not an upper-case identifier, which is "
             "the form the host dispatches on";
    }
  }
}

TEST(ModuleEventRegistryTest, AnEventTheHostNeverFiresIsNotKnown) {
  EXPECT_FALSE(Module::IsKnownModuleEvent("NOT_AN_EVENT"));
  EXPECT_FALSE(Module::IsKnownModuleEvent(""));
  // Near misses, because those are the ones a typo produces.
  EXPECT_FALSE(Module::IsKnownModuleEvent("APPLICATION_LOAD"));
  EXPECT_FALSE(Module::IsKnownModuleEvent("APPLICATION_LOADED_"));
}

TEST(ModuleEventRegistryTest, TheGeneratedFamiliesMatchThroughTheirPattern) {
  // These ids are built at run time from a tab type, so they cannot be
  // listed. The pattern is what a subscription is checked against.
  EXPECT_TRUE(Module::IsKnownModuleEvent("EDIT_TAB_TYPE_EMAIL_OP_DECRYPT"));
  EXPECT_TRUE(
      Module::IsKnownModuleEvent("EDIT_TAB_TYPE_EMAIL_OP_DECRYPT_VERIFY"));
  EXPECT_TRUE(Module::IsKnownModuleEvent("EDIT_TAB_TYPE_MY_DOC_OP_SIGN"));

  // A pattern matches a SHAPE, not a prefix.
  EXPECT_FALSE(Module::IsKnownModuleEvent("EDIT_TAB_TYPE_EMAIL"));
  EXPECT_FALSE(Module::IsKnownModuleEvent("EDIT_TAB_TYPE__OP_DECRYPT"));
}

TEST(ModuleEventRegistryTest, TheEventsThatLentHostWidgetsAreGone) {
  // Each of these handed a module a Host menu, layout, tab widget or page, or
  // made the Host leave opening or saving a file to a module. Their work is
  // the UI script's and the native widget's now; a module still subscribing
  // is refused at load rather than silently never called.
  for (const auto* id : {
           "MAINWINDOW_MENU_MOUNTED",
           "KEY_PAIR_OPERA_MENU_CREATED",
           "ABOUT_DIALOG_TABS_MOUNTED",
           "NETWORK_SETTINGS_TAB_UI_CREATED",
           "EDIT_TAB_TYPE_EMAIL_OP_SAVE_FILE",
           "FILE_EXT_EMAIL_OP_OPEN_FILE",
       }) {
    EXPECT_FALSE(Module::IsKnownModuleEvent(QString::fromLatin1(id))) << id;
  }
}

TEST(ModuleEventRegistryTest, NoEventLendsAHostObject) {
  // Bit 3 was GF_EVENT_GUI_HANDLES. Nothing may claim it again.
  for (const auto& spec : Module::ModuleEventCatalog()) {
    EXPECT_EQ(spec.flags & (1U << 3), 0U) << spec.id;
  }

  // And no trigger site passes one: a Host object crossed as a registered
  // QObject's name, so a TriggerEvent call that names one is the old route
  // coming back.
  const QRegularExpression trigger(R"(TriggerEvent\s*\((?:[^;]|\n)*?\)\s*;)");
  const QRegularExpression handle(
      R"(RegisterQObject|RegisterNamedQObject|GetQObject)");
  for (const auto* root : {"/src/ui", "/src/core"}) {
    QDirIterator it(QString(GF_TEST_SOURCE_DIR) + root, {"*.cpp"}, QDir::Files,
                    QDirIterator::Subdirectories);
    while (it.hasNext()) {
      const auto path = it.next();
      QFile f(path);
      ASSERT_TRUE(f.open(QIODevice::ReadOnly)) << path.toStdString();
      const auto text = QString::fromUtf8(f.readAll());
      auto calls = trigger.globalMatch(text);
      while (calls.hasNext()) {
        const auto call = calls.next().captured(0);
        EXPECT_FALSE(handle.match(call).hasMatch())
            << path.toStdString() << ": " << call.toStdString();
      }
    }
  }
}

TEST(ModuleEventRegistryTest, ALiteralWinsOverAPatternItWouldFit) {
  // Nothing in the catalogue relies on this today, and the ordering rule is
  // worth pinning anyway: the literal carries the real contract, and a
  // pattern that happened to match it would replace that contract with a
  // more general one.
  for (const auto& spec : Module::ModuleEventCatalog()) {
    if ((spec.flags & GF_EVENT_PATTERN) != 0) continue;
    const auto id = QString::fromLatin1(spec.id);
    const auto* found = Module::FindModuleEventSpec(id);
    ASSERT_NE(found, nullptr) << id.toStdString();
    EXPECT_STREQ(found->id, spec.id);
  }
}

// The small, deliberate list. If this grows, it grew because somebody added
// a trigger site that reads a reply -- which is a decision, and this test is
// where it gets noticed.
// The pattern cache used to be filled lazily under no lock, while the
// module runner and the GUI thread both look events up.
TEST(ModuleEventRegistryTest, PatternLookupsAreSafeFromManyThreads) {
  std::atomic<int> wrong{0};
  std::vector<std::thread> threads;
  threads.reserve(8);
  for (int t = 0; t < 8; ++t) {
    threads.emplace_back([&wrong, t] {
      for (int i = 0; i < 200; ++i) {
        const auto id = u"EDIT_TAB_TYPE_T%1X%2_OP_DECRYPT"_s.arg(t).arg(i);
        if (!Module::IsKnownModuleEvent(id)) ++wrong;
        if (Module::IsKnownModuleEvent(u"EDIT_TAB_TYPE_T%1"_s.arg(i))) ++wrong;
      }
    });
  }
  for (auto& thread : threads) thread.join();
  EXPECT_EQ(wrong.load(), 0);
}

TEST(ModuleEventRegistryTest, TheExtensionPointsAreTheOnesThatChangeBehaviour) {
  QStringList extend;
  for (const auto& spec : Module::ModuleEventCatalog()) {
    if (spec.semantics == Module::ModuleEventSemantics::kEXTEND) {
      extend.append(QString::fromLatin1(spec.id));
    }
  }
  extend.sort();

  EXPECT_EQ(extend, (QStringList{
                        "EDIT_TAB_TYPE_<TYPE>_OP_{ENCRYPT|DECRYPT|SIGN|"
                        "VERIFY|ENCRYPT_SIGN|DECRYPT_VERIFY}",
                    }));

  // The observational majority, spot-checked at both ends.
  EXPECT_FALSE(Module::IsModuleEventExtensionPoint("APPLICATION_LOADED"));
  EXPECT_FALSE(Module::IsModuleEventExtensionPoint("TAB_ACTIVATED"));
  EXPECT_FALSE(Module::IsModuleEventExtensionPoint("DOCUMENT_SAVED"));
  EXPECT_FALSE(Module::IsModuleEventExtensionPoint("MAIN_WINDOW_CLOSING"));
}

// A state that stays reached is replayed to a module activated after it
// fired; anything with parameters is a one-off and never sticky.
TEST(ModuleEventRegistryTest, OnlyTheLoadedStateIsSticky) {
  QStringList sticky;
  for (const auto& spec : Module::ModuleEventCatalog()) {
    if ((spec.flags & GF_EVENT_STICKY) != 0) {
      sticky.append(QString::fromLatin1(spec.id));
      EXPECT_EQ(spec.semantics, Module::ModuleEventSemantics::kOBSERVE);
      EXPECT_EQ(spec.flags & GF_EVENT_PATTERN, 0U);
    }
  }
  EXPECT_EQ(sticky, QStringList{"APPLICATION_LOADED"});
}

// Every event the in-tree modules declare must be one the host fires.
// Otherwise the module builds, signs, loads -- and its handler never runs.
TEST(ModuleEventRegistryTest, EveryEventTheShippedModulesDeclareIsFired) {
  const QDir root(GF_TEST_SOURCE_DIR "/modules/src");
  if (!root.exists()) GTEST_SKIP() << "modules submodule is not checked out";

  int manifests = 0;
  for (const auto& entry :
       root.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name)) {
    QFile file(root.filePath(entry + "/module.json"));
    if (!file.exists()) continue;
    ASSERT_TRUE(file.open(QIODevice::ReadOnly));
    manifests++;

    const auto doc = QJsonDocument::fromJson(file.readAll());
    ASSERT_TRUE(doc.isObject()) << entry.toStdString();
    for (const auto& value : doc.object().value("events").toArray()) {
      const auto id = value.toString();
      EXPECT_TRUE(Module::IsKnownModuleEvent(id))
          << entry.toStdString() << " declares \"" << id.toStdString()
          << "\", which this host never fires; the subscription would be "
             "refused and the handler would never run";
    }
  }

  EXPECT_GT(manifests, 0) << "no module manifests were read, so this test "
                             "asserted nothing";
}

// ---------------------------------------------------------- the boundary

/**
 * @brief The built modules import nothing from the host.
 *
 * The link policy in gf_add_module() already forbids this, and this is the
 * check on the ARTEFACT rather than on the intent: a link line is a claim
 * and a binary is evidence.
 *
 * Shelling the script rather than reimplementing it, so there is one
 * definition of the rule and CI, the post-build step and this test all run
 * the same one.
 */
TEST(ModuleEventRegistryTest, NoBuiltModuleReachesTheHostDirectly) {
  const QString script = GF_TEST_MODULE_BOUNDARY_SCRIPT;
  const QString root = GF_TEST_MODULE_NAMESPACE_ROOT;

  // The script is part of the source tree and the root is this build's own:
  // a missing one is a broken build, not a reason to skip the check. Only a
  // build that registers no module has no root to scan.
  ASSERT_TRUE(QFile::exists(script))
      << "boundary script missing: " << script.toStdString();
  if (GF_REGISTERED_MODULE_COUNT == 0 && !QDir(root).exists()) {
    GTEST_SKIP() << "this build registers no module";
  }
  ASSERT_TRUE(QDir(root).exists())
      << "no module namespace root at " << root.toStdString();

  QProcess proc;
  proc.start(script, {"--namespace-root", root, "--expect-count",
                      QString::number(GF_REGISTERED_MODULE_COUNT)});
  ASSERT_TRUE(proc.waitForStarted(10000));
  ASSERT_TRUE(proc.waitForFinished(120000));

  EXPECT_EQ(proc.exitCode(), 0)
      << QString::fromUtf8(proc.readAllStandardOutput()).toStdString()
      << QString::fromUtf8(proc.readAllStandardError()).toStdString();
}

/**
 * @brief The boundary check sees a host import whatever its name looks like.
 *
 * It used to match only names spelled GF*, so a native that bound the host's
 * C++ API or the rPGP engine's C functions by name passed. The fixture is a
 * library built without the module link policy, importing one of each.
 */
TEST(ModuleEventRegistryTest, TheBoundaryCheckSeesEveryKindOfHostImport) {
#ifndef GF_TEST_BOUNDARY_OFFENDER
  GTEST_SKIP() << "the fixture is ELF only";
#else
  const QString script = GF_TEST_MODULE_BOUNDARY_SCRIPT;
  const QString offender = GF_TEST_BOUNDARY_OFFENDER;
  ASSERT_TRUE(QFile::exists(script))
      << "boundary script missing: " << script.toStdString();
  ASSERT_TRUE(QFile::exists(offender)) << offender.toStdString();

  QProcess proc;
  proc.start(script, {"--quiet", offender});
  ASSERT_TRUE(proc.waitForStarted(10000));
  ASSERT_TRUE(proc.waitForFinished(120000));

  const auto err = QString::fromUtf8(proc.readAllStandardError());
  EXPECT_EQ(proc.exitCode(), 1) << err.toStdString();
  for (const auto* symbol :
       {"_ZN11GpgFrontend16ReachIntoTheHostEv",
        "_ZNK11GpgFrontend8GFBuffer4SizeEv", "gfr_crypto_offender_probe"}) {
    EXPECT_TRUE(err.contains(QString::fromLatin1(symbol)))
        << symbol << " was not reported:\n"
        << err.toStdString();
  }
#endif
}

}  // namespace GpgFrontend::Test
