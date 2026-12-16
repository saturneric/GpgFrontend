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
#include <QDialogButtonBox>
#include <QListView>
#include <QListWidget>
#include <QPointer>
#include <QPushButton>
#include <QStackedWidget>
#include <QStyle>

#include "core/function/GlobalSettingStation.h"
#include "core/function/SettingCatalog.h"
#include "core/module/ModuleStatusReport.h"
#include "shot/battle/BattleScenario.h"
#include "shot/battle/BattleSteps.h"
#include "shot/scenarios/ScenarioHelpers.h"
#include "ui/main_window/MainWindow.h"
#include "ui/widgets/ModuleListView.h"

/**
 * @file AppBattles.cpp
 * @brief The application around the operations: settings and modules.
 */

namespace GpgFrontend::Screenshot {

namespace {

constexpr auto kSettingsDialogClass = "GpgFrontend::UI::SettingsDialog";
constexpr auto kModuleControllerClass =
    "GpgFrontend::UI::ModuleControllerDialog";

/**
 * @brief Every page of the settings dialog shows, with no error on the way,
 *        and Cancel closes it.
 */
auto SettingsPagesOpen(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, QString());
  auto* action =
      window != nullptr ? window->findChild<QAction*>(u"settings"_s) : nullptr;
  if (!ctx.Check(action != nullptr, u"settings-available"_s)) return false;
  auto* dialog = WaitForTopLevel(
      ctx, [&]() { action->trigger(); }, kSettingsDialogClass,
      u"settings-dialog-shown"_s);
  if (dialog == nullptr) return false;

