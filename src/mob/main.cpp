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

/**
 * @file main.cpp
 * @brief gf_mob: GpgFrontend for phones.
 *
 * The window comes first and is never blocked: the profile is opened on a
 * worker (StartupController), its questions answered through the
 * InteractionBridge, and the core started once it is open. Before the
 * window only AppServices' housekeeping runs: the last run's staging area,
 * expired shares and left profile packages are removed.
 */

#include <QtQml/qqmlextensionplugin.h>

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickWindow>

#include "AppServices.h"
#include "GpgFrontendResource.h"
#include "boot/BootContext.h"
#include "boot/BootLog.h"
#include "boot/Initialize.h"
#include "core/GFCoreLog.h"
#include "core/utils/BuildInfoUtils.h"
#include "plat/common/PlatformHardening.h"
#include "plat/common/PlatformRestart.h"

#ifdef Q_OS_ANDROID
#include <sys/system_properties.h>
#endif

Q_IMPORT_QML_PLUGIN(GpgFrontend_MobilePlugin)

namespace {

/// The log level asked for from outside: GF_LOG_LEVEL, or on Android, where
/// an application started by the system has neither a command line nor an
/// environment, the debug.gpgfrontend.log_level property, which adb can set
/// on any device (`adb shell setprop debug.gpgfrontend.log_level debug`).
auto RequestedLogLevel() -> QString {
  auto level = qEnvironmentVariable("GF_LOG_LEVEL");
#ifdef Q_OS_ANDROID
  if (level.isEmpty()) {
    std::array<char, PROP_VALUE_MAX> value{};
    if (__system_property_get("debug.gpgfrontend.log_level", value.data()) >
        0) {
      level = QString::fromLatin1(value.data());
    }
  }
#endif
  return level;
}

}  // namespace

auto main(int argc, char* argv[]) -> int {
  using namespace GpgFrontend;

  // Before any key or passphrase is in memory: no other process of this user
  // attaches to it or reads it, and no crash writes it to a core file.
  HardenProcess();

#ifdef Q_OS_ANDROID
  // No code made in memory: the QML engine's JIT and the regular expression
  // JIT both write machine code into memory they then execute, which
  // GrapheneOS reports (and can refuse) as dynamic code loading. The QML is
  // compiled ahead of time, and the interpreter runs it.
  qputenv("QV4_FORCE_INTERPRETER", "1");
  qputenv("QT_ENABLE_REGEXP_JIT", "0");
#endif

  QGuiApplication app(argc, argv);
  // Ended by the system (removed from Recents): main() returns, and the
  // process with it.
  QuitWhenScreenEnds();
  // The desktop's names: the same profile layout, the same GF_PROFILE.
  SetApplicationIdentity();
  InitResources();

  auto ctx = QSharedPointer<BootContext>::create(argc, argv);
  ctx->gather_external_gnupg_info = false;

  // What `--log-level` is on the desktop: the top layer of the log level.
  // The desktop's names (trace, debug, info, warn, error); a number, the
  // level's value, as before.
  if (const auto level = RequestedLogLevel(); !level.isEmpty()) {
    bool numeric = false;
    const auto value = level.toInt(&numeric);
    const auto parsed =
        numeric ? std::optional<int>(value) : ParseLogLevelName(level);
    if (parsed) {
      ctx->cli_log_level = *parsed;
      ApplyLogLevel(*parsed);
    } else {
      qWarning() << "ignoring unrecognized log level:" << level;
    }
  }

  // A fatal startup error (the context's fatal_error) is shown by the
  // startup controller; nothing to relaunch: a phone application is started
  // by the system.
  Mobile::AppServices services(ctx);

  QQmlApplicationEngine engine;
  engine.loadFromModule("GpgFrontend.Mobile", "Shell");
  if (engine.rootObjects().isEmpty()) return 1;

  services.startup.Start(
      qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst()));

  const auto rtn = QGuiApplication::exec();

  if (!services.Shutdown()) {
    AbandonProcess(Mobile::StartupController::kAbandonedExitCode);
  }
  return rtn;
}
