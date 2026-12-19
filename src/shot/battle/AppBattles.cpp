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

#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QListView>
#include <QStyle>

#include "core/function/GlobalSettingStation.h"
#include "core/function/SettingCatalog.h"
#include "core/module/ModuleStatusReport.h"
#include "shot/battle/BattleScenario.h"
#include "shot/battle/prim/App.h"
#include "shot/battle/prim/Battle.h"
#include "shot/battle/prim/Ui.h"
#include "shot/scenarios/ScenarioHelpers.h"
#include "ui/main_window/MainWindow.h"
#include "ui/widgets/ModuleListView.h"

/**
 * @file AppBattles.cpp
 * @brief The application around the operations: settings and modules.
 */

namespace GpgFrontend::Screenshot {

namespace {

using Prim::Battle;
using Prim::By;
using Prim::kSettingsDialogClass;

constexpr auto kModuleControllerClass =
    "GpgFrontend::UI::ModuleControllerDialog";

/**
 * @brief Every page of the settings dialog shows, with no error on the way,
 *        and Cancel closes it.
 */
auto SettingsPagesOpen(BattleContext& ctx) -> bool {
  Battle b(ctx);
  auto settings = b.OpenSettings();
  const auto pages = settings.ShowEveryPage();
  b.Expect(pages >= 5, u"settings-pages"_s, QString::number(pages));
  settings.Cancel();
  return b.Ok();
}

/// What the module controller listed, once it came and was closed.
struct ControllerList {
  QStringList ids;
  int active = 0;
};

/**
 * @brief Every module discovered loaded, and the module controller lists
 *        each one that did.
 */
auto ModulesLoaded(BattleContext& ctx) -> bool {
  Battle b(ctx);
  if (!b.Expect(Module::WaitForModuleLoading(ctx.GetOptions().timeout_ms),
                u"module-loading-finished"_s)) {
    return false;
  }
  const auto report = Module::CollectModuleStatusReport();
  QStringList refused;
  for (const auto& record : report.refused_modules) {
    refused.append((record.module_id.isEmpty() ? record.descriptor_path
                                               : record.module_id) +
                   u": "_s + record.reason);
  }
  b.Expect(report.loaded > 0, u"modules-loaded"_s,
           report.integrated_module_path);
  b.Expect(report.refused == 0, u"no-module-refused"_s, refused.join(u"; "_s));

  auto listed = QSharedPointer<ControllerList>::create();
  // The controller runs in a nested loop of its own until it closes.
  const auto came = Prim::OnWindow(
      ctx, u"module-controller"_s, QString::fromLatin1(kModuleControllerClass),
      [listed](QWidget* w) {
        auto* view = w->findChild<QListView*>(u"moduleListView"_s);
        auto* model = view != nullptr ? view->model() : nullptr;
        for (int row = 0; model != nullptr && row < model->rowCount(); ++row) {
          const auto index = model->index(row, 0);
          listed->ids.append(index.data(UI::kModuleIdRole).toString());
          if (index.data(UI::kModuleActiveRole).toBool()) ++listed->active;
        }
        if (auto* dialog = qobject_cast<QDialog*>(w)) dialog->reject();
      });
  Prim::Trigger(ctx, b.Action(u"module_controller_open"_s),
                u"module-controller-open"_s);
  if (!Prim::WaitFor(
          ctx, [came]() { return *came; }, u"module-controller-shown"_s)) {
    return false;
  }
  QStringList missing;
  for (const auto& id : report.loaded_modules) {
    if (!listed->ids.contains(id)) missing.append(id);
  }
  b.Expect(missing.isEmpty(), u"controller-lists-loaded-modules"_s,
           missing.join(u", "_s));
  b.Expect(listed->active > 0, u"some-module-active"_s,
           QString::number(listed->active));
  return b.Ok();
}

/// A style every Qt build has, and not the one battle runs start with.
const auto kChosenTheme = u"windows"_s;

/**
 * @brief Stage 1: a new theme, saved with the restart the dialog asks for.
 */
auto ThemeChanged(BattleContext& ctx) -> bool {
  Battle b(ctx);
  auto settings = b.OpenSettings("GpgFrontend::UI::AppearanceTab");
  auto* themes = Prim::Await<QComboBox>(
      ctx, settings.Page(), By::Name(u"themeComboBox"_s), u"theme-offered"_s);
  b.Expect(themes == nullptr || themes->currentText() != kChosenTheme,
           u"theme-not-yet-chosen"_s,
           themes != nullptr ? themes->currentText() : QString());
  Prim::Choose(ctx, themes, kChosenTheme, u"theme"_s);
  settings.OkAndRestart();
  if (!b.Ok()) return false;
  const auto saved = SettingItems::kTheme.Read(GetSettings());
  b.Expect(*ctx.RestartRequested() == kRestartCode,
           u"interface-reload-requested"_s,
           QString::number(*ctx.RestartRequested()));
  b.Expect(saved == kChosenTheme, u"theme-saved"_s, saved);
  return b.Ok();
}

/**
 * @brief Stage 2: the theme is still the one chosen, and in use.
 */
auto ThemeKept(BattleContext& ctx) -> bool {
  Battle b(ctx);
  const auto saved = SettingItems::kTheme.Read(GetSettings());
  const auto style = QApplication::style()->name();
  b.Expect(saved == kChosenTheme, u"theme-kept"_s, saved);
  b.Expect(style.compare(kChosenTheme, Qt::CaseInsensitive) == 0,
           u"theme-in-use"_s, style);
  return b.Ok();
}

}  // namespace

void RegisterAppBattles(QList<BattleScenario>& scenarios) {
  auto settings_windows = BattleBaseWindows();
  settings_windows.append(QString::fromLatin1(kSettingsDialogClass));
  scenarios.append({u"settings-pages-open"_s,
                    {u"smoke"_s},
                    {BattleEngine::kGNUPG, BattleEngine::kRPGP},
                    settings_windows,
                    SettingsPagesOpen});
  scenarios.append({u"settings-restart-persists"_s,
                    {u"full"_s},
                    {BattleEngine::kRPGP},
                    settings_windows,
                    ThemeChanged,
                    true,
                    {ThemeKept}});
  // The modules are the same whichever engine the database runs on.
  scenarios.append({u"modules-loaded"_s,
                    {u"smoke"_s},
                    {BattleEngine::kRPGP},
                    BattleBaseWindows(),
                    ModulesLoaded});
}

}  // namespace GpgFrontend::Screenshot
