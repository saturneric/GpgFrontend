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

#include "shot/battle/prim/Modules.h"

#include <QAbstractItemModel>
#include <QDialog>
#include <QListView>
#include <QPushButton>
#include <QToolButton>
#include <QTreeView>

#include "shot/battle/prim/Ui.h"
#include "shot/scenarios/ScenarioHelpers.h"
#include "ui/main_window/MainWindow.h"
#include "ui/widgets/ModuleListView.h"

namespace GpgFrontend::Screenshot::Prim {

namespace {

constexpr auto kControllerClass = "GpgFrontend::UI::ModuleControllerDialog";

/// Every row of @p model below @p parent, depth first.
void CollectRows(const QAbstractItemModel* model, const QModelIndex& parent,
                 QStringList& rows) {
  for (int row = 0; row < model->rowCount(parent); ++row) {
    const auto index = model->index(row, 0, parent);
    rows.append(index.data().toString());
    CollectRows(model, index, rows);
  }
}

}  // namespace

auto SetModuleActive(Battle& b, const QString& module_id, bool on) -> bool {
  auto& ctx = b.Ctx();
  if (!Live(ctx)) return false;
  const auto label = (on ? u"activate:"_s : u"deactivate:"_s) + module_id;
  // The controller runs in a nested loop of its own until it closes.
  const auto came = OnWindow(
      ctx, label, QString::fromLatin1(kControllerClass),
      [&ctx, module_id, on, label](QWidget* w) {
        auto* view = w->findChild<QListView*>(u"moduleListView"_s);
        auto* model = view != nullptr ? view->model() : nullptr;
        for (int row = 0; model != nullptr && row < model->rowCount(); ++row) {
          const auto index = model->index(row, 0);
          if (index.data(UI::kModuleIdRole).toString() == module_id) {
            view->setCurrentIndex(index);
          }
        }
        auto* button =
            w->findChild<QPushButton*>(u"activateOrDeactivateButton"_s);
        auto* chip = w->findChild<QLabel*>(u"statusChipLabel"_s);
        const auto action = on ? u"Activate"_s : u"Deactivate"_s;
        // Shown as rich text, the state's colour around it.
        const auto state = on ? u"● Active"_s : u"○ Inactive"_s;
        WaitFor(
            ctx,
            [&]() {
              return button != nullptr && button->isEnabled() &&
                     button->text() == action;
            },
            label + u"-offered"_s,
            [&]() { return button != nullptr ? button->text() : QString(); });
        Click(ctx, button, label);
        WaitFor(
            ctx,
            [&]() { return chip != nullptr && chip->text().contains(state); },
            label + u"-done"_s,
            [&]() { return chip != nullptr ? chip->text() : QString(); });
        if (auto* dialog = qobject_cast<QDialog*>(w)) dialog->reject();
      });
  Trigger(ctx, b.Action(u"module_controller_open"_s), label);
  return WaitFor(ctx, [came]() { return *came; }, label + u"-controller"_s);
}

auto InspectorText(Battle& b, const std::function<void()>& open) -> QString {
  auto& ctx = b.Ctx();
  auto* frame = Opens(ctx, open, kNativeDialogClass, u"inspector-shown"_s);
  if (frame == nullptr) return {};
  // The packet tree, and the ones beside it for the selected packet.
  QStringList rows;
  WaitFor(
      ctx,
      [&]() {
        rows.clear();
        for (auto* tree : frame->findChildren<QTreeView*>()) {
          CollectRows(tree->model(), {}, rows);
        }
        return !rows.isEmpty();
      },
      u"inspector-filled"_s);
  rows.append(LabelsText(frame));
  Close(ctx, frame, u"inspector-closed"_s);
  return rows.join(u'\n');
}

auto EmailSecurity(const Battle& b) -> QString {
  auto* button =
      b.Window() != nullptr
          ? b.Window()->findChild<QToolButton*>(u"emailSecurityButton"_s)
          : nullptr;
  return button != nullptr ? button->text() : QString();
}

}  // namespace GpgFrontend::Screenshot::Prim
