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

#include "ui/function/ApplicationRestart.h"

#include "ui/UISignalStation.h"
#include "ui/function/KeyDatabaseRefresh.h"
#include "ui/function/ProfileController.h"
#include "ui/widgets/TextEdit.h"

namespace GpgFrontend::UI {

namespace {

bool g_handler_installed = false;

/// The code a leave was asked with, until the launcher has acted on it.
std::optional<int> g_pending_exit;

}  // namespace

void LeaveApplication(int code) {
  // Recorded as well as sent: QCoreApplication::exit() does nothing while no
  // event loop runs, which is the case during startup, before the main
  // window's loop. The launcher reads it back there instead.
  g_pending_exit = code;
  QCoreApplication::exit(code);
}

auto PendingApplicationExit() -> std::optional<int> { return g_pending_exit; }

void ClearPendingApplicationExit() { g_pending_exit.reset(); }

auto MaybeSaveOpenDocuments() -> bool {
  for (auto* widget : QApplication::topLevelWidgets()) {
    auto* window = qobject_cast<QMainWindow*>(widget);
    if (window == nullptr) continue;
    auto* edit = qobject_cast<TextEdit*>(window->centralWidget());
    if (edit != nullptr && !edit->MaybeSaveAnyTab()) return false;
  }
  return true;
}

void RestartApplication(int code) {
  // A deep restart is a new process, and a temporary profile ends with this
  // one. Every path that asks for one -- a settings change, a retry after a
  // broken environment -- would otherwise destroy it without a word.
  if (code == kDeepRestartCode && IsTemporaryProfileSession()) {
    ShowTemporaryProfileRestartRefusal(qApp->activeWindow());
    return;
  }

  // Not while key database changes are being applied: leaving tears the core
  // down under a folder being moved. Asked again once they are.
  if (IsApplyingKeyDatabaseChanges()) {
    auto* once = new QObject(qApp);
    QObject::connect(UISignalStation::GetInstance(),
                     &UISignalStation::SignalKeyDatabaseChangesApplied, once,
                     [once, code]() {
                       once->deleteLater();
                       RestartApplication(code);
                     });
    return;
  }

  // A restart leaves through the event loop, not through a window, so the close
  // handler never runs. For a profile opened from a file that would silently
  // throw the session away: the extracted tree is deleted on the way out, and
  // the successor re-opens the package as it was on disk. So the same question
  // is asked here, and the exit waits for the answer.
  if (!MaybeWriteBackPackageSession(qApp->activeWindow(),
                                    [code]() { RestartApplication(code); })) {
    return;
  }

  // Leaving outright goes the same way as a restart: back out of the event
  // loop, so the core and the profile are taken down in order rather than
  // under whatever is still running.
  LeaveApplication(code);
}

void InstallRestartHandler() {
  if (g_handler_installed) return;
  g_handler_installed = true;

  QObject::connect(UISignalStation::GetInstance(),
                   &UISignalStation::SignalRestartApplication,
                   QApplication::instance(),
                   [](int code) -> void { RestartApplication(code); });
}

}  // namespace GpgFrontend::UI
