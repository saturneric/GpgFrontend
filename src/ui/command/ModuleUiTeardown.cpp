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

#include "ModuleUiTeardown.h"

#include <QCoreApplication>
#include <QSemaphore>
#include <QThread>
#include <memory>

#include "core/module/ModuleDispatchGate.h"
#include "ui/UIModuleManager.h"
#include "ui/command/CommandRegistry.h"
#include "ui/html/HtmlViewService.h"
#include "ui/html/WebEditorService.h"
#include "ui/lua/LuaHost.h"
#include "ui/lua/NativeInstances.h"
#include "ui/lua/NativeWidgetRegistry.h"

namespace GpgFrontend::UI {

void ModuleUiTeardown(const QString& module) {
  if (module.isEmpty()) return;

  // Thread-safe, so done here and now: from this point the module neither
  // provides nor invokes a command -- its script included, even while the
  // GUI half below is still queued -- and no command result reaches it.
  CommandRegistry::Instance().RemoveAllFor(module);
  UIModuleManager::GetInstance().UnregisterTranslatorDataReader(module);
  // Here and now too, not queued: a reactivation posted right behind this
  // registers anew, and a queued removal landing after it would take the new
  // registrations with it.
  NativeWidgetRegistry::Instance().RemoveAllFor(module);

  // The runtime and the widgets, on the thread that owns them. From a module
  // thread it is queued, then waited for with a bound: the module's
  // deactivate hook runs right after this returns, and must not tear down
  // what its widgets still use while they are alive. Never unbounded -- the
  // GUI thread may itself be blocked on the module runner -- and not at all
  // once shutdown has closed the process gate, when the GUI thread is
  // waiting for exactly this runner. Nothing enters the module meanwhile --
  // its gate is closed -- and the runtime holds no pointer into module code.
  const auto rest = [module]() {
    auto& lua = Lua::LuaHost::Instance();
    if (auto* rt = lua.Runtime(module)) rt->StopCallbacks();
    lua.Teardown(module);
    // Before its widgets: a renderer the module provides is drained while
    // the views it serves still have the containers they sit in.
    HtmlViewService::Instance().WithdrawModule(module);
    WebEditorService::Instance().WithdrawModule(module);
    NativeInstances::Instance().WithdrawAll(module);
  };

  auto* app = QCoreApplication::instance();
  if (app == nullptr || QThread::currentThread() == app->thread()) {
    rest();
    return;
  }

  auto done = std::make_shared<QSemaphore>(0);
  QMetaObject::invokeMethod(
      app,
      [rest, done]() {
        rest();
        done->release();
      },
      Qt::QueuedConnection);
  if (Module::GlobalModuleDispatchGate().IsClosed()) return;
  constexpr int kGuiTeardownWaitMs = 3000;
  if (!done->tryAcquire(1, kGuiTeardownWaitMs)) {
    LOG_W() << "the interface of module" << module << "was not withdrawn within"
            << kGuiTeardownWaitMs
            << "ms; its deactivate hook runs while it is still queued";
  }
}

void ModuleUiReopen(const QString& module) {
  if (module.isEmpty()) return;
  CommandRegistry::Instance().Reopen(module);
}

}  // namespace GpgFrontend::UI
