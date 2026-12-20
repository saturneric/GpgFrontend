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

#include "shot/battle/prim/App.h"

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPointer>
#include <QRegularExpression>
#include <QStackedWidget>
#include <QTabWidget>
#include <QTableWidget>
#include <QWizard>

#include "shot/battle/prim/Ui.h"

namespace GpgFrontend::Screenshot::Prim {

auto ApplySettings(BattleContext& ctx, QWidget* settings) -> bool {
  if (!Live(ctx)) return false;
#ifdef Q_OS_MACOS
  auto* dialog = qobject_cast<QDialog*>(settings);
  if (!Expect(ctx, dialog != nullptr, u"settings-is-dialog"_s)) return false;
  dialog->accept();
  ctx.Step(u"settings-closed"_s);
  return Live(ctx);
#else
  auto* box =
      settings != nullptr ? settings->findChild<QDialogButtonBox*>() : nullptr;
  auto* ok = box != nullptr ? box->button(QDialogButtonBox::Ok) : nullptr;
  return Click(ctx, ok, u"settings-ok"_s);
#endif
}

SettingsDialog::SettingsDialog(Battle& battle, QWidget* dialog, QWidget* page)
    : battle_(&battle), dialog_(dialog), page_(page) {}

auto SettingsDialog::wait_closed(const QString& label) -> bool {
  // It deletes itself once closed, which may come before the wait looks.
  const QPointer<QWidget> alive(dialog_);
  const auto closed = WaitFor(
      battle_->Ctx(),
      [alive]() { return alive.isNull() || !alive->isVisible(); }, label);
  if (closed) page_ = nullptr;
  return closed;
}

auto SettingsDialog::ShowEveryPage() -> int {
  auto& ctx = battle_->Ctx();
  if (!Live(ctx) || dialog_ == nullptr) return 0;
  // The sidebar and the page stack are the dialog's own children; pages can
  // hold list and stacked widgets of their own deeper down.
  auto* stack = dialog_->findChild<QStackedWidget*>(QString(),
                                                    Qt::FindDirectChildrenOnly);
  auto* nav =
      dialog_->findChild<QListWidget*>(QString(), Qt::FindDirectChildrenOnly);
  if (!Expect(ctx, stack != nullptr && nav != nullptr, u"settings-layout"_s)) {
    return 0;
  }
  int pages = 0;
  for (int i = 0; i < nav->count() && Live(ctx); ++i) {
    const auto data = nav->item(i)->data(Qt::UserRole);
    if (!data.isValid()) continue;
    auto* entry = stack->widget(data.toInt());
    const auto label = nav->item(i)->text();
    if (!Expect(ctx, entry != nullptr, u"page-entry:"_s + label)) break;
    // A page joins the dialog the first time it is shown.
    if (!ctx.WaitUntil([&]() { nav->setCurrentRow(i); },
                       [&]() {
                         return entry->isVisible() &&
                                !entry->findChildren<QWidget*>().isEmpty();
                       },
                       {}, u"page-shown:"_s + label)) {
      break;
    }
    ctx.Step(u"page:"_s + label);
    ++pages;
  }
  return pages;
}

auto SettingsDialog::Ok() -> bool {
  auto& ctx = battle_->Ctx();
  if (!Live(ctx) || dialog_ == nullptr) return false;
  return ApplySettings(ctx, dialog_) && wait_closed(u"settings-applied"_s);
}

auto SettingsDialog::OkAndRestart() -> bool {
  auto& ctx = battle_->Ctx();
  if (!Live(ctx) || dialog_ == nullptr) return false;
  ctx.Expect({u"restart-required"_s, u"QMessageBox"_s,
              QRegularExpression(u"only take effect after"_s), [](QWidget* w) {
                auto* box = qobject_cast<QMessageBox*>(w);
                for (auto* button : box != nullptr
                                        ? box->buttons()
                                        : QList<QAbstractButton*>{}) {
                  if (box->buttonRole(button) == QMessageBox::AcceptRole) {
                    button->click();
                    return;
                  }
                }
              }});
  return ApplySettings(ctx, dialog_) &&
         WaitFor(
             ctx, [&ctx]() { return ctx.RestartRequested().has_value(); },
             u"restart-requested"_s);
}

auto SettingsDialog::Cancel() -> bool {
  auto& ctx = battle_->Ctx();
  if (!Live(ctx) || dialog_ == nullptr) return false;
  auto* dialog = qobject_cast<QDialog*>(dialog_);
  if (!Expect(ctx, dialog != nullptr, u"settings-is-dialog"_s)) return false;
  dialog->reject();
  return wait_closed(u"settings-cancelled"_s);
}

namespace {

constexpr auto kProfileManagerClass = "GpgFrontend::UI::ProfileManagerDialog";

/// Profiles On This Computer, opened from the Profiles menu.
auto OpenProfileManager(Battle& b) -> QWidget* {
  auto& ctx = b.Ctx();
  return Opens(
      ctx,
      [&]() {
        Trigger(ctx, b.Action(u"profile_manager"_s), u"manage-profiles"_s);
      },
      kProfileManagerClass, u"profile-manager-shown"_s);
}

}  // namespace

auto CreateProfile(Battle& b, const QString& name) -> bool {
  auto& ctx = b.Ctx();
  const auto opened = OnWindow(
      ctx, u"new-profile-wizard"_s, u"GpgFrontend::UI::ProfileCreateDialog"_s,
      [&ctx, name](QWidget* w) {
        auto* wizard = qobject_cast<QWizard*>(w);
        if (wizard == nullptr) return;
        Type(ctx,
             Find<QLineEdit>(wizard, By::Placeholder(u"for example: Work"_s)),
             name, u"profile-name"_s);
        // The defaults on the pages after it: the profile's own keyring.
        while (Live(ctx) && wizard->button(QWizard::NextButton)->isVisible()) {
          const auto page = wizard->currentId();
          Click(ctx, wizard->button(QWizard::NextButton), u"continue"_s);
          if (wizard->currentId() == page) break;
        }
        Click(ctx, wizard->button(QWizard::FinishButton), u"create-profile"_s);
      });
  // Open it now? No: this run stays in this window.
  OnMessageBox(ctx, u"profile-created"_s, u"is ready"_s, QMessageBox::No);
  if (!Trigger(ctx, b.Action(u"new_profile"_s), u"new-profile"_s) ||
      !WaitFor(
          ctx, [&ctx]() { return ctx.UnmetExpectations().isEmpty(); },
          u"profile-created-said"_s,
          [&ctx]() { return ctx.UnmetExpectations().join(u", "_s); })) {
    return false;
  }
  auto* manager = OpenProfileManager(b);
  auto* table = Await<QTableWidget>(ctx, manager, By::Class(u"QTableWidget"_s),
                                    u"profile-table"_s);
  const auto listed = WaitFor(
      ctx, [&]() { return RowHolding(table, name) >= 0; },
      u"profile-listed:"_s + name, [&]() { return ViewText(table); });
  Close(ctx, manager, u"profile-manager-closed"_s);
  return listed && *opened;
}

auto DeleteProfile(Battle& b, const QString& name) -> bool {
  auto& ctx = b.Ctx();
  auto* manager = OpenProfileManager(b);
  auto* table = Await<QTableWidget>(ctx, manager, By::Class(u"QTableWidget"_s),
                                    u"profile-table"_s);
  const auto row = table != nullptr ? RowHolding(table, name) : -1;
  if (!Expect(ctx, row >= 0, u"profile-row:"_s + name,
              table != nullptr ? ViewText(table) : QString())) {
    return false;
  }
  table->selectRow(row);
  OnMessageBox(ctx, u"delete-profile-first"_s, u"permanently"_s,
               QMessageBox::Yes);
  OnMessageBox(ctx, u"delete-profile-second"_s, u"cannot be undone"_s,
               QMessageBox::Yes);
  QAction* remove = nullptr;
  for (auto* action : manager->findChildren<QAction*>()) {
    if (SameLabel(action->text(), u"Delete..."_s)) remove = action;
  }
  const auto gone =
      Trigger(ctx, remove, u"delete-profile"_s) &&
      WaitFor(
          ctx, [&]() { return RowHolding(table, name) < 0; },
          u"profile-gone:"_s + name, [&]() { return ViewText(table); });
  Close(ctx, manager, u"profile-manager-closed"_s);
  return gone;
}

KeyDatabasesPage::KeyDatabasesPage(SettingsDialog& settings)
    : settings_(&settings) {}

auto KeyDatabasesPage::ctx() const -> BattleContext& {
  return settings_->Owner().Ctx();
}

auto KeyDatabasesPage::table(const QString& object_name) -> QTableWidget* {
  return Await<QTableWidget>(ctx(), settings_->Page(), By::Name(object_name),
                             object_name);
}

auto KeyDatabasesPage::Add(const QString& name) -> bool {
  auto& ctx = this->ctx();
  if (!Live(ctx) || !settings_->IsOpen()) return false;
  const auto engine = BattleEngineName(ctx.Engine()).toUpper();
  OnForm(ctx, u"key-database-form"_s,
         u"GpgFrontend::UI::KeyDatabaseEditDialog"_s,
         [&ctx, name, engine](QWidget* form) {
           Type(ctx, Find<QLineEdit>(form, By::Name(u"keyDBNameLineEdit"_s)),
                name, u"key-database-name"_s);
           if (auto* combo = Find<QComboBox>(
                   form, By::Name(u"keyDBBackendTypeComboBox"_s))) {
             const auto index = combo->findData(engine);
             if (index >= 0) combo->setCurrentIndex(index);
           }
         });
  auto* listed = table(u"keyDatabaseTable"_s);
  return Click(ctx, settings_->Page(), By::Name(u"addNewKeyDatabaseButton"_s),
               u"add-key-database"_s) &&
         WaitFor(
             ctx, [&]() { return RowHolding(listed, name) >= 0; },
             u"key-database-listed:"_s + name,
             [&]() { return ViewText(listed); });
}

auto KeyDatabasesPage::MoveToRecycleBin(const QString& name) -> bool {
  auto& ctx = this->ctx();
  auto* listed = table(u"keyDatabaseTable"_s);
  auto* bin = table(u"recycleBinTable"_s);
  const auto row = RowHolding(listed, name);
  if (!Expect(ctx, row >= 0, u"key-database-row:"_s + name, ViewText(listed))) {
    return false;
  }
  listed->selectRow(row);
  OnMessageBox(ctx, u"recycle-confirm"_s, u"from your key databases"_s,
               QMessageBox::Yes);
  auto* remove = settings_->Page()->findChild<QAction*>(
      u"actionRemove_Selected_Key_Database"_s);
  return Trigger(ctx, remove, u"move-to-recycle-bin"_s) &&
         WaitFor(
             ctx,
             [&]() {
               return RowHolding(listed, name) < 0 &&
                      RowHolding(bin, name) >= 0;
             },
             u"key-database-in-recycle-bin"_s, [&]() { return ViewText(bin); });
}

auto KeyDatabasesPage::Restore(const QString& name) -> bool {
  auto& ctx = this->ctx();
  auto* tabs =
      Await<QTabWidget>(ctx, settings_->Page(), By::Name(u"keyDatabaseTabs"_s),
                        u"key-database-tabs"_s);
  auto* bin = table(u"recycleBinTable"_s);
  auto* listed = table(u"keyDatabaseTable"_s);
  if (tabs == nullptr || bin == nullptr || listed == nullptr) return false;
  tabs->setCurrentWidget(
      settings_->Page()->findChild<QWidget*>(u"recycleBinTab"_s));
  // Listed once the database it was has let go of the folder, which can be
  // after the dialog opened (GnuPG on Windows takes a while).
  if (!WaitFor(
          ctx, [&]() { return RowHolding(bin, name) >= 0; },
          u"recycled-row:"_s + name, [&]() { return ViewText(bin); })) {
    return false;
  }
  bin->selectRow(RowHolding(bin, name));
  return Click(ctx, settings_->Page(), By::Name(u"recycleBinRestoreButton"_s),
               u"restore"_s) &&
         WaitFor(
             ctx, [&]() { return RowHolding(listed, name) >= 0; },
             u"key-database-restored"_s, [&]() { return ViewText(listed); });
}

}  // namespace GpgFrontend::Screenshot::Prim
