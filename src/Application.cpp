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

#include "Application.h"

#include "core/GFConstants.h"
#include "core/GFCoreLog.h"
#include "plat/common/PlatformProcess.h"
#include "ui/GpgFrontendUIInit.h"
#include "ui/function/ApplicationRestart.h"

// main
#include "GpgFrontendContext.h"
#include "boot/Initialize.h"

namespace GpgFrontend {

auto StartApplication(const GFCxtWPtr& p_ctx) -> int {
  GFCxtSPtr ctx = p_ctx.lock();
  if (ctx == nullptr) {
    qWarning("cannot get gpgfrontend context.");
    return -1;
  }

  auto* app = ctx->GetApp();
  if (app == nullptr) {
    qWarning("cannot get QApplication from gpgfrontend context.");
    return -1;
  }

  // Cancel on the startup dialog leaves at once, the profile given back
  // first, rather than waiting for a core that may be what is stuck.
  GpgFrontend::UI::SetStartupCancelHandler([]() { AbandonProcess(0); });

  // Asked to end (logout, `kill`, a terminal closing): out through the event
  // loop, so the core and the profile are shut down in order.
  GpgFrontend::UI::InstallTerminationRequestHandler(
      app, []() { GpgFrontend::UI::LeaveApplication(kNonRestartCode); });
  const auto remove_handler =
      qScopeGuard([]() { GpgFrontend::UI::RemoveTerminationRequestHandler(); });

  /**
   * Loop that restarts the main window with the new translation when the
   * language setting changes.
   */
  constexpr int kMaxInterfaceRestarts = 99;
  int return_from_event_loop_code;
  int restart_count = 0;

  do {
    // refresh locale settings
    InitLocale();

    // then fully load the UI
    GpgFrontend::UI::InitGpgFrontendUI(app);

    // wait until initialization has finished
    GpgFrontend::UI::WaitingAllInitializationFinished();

    // load module's translations
    GpgFrontend::UI::InitModulesTranslations();

    // finally create main window
    return_from_event_loop_code = GpgFrontend::UI::RunGpgFrontendUI(app);

  } while (return_from_event_loop_code == GpgFrontend::kRestartCode &&
           restart_count++ < kMaxInterfaceRestarts);

  // A reload asked for once too often ends the program like a close, not with
  // the restart code as its exit status.
  if (return_from_event_loop_code == GpgFrontend::kRestartCode) {
    qWarning() << "too many interface reloads in one run, leaving";
    return_from_event_loop_code = GpgFrontend::kNonRestartCode;
  }

  // set return code
  ctx->rtn = return_from_event_loop_code;

  // exit the program
  return return_from_event_loop_code;
}

}  // namespace GpgFrontend
