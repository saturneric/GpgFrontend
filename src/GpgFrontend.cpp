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

#include <qcommandlineparser.h>
#include <qloggingcategory.h>

#include <QTextStream>

//
#include "Application.h"
#include "Command.h"
#include "GpgFrontendContext.h"
#include "boot/BootLog.h"
#include "boot/Initialize.h"
#include "core/GFCoreLog.h"
#include "core/module/ModuleStatusReport.h"
#include "core/profile/Profile.h"
#include "core/profile/ProfileLoader.h"
#include "core/profile/ProfileSession.h"
#include "core/utils/BuildInfoUtils.h"
#include "plat/common/PlatformHardening.h"
#include "plat/common/PlatformModule.h"
#include "plat/common/PlatformProcess.h"
#include "plat/common/PlatformRelaunch.h"
#include "res/GpgFrontendResource.h"
#include "sdk/host/GFHostImpl.h"
#include "shell/present/TranslationUtils.h"
#include "ui/GpgFrontendUIInit.h"
#include "ui/function/ApplicationRestart.h"
#include "ui/function/GuiProfileLoaderDelegate.h"

#ifdef GF_SCREENSHOT_MODE
#include "shot/app/ScreenshotMode.h"
#endif

auto main(int argc, char* argv[]) -> int {
  // Before any key or passphrase is in memory: no other process of this user
  // attaches to it or reads it, and no crash writes it to a core file.
  GpgFrontend::HardenProcess();

  // Before anything can load a library by plain name: on Windows the working
  // directory is otherwise searched for it.
  GpgFrontend::Platform::HardenLibrarySearchPath();

  // The host half of the module SDK, before anything else can load a module.
  //
  // It is an OBJECT library inside this binary, so nothing drags it in and
  // nothing runs a load-time initializer for it; this call is what puts the
  // GFHostApi primitives within reach of gf_core's module loader. A module
  // activated before this ran would be handed no table and refused.
  GFHostApiInstallBridge();

  // initialize qt resources (embedded in the gf_res shared library)
  GpgFrontend::InitResources();

#ifdef GF_SCREENSHOT_MODE
  // Scale, DPI and timezone are only read when the QApplication is made.
  if (const auto rtn =
          GpgFrontend::Screenshot::PrepareScreenshotEnvironment(argc, argv)) {
    return *rtn;
  }
#endif

#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
  // The version and the help need no window, but the QApplication below needs
  // a display to start at all: over SSH without one, Qt ended the process
  // before either was printed.
  if (!qEnvironmentVariableIsSet("DISPLAY") &&
      !qEnvironmentVariableIsSet("WAYLAND_DISPLAY") &&
      !qEnvironmentVariableIsSet("QT_QPA_PLATFORM")) {
    QStringList arguments;
    for (int i = 1; i < argc; ++i) arguments << QString::fromLocal8Bit(argv[i]);
    if (GpgFrontend::AsksForVersionOrHelp(arguments)) {
      qputenv("QT_QPA_PLATFORM", "offscreen");
    }
  }
#endif

  auto const ctx =
      QSharedPointer<GpgFrontend::GpgFrontendContext>::create(argc, argv);

  // create qt core application, and work out which profile was asked for
  ctx->InitApplication();

  Q_ASSERT(ctx->GetApp() != nullptr);

  QCommandLineParser parser;
  parser.addHelpOption();
  // An option given a value name here goes into IsValueTakingOption() too:
  // the profile scans read the command line before this parser exists.
  parser.addOptions({
      {{"v", "version"}, "show version information"},
      {{"e", "environment"}, "show environment information"},
      // A testing aid: start, let the module system settle, write what it did
      // as JSON, and exit. The smoke tests used to grep a log line for this,
      // which coupled them to a sentence, to a hardcoded module count, and to
      // knowing where a given flavor puts its log.
      {{{}, "module-status"},
       "load modules, write a JSON status report to FILE, and exit",
       "file"},
      {{"l", "log-level"},
       "set the log level (trace, debug, info, warn, error)",
       "level"},
      // Declaration only: this was already resolved during InitApplication(),
      // long before this parser existed, because where the settings live is
      // exactly what it decides. Registering it here just stops
      // parser.process() rejecting it as unknown.
      {{{}, "profile"}, "open the named local profile", "id"},
      {{{}, "temp-profile"},
       "open an empty profile that is destroyed when its window closes"},
      {{{}, "temp-profile-settings"},
       "settings the temporary profile starts with (written by the launcher)",
       "token"},
  });
  parser.addPositionalArgument("file", "a .gfp package to open", "[file]");

#ifdef GF_BUILD_TESTS
  parser.addOption({{"t", "test"}, "run all unit test cases"});
#endif

#ifdef GF_SCREENSHOT_MODE
  GpgFrontend::Screenshot::AddScreenshotOptions(parser);
#endif

  QStringList parser_args;
  for (const auto& arg : QCoreApplication::arguments()) {
#ifdef GF_BUILD_TESTS
    // Hold back GoogleTest flags (`--gtest_*`) from the app's parser, which
    // would otherwise reject them as unknown options. They are consumed later
    // by testing::InitGoogleTest, which reads the unmodified argv during
    // RunTest, so `gpgfrontend -t --gtest_filter=...` works without the
    // GTEST_* env vars.
    if (arg.startsWith("--gtest_")) continue;
#endif
    parser_args << arg;
  }
  parser.process(parser_args);

  // What these print is the whole point of asking; a Windows GUI program has
  // no console to print it to unless it borrows the one it was started from.
  if (parser.isSet("v") || parser.isSet("e") || parser.isSet("module-status")) {
    GpgFrontend::UI::AttachParentConsole();
  }

  if (parser.isSet("v")) {
    return GpgFrontend::PrintVersion();
  }

  // Applied straight away so that everything logged between here and PreInit()
  // honors the flag, and carried on the context so that the layered resolution
  // in LoadEnvProperties() puts it on top rather than overwriting it.
  if (parser.isSet("l")) {
    if (const auto level = GpgFrontend::ParseLogLevelName(parser.value("l"))) {
      ctx->cli_log_level = *level;
      GpgFrontend::ApplyLogLevel(*level);
    } else if (parser.value("l").trimmed().compare("none",
                                                   Qt::CaseInsensitive) != 0) {
      // "none" is a documented spelling for "the settings decide".
      qWarning() << "ignoring unrecognized log level:" << parser.value("l");
    }
  }

  // Asked to end (logout, `kill`, a terminal closing) from here to the end of
  // teardown, not only while the window is up: a request while the profile
  // was mounting or asking for its PIN ended the process with the profile
  // still mounted. While the interface runs, out through its event loop, so
  // the core and the profile are shut down in order. Before, nothing is open
  // to save: the profile is given back and the process leaves. Teardown runs
  // no event loop to take a request, so it finishes first, bounded by its
  // watchdog. Not under the test runner, whose tests install this handler.
  bool interface_running = false;
  bool termination_handler = false;
#ifdef GF_BUILD_TESTS
  const bool running_tests = parser.isSet("t");
#else
  const bool running_tests = false;
#endif
  if (!running_tests) {
    termination_handler = GpgFrontend::UI::InstallTerminationRequestHandler(
        ctx->GetApp(), [&interface_running]() {
          if (interface_running) {
            GpgFrontend::UI::LeaveApplication(GpgFrontend::kNonRestartCode);
          } else {
            GpgFrontend::AbandonProcess(1);
          }
        });
  }
  const auto remove_termination_handler = qScopeGuard([termination_handler]() {
    if (termination_handler) {
      GpgFrontend::UI::RemoveTerminationRequestHandler();
    }
  });

  // Everything from here to the main window may need a dialog: the profile
  // errors below, and the unlock and PIN questions while the profile opens.
  // The profile's own language setting cannot be read before it is open, so
  // these speak the system's language; the profile's replaces it once open.
  GpgFrontend::InstallTranslations(QLocale());

  // The selection was resolved during InitApplication(), before any setting was
  // read. A failure there is reported here, where there is a usable dialog, and
  // still before anything opens key material.
  if (!ctx->profile_error.isEmpty()) {
    qCritical() << "profile selection failed:" << ctx->profile_error;
    QMessageBox::critical(nullptr, QObject::tr("Cannot Open Profile"),
                          ctx->profile_error, QMessageBox::Ok);
    return 1;
  }

  GpgFrontend::UI::GuiProfileLoaderDelegate delegate;
#ifdef GF_SCREENSHOT_MODE
  // Never against a real profile, and refused before it is mounted.
  if (const auto refused = GpgFrontend::Screenshot::RefuseRealProfile(
          ctx->profile_selection, parser)) {
    return *refused;
  }
  const auto profile = GpgFrontend::Screenshot::MakeScreenshotProfile(
      ctx->profile_selection, parser);
#else
  const auto profile = GpgFrontend::MakeProfile(ctx->profile_selection);
#endif

  // Whatever way main() leaves from here on, a mounted profile is given back:
  // a package's extracted tree holds its application key unprotected, and
  // the lock would keep the next start out. Shutdown does it itself; this is
  // for the ways out that never reach it.
  const auto release_profile =
      qScopeGuard([]() { GpgFrontend::ReleaseProfile(); });

  if (!GpgFrontend::OpenProfile(ctx, profile, delegate)) {
    if (!ctx->fatal_error.isEmpty()) {
      QMessageBox::critical(nullptr, QObject::tr("Initialization Failed"),
                            ctx->fatal_error);
      // Gives the profile back first, then leaves without the destructors.
      GpgFrontend::AbandonProcess(1);
    }

    // Asked about a profile that would not open is when the environment
    // report is wanted most. It needs the profile mounted; its key-database
    // part says so when the keys did not load.
    if (parser.isSet("e") && GpgFrontend::ProfileSession::Loaded()) {
      GpgFrontend::PrintEnvInfo();
    }
    return 1;
  }

  // After Open(), because the key-database list it prints is a sealed data
  // object. It used to abort here instead: the key set was a singleton nothing
  // on this path had ever initialized, and reading it was undefined rather than
  // refused.
  if (parser.isSet("e")) {
    return GpgFrontend::PrintEnvInfo();
  }

  auto rtn = 0;

#ifdef GF_SCREENSHOT_MODE
  if (GpgFrontend::Screenshot::IsScreenshotRun(parser)) {
    return GpgFrontend::Screenshot::RunScreenshotMode(ctx, parser);
  }
#endif

  if (parser.isSet("module-status")) {
    // The same synchronous startup `-t` uses, for the same reason: it brings
    // the module system all the way up before returning, so the report is of
    // a finished state rather than a race. External gnupg discovery is off --
    // this asks what the module system did, and a machine without gpg should
    // still be able to ask it.
    ctx->gather_external_gnupg_info = false;
    ctx->unit_test_mode = true;

    InitGlobalBasicEnvSync(ctx, &GpgFrontend::UI::PreInitGpgFrontendUI);

    // Startup returns before the module task runner has finished; asking now
    // reports zeros, which reads exactly like a build whose modules are all
    // broken. A timeout rather than a wait forever: a hung loader must fail
    // the smoke test, not hang the runner until the job is cancelled.
    if (!GpgFrontend::Module::WaitForModuleLoading()) {
      QTextStream(stderr) << "module loading did not finish in time\n";
      rtn = 1;
    }

    QString reason;
    const auto path = parser.value("module-status");
    if (!GpgFrontend::Module::WriteModuleStatusReport(path, reason)) {
      QTextStream(stderr) << reason << "\n";
      rtn = 2;
    } else {
      const auto report = GpgFrontend::Module::CollectModuleStatusReport();
      // A non-zero exit when anything was refused, so the common case needs no
      // JSON parsing at all: `gpgfrontend --module-status out.json` either
      // succeeds or names the problem. The file is still written either way --
      // a caller that wants to know WHICH module failed needs it most when the
      // command failed.
      if (report.refused != 0 || report.loaded == 0) {
        QTextStream(stderr) << QString("module loading: %1 loaded, %2 refused")
                                   .arg(report.loaded)
                                   .arg(report.refused)
                            << "\n";
        rtn = 1;
      }
    }

    // Left at its default, this reads as a crash, and a crash is relaunched:
    // every report would start another instance, for ever.
    ctx->rtn = GpgFrontend::kNonRestartCode;
    ShutdownGlobalBasicEnv(ctx, &GpgFrontend::UI::RelaunchApplication);
    return rtn;
  }

#ifdef GF_BUILD_TESTS
  if (parser.isSet("t")) {
    ctx->gather_external_gnupg_info = false;
    ctx->unit_test_mode = true;

    InitGlobalBasicEnvSync(ctx, &GpgFrontend::UI::PreInitGpgFrontendUI);
    rtn = RunTest(ctx);
    ShutdownGlobalBasicEnv(ctx, &GpgFrontend::UI::RelaunchApplication);
    return rtn;
  }
#endif

  ctx->gather_external_gnupg_info = true;
  ctx->unit_test_mode = false;

  InitGlobalBasicEnv(ctx, &GpgFrontend::UI::PreInitGpgFrontendUI);

  interface_running = true;
  rtn = StartApplication(ctx);
  ShutdownGlobalBasicEnv(ctx, &GpgFrontend::UI::RelaunchApplication);
  return rtn;
}
