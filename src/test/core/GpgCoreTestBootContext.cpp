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

#include <array>
#include <new>

#include "GFCoreTest.h"
#include "boot/BootContext.h"
#include "boot/BootLog.h"
#include "boot/Initialize.h"
#include "core/GFCoreInit.h"
#include "core/GFCoreLog.h"
#include "core/function/basic/SingletonStorageCollection.h"

namespace GpgFrontend::Test {

// A program that does not set a flag gets it off. The phone application never
// sets unit_test_mode; left uninitialized it read true on a real device, and
// the core skipped opening every key database as if under test.
TEST(BootContextTest, FlagsAreOffUnlessSet) {
  // Built on memory already full of ones, so a member without an initializer
  // reads true rather than happening to read zero.
  alignas(BootContext) std::array<unsigned char, sizeof(BootContext)> storage;
  storage.fill(0xFF);
  std::array<char*, 1> argv{nullptr};
  auto* ctx = new (storage.data()) BootContext(0, argv.data());

  EXPECT_FALSE(ctx->unit_test_mode);
  EXPECT_FALSE(ctx->gather_external_gnupg_info);
  EXPECT_EQ(ctx->rtn, kNonRestartCode);

  ctx->~BootContext();
}

// rtn defaulted to the crash code, and shutdown relaunched on it: a program
// that forgot to set it started itself again for ever.
TEST(BootContextTest, OnlyADeepRestartRelaunches) {
  EXPECT_TRUE(IsRelaunchRequested(kDeepRestartCode));
  for (const auto rtn : {kNonRestartCode, kRestartCode, kCrashCode, 1, 2}) {
    EXPECT_FALSE(IsRelaunchRequested(rtn)) << rtn;
  }
}

TEST(BootContextTest, CoreInitArgsAreOffUnlessSet) {
  alignas(CoreInitArgs) std::array<unsigned char, sizeof(CoreInitArgs)> storage;
  storage.fill(0xFF);
  auto* args = new (storage.data()) CoreInitArgs;

  EXPECT_FALSE(args->unit_test_mode);
  EXPECT_FALSE(args->gather_external_gnupg_info);
}

// A package double-clicked on macOS arrives as an event, not in argv. A deep
// restart passed on argv alone, and came back on the default profile.
TEST(BootContextTest, ADeepRestartKeepsAHandedOverPackage) {
  const QStringList args{u"--log-level"_s, u"info"_s};
  const auto package = u"/Users/me/work.gfp"_s;

  EXPECT_EQ(DeepRestartArguments(args, package),
            (QStringList{u"--log-level"_s, u"info"_s, package}));
  // Typed on the command line already: not twice.
  EXPECT_EQ(DeepRestartArguments({package}, package), QStringList{package});
  // None handed over: argv as it was.
  EXPECT_EQ(DeepRestartArguments(args, {}), args);
}

// `-v` and `-h` print and leave; asked for over SSH without a display, the
// QApplication made before the command line was read ended the process first.
TEST(BootContextTest, TheVersionAndTheHelpAreToldApart) {
  for (const auto& option :
       {u"-v"_s, u"--version"_s, u"-h"_s, u"--help"_s, u"--help-all"_s}) {
    EXPECT_TRUE(AsksForVersionOrHelp({u"--profile"_s, u"work"_s, option}))
        << option.toStdString();
  }
  EXPECT_FALSE(AsksForVersionOrHelp({}));
  EXPECT_FALSE(AsksForVersionOrHelp({u"-e"_s}));
  EXPECT_FALSE(AsksForVersionOrHelp({u"--profile"_s, u"-version"_s}));
  EXPECT_FALSE(AsksForVersionOrHelp({u"/home/me/version.gfp"_s}));
}

// Teardown that could not stop every thread leaves the singletons to the
// operating system. They have to stay usable for those threads, and the
// static that owns them must no longer free them at exit, under them.
TEST(BootShutdownTest, AnAbandonedSingletonCollectionStaysInUse) {
  auto* before = SingletonStorageCollection::GetInstance();
  SingletonStorageCollection::Abandon();
  SingletonStorageCollection::Abandon();

  EXPECT_TRUE(SingletonStorageCollection::IsAbandoned());
  EXPECT_EQ(SingletonStorageCollection::GetInstance(), before);
  EXPECT_NE(before->GetSingletonStorage(typeid(BootContext)), nullptr);
  // Left abandoned: the run's own teardown takes it back with Destroy().
}

// A RUST_LOG the user set wins over the log level; one set from the level
// follows the level, also in a successor that inherited it on a restart.
TEST(BootLogTest, RustLogFollowsTheLevelUnlessTheUserSetIt) {
  const auto saved_rust_log = qgetenv("RUST_LOG");
  const auto had_rust_log = qEnvironmentVariableIsSet("RUST_LOG");
  const auto saved_marker = qgetenv("GF_RUST_LOG_FROM_LEVEL");
  const auto had_marker = qEnvironmentVariableIsSet("GF_RUST_LOG_FROM_LEVEL");
  const auto level = qApp->property("GFLogLevel");
  const auto restore = qScopeGuard([&]() {
    if (had_rust_log) {
      qputenv("RUST_LOG", saved_rust_log);
    } else {
      qunsetenv("RUST_LOG");
    }
    if (had_marker) {
      qputenv("GF_RUST_LOG_FROM_LEVEL", saved_marker);
    } else {
      qunsetenv("GF_RUST_LOG_FROM_LEVEL");
    }
    ApplyLogLevel(level.isValid() ? level.toInt()
                                  : static_cast<int>(GFLogLevel::kCRITICAL));
  });

  qunsetenv("RUST_LOG");
  qunsetenv("GF_RUST_LOG_FROM_LEVEL");
  ApplyLogLevel(static_cast<int>(GFLogLevel::kINFO));
  EXPECT_EQ(qgetenv("RUST_LOG"), QByteArray("info"));

  // What a relaunched successor sees: both inherited, and a new level.
  ApplyLogLevel(static_cast<int>(GFLogLevel::kWARNING));
  EXPECT_EQ(qgetenv("RUST_LOG"), QByteArray("warn"));

  qunsetenv("GF_RUST_LOG_FROM_LEVEL");
  qputenv("RUST_LOG", "trace");
  ApplyLogLevel(static_cast<int>(GFLogLevel::kINFO));
  EXPECT_EQ(qgetenv("RUST_LOG"), QByteArray("trace"));
}

// Each level lets through its own messages and the more severe ones. Trace
// and debug both let everything through: trace is told apart from debug by
// its Qt category, not by this gate.
TEST(BootLogTest, TheGateLetsThroughWhatEachLevelAllows) {
  const std::array types{QtDebugMsg, QtInfoMsg, QtWarningMsg, QtCriticalMsg,
                         QtFatalMsg};
  struct Row {
    int level;
    std::array<bool, 5> logged;  // in the order of `types`
  };
  const std::array rows{
      Row{static_cast<int>(GFLogLevel::kTRACE), {true, true, true, true, true}},
      Row{static_cast<int>(GFLogLevel::kDEBUG), {true, true, true, true, true}},
      Row{static_cast<int>(GFLogLevel::kINFO), {false, true, true, true, true}},
      Row{static_cast<int>(GFLogLevel::kWARNING),
          {false, false, true, true, true}},
      Row{static_cast<int>(GFLogLevel::kCRITICAL),
          {false, false, false, true, true}},
      Row{static_cast<int>(GFLogLevel::kFATAL),
          {false, false, false, false, true}},
      // Not a level: everything but debug, as at the info level.
      Row{42, {false, true, true, true, true}},
  };

  for (const auto& row : rows) {
    for (std::size_t i = 0; i < types.size(); ++i) {
      EXPECT_EQ(ShouldLogMessage(types[i], row.level), row.logged[i])
          << "level " << row.level << ", message type " << types[i];
    }
  }
}

}  // namespace GpgFrontend::Test