  auto* stack =
      dialog->findChild<QStackedWidget*>(QString(), Qt::FindDirectChildrenOnly);
  auto* nav =
      dialog->findChild<QListWidget*>(QString(), Qt::FindDirectChildrenOnly);
  if (!ctx.Check(stack != nullptr && nav != nullptr, u"settings-layout"_s)) {
    return false;
  }
  int pages = 0;
  for (int i = 0; i < nav->count(); ++i) {
    const auto data = nav->item(i)->data(Qt::UserRole);
    if (!data.isValid()) continue;
    auto* entry = stack->widget(data.toInt());
    const auto label = nav->item(i)->text();
    // A page joins the dialog the first time it is shown.
    if (!ctx.Check(entry != nullptr, u"page-entry:"_s + label) ||
        !ctx.WaitUntil([&]() { nav->setCurrentRow(i); },
                       [&]() {
                         return entry->isVisible() &&
                                !entry->findChildren<QWidget*>().isEmpty();
                       },
                       {}, u"page-shown:"_s + label)) {
      return false;
    }
    ctx.Step(u"page:"_s + label);
    ++pages;
  }
  if (!ctx.Check(pages >= 5, u"settings-pages"_s, QString::number(pages))) {
    return false;
  }
  auto* settings = qobject_cast<QDialog*>(dialog);
  // It deletes itself once closed, which may come before the check runs.
  const QPointer<QWidget> alive(dialog);
  return ctx.Check(settings != nullptr, u"settings-is-dialog"_s) &&
         ctx.WaitUntil([&]() { settings->reject(); },
                       [&]() { return alive.isNull() || !alive->isVisible(); },
                       {}, u"settings-cancelled"_s);
}

/**
 * @brief Every module discovered loaded, and the module controller lists
 *        each one that did.
 */
auto ModulesLoaded(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, QString());
  if (window == nullptr) return false;
  if (!ctx.Check(Module::WaitForModuleLoading(ctx.GetOptions().timeout_ms),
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
  if (!ctx.Check(report.loaded > 0, u"modules-loaded"_s,
                 report.integrated_module_path) ||
      !ctx.Check(report.refused == 0, u"no-module-refused"_s,
                 refused.join(u"; "_s))) {
    return false;
  }

  auto* action = window->findChild<QAction*>(u"module_controller_open"_s);
  if (!ctx.Check(action != nullptr, u"module-controller-available"_s)) {
    return false;
  }
  auto listed = QSharedPointer<QStringList>::create();
  auto active = QSharedPointer<int>::create(0);
  auto seen = QSharedPointer<bool>::create(false);
  ctx.Expect(
      {u"module-controller"_s, QString::fromLatin1(kModuleControllerClass),
       QRegularExpression(), [listed, active, seen](QWidget* w) {
         auto* view = w->findChild<QListView*>(u"moduleListView"_s);
         auto* model = view != nullptr ? view->model() : nullptr;
         for (int row = 0; model != nullptr && row < model->rowCount(); ++row) {
           const auto index = model->index(row, 0);
           listed->append(index.data(UI::kModuleIdRole).toString());
           if (index.data(UI::kModuleActiveRole).toBool()) ++*active;
         }
         *seen = true;
         if (auto* dialog = qobject_cast<QDialog*>(w)) dialog->reject();
       }});
  // The controller runs in a nested loop of its own until it closes.
  action->trigger();
  if (!ctx.WaitUntil(
          {}, [&]() { return *seen; }, {}, u"module-controller-shown"_s)) {
    return false;
  }
  QStringList missing;
  for (const auto& id : report.loaded_modules) {
    if (!listed->contains(id)) missing.append(id);
  }
  return ctx.Check(missing.isEmpty(), u"controller-lists-loaded-modules"_s,
                   missing.join(u", "_s)) &&
         ctx.Check(*active > 0, u"some-module-active"_s,
                   QString::number(*active));
}

/// A style every Qt build has, and not the one battle runs start with.
const auto kChosenTheme = u"windows"_s;

/**
 * @brief Stage 1: a new theme, saved with the restart the dialog asks for.
 */
auto ThemeChanged(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, QString());
  if (window == nullptr) return false;
  const auto [dialog, page] =
      OpenSettingsPage(ctx, window, "GpgFrontend::UI::AppearanceTab");
  if (page == nullptr) return false;
  auto* themes = page->findChild<QComboBox*>(u"themeComboBox"_s);
  const auto index = themes != nullptr ? themes->findText(kChosenTheme) : -1;
  if (!ctx.Check(index >= 0 && index != themes->currentIndex(),
                 u"theme-offered"_s,
                 themes != nullptr ? themes->currentText() : u"none"_s)) {
    return false;
  }
  themes->setCurrentIndex(index);

  ctx.Expect({u"restart-required"_s, u"QMessageBox"_s,
              QRegularExpression(u"only take effect after"_s), [](QWidget* w) {
                auto* box = qobject_cast<QMessageBox*>(w);
                for (auto* button : box != nullptr
                                        ? box->buttons()
                                        : QList<QAbstractButton*>{}) {
                  if (box->buttonRole(button) == QMessageBox::AcceptRole) {
                    button->click();
                  }
                }
              }});
  auto* buttons = dialog->findChild<QDialogButtonBox*>();
  auto* ok =
      buttons != nullptr ? buttons->button(QDialogButtonBox::Ok) : nullptr;
  if (!ctx.Check(ok != nullptr, u"settings-ok-button"_s)) return false;
  if (!ctx.WaitUntil([&]() { ok->click(); },
                     [&]() { return ctx.RestartRequested().has_value(); }, {},
                     u"restart-requested"_s)) {
    return false;
  }
  const auto saved = SettingItems::kTheme.Read(GetSettings());
  return ctx.Check(*ctx.RestartRequested() == kRestartCode,
                   u"interface-reload-requested"_s,
                   QString::number(*ctx.RestartRequested())) &&
         ctx.Check(saved == kChosenTheme, u"theme-saved"_s, saved);
}

/**
 * @brief Stage 2: the theme is still the one chosen, and in use.
 */
auto ThemeKept(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, QString());
  if (window == nullptr) return false;
  const auto saved = SettingItems::kTheme.Read(GetSettings());
  const auto style = QApplication::style()->name();
  return ctx.Check(saved == kChosenTheme, u"theme-kept"_s, saved) &&
         ctx.Check(style.compare(kChosenTheme, Qt::CaseInsensitive) == 0,
                   u"theme-in-use"_s, style);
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
