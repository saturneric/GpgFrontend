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
#include <QLabel>
#include <QRegularExpression>
#include <QTabWidget>
#include <QTableWidget>

#include "shot/battle/BattleScenario.h"
#include "shot/battle/BattleSteps.h"
#include "shot/scenarios/ScenarioHelpers.h"
#include "ui/main_window/MainWindow.h"

/**
 * @file KeyBattles.cpp
 * @brief Keys coming and going: import, delete, generate.
 */

namespace GpgFrontend::Screenshot {

namespace {

using UI::MainWindow;

/// On the mock key server and in no database a battle run starts with.
const auto kGraceEmail = u"grace@example.org"_s;
const auto kGraceKeyFile = u"3818A814A0DE75F628AF39C9F32819327EBEC29F.asc"_s;

/// The passphrase battle runs give the keys they make.
const auto kNewKeyPassphrase = u"battle-passphrase-1"_s;

auto ReadKeyServerKey(BattleContext& ctx, const QString& name) -> QByteArray {
  return ReadFixture(ctx, u"../keyserver/"_s + name);
}

/**
 * @brief Open Key Management on the engine's database.
 * @return its "All" table, or null after recording the failure
 */
auto OpenKeyMgmtTable(BattleContext& ctx, MainWindow* window,
                      const QString& listed_email) -> QTableView* {
  auto* action = window->findChild<QAction*>(u"open_key_management"_s);
  if (action == nullptr) {
    ctx.Fail(kEXIT_USAGE, u"key-management-unavailable"_s);
    return nullptr;
  }
  auto* mgmt = WaitForTopLevel(
      ctx, [&]() { action->trigger(); }, kKeyMgmtClass,
      u"key-management-shown"_s);
  if (mgmt == nullptr) return nullptr;
  auto* table = mgmt->findChild<QTableView*>(u"all"_s);
  if (table == nullptr) {
    ctx.Fail(kEXIT_USAGE, u"key-management-table-missing"_s, u"all"_s);
    return nullptr;
  }
  const auto& keys = ctx.Keys();
  if (!keys.database_name.isEmpty() &&
      !SwitchDatabaseIn(ctx, mgmt, table, keys.database_name, listed_email)) {
    return nullptr;
  }
  if (!WaitKeyListed(ctx, table, listed_email, true,
                     u"key-management-lists-key"_s)) {
    return nullptr;
  }
  ctx.Step(u"key-management"_s);
  return table;
}

auto ImportDelete(BattleContext& ctx) -> bool {
  const auto data = ReadKeyServerKey(ctx, kGraceKeyFile);
  auto* window = OpenBattleWindow(ctx, u"import and delete"_s);
  if (window == nullptr || data.isEmpty()) return false;
  auto* table = KeyTable(window);

  if (!ImportKeyData(ctx, data) ||
      !WaitKeyListed(ctx, table, kGraceEmail, true, u"imported-key-listed"_s)) {
    return false;
  }

  auto* mgmt_table = OpenKeyMgmtTable(ctx, window, kGraceEmail);
  if (mgmt_table == nullptr ||
      !SelectKeyRow(ctx, mgmt_table, kGraceEmail.toLatin1().constData())) {
    return false;
  }
  auto* remove =
      mgmt_table->window()->findChild<QAction*>(u"delete_selected_keys"_s);
  if (!ctx.Check(remove != nullptr && remove->isEnabled(),
                 u"delete-action-enabled"_s)) {
    return false;
  }
  ExpectMessageBox(ctx, u"delete-confirmation"_s, u"[Dd]elete"_s,
                   QMessageBox::Yes);
  remove->trigger();
  return WaitKeyListed(ctx, mgmt_table, kGraceEmail, false,
                       u"deleted-key-gone"_s) &&
         WaitKeyListed(ctx, table, kGraceEmail, false,
                       u"deleted-key-gone-from-main-window"_s);
}

/**
 * @brief Quick Generate with a passphrase: the key it reports is listed.
 */
auto QuickGenerate(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, u"quick generate"_s);
  if (window == nullptr) return false;
  auto* table = KeyTable(window);
  auto* action = window->findChild<QAction*>(u"quick_generate_key"_s);
  if (!ctx.Check(action != nullptr && action->isEnabled(),
                 u"quick-generate-enabled"_s)) {
    return false;
  }

  AnswerNewKeyPassphrase(ctx, kNewKeyPassphrase);
  const auto report = QSharedPointer<QString>::create();
  ctx.Expect({u"key-generated"_s, u"QMessageBox"_s,
              QRegularExpression(u"generated"_s), [report](QWidget* w) {
                auto* box = qobject_cast<QMessageBox*>(w);
                if (box == nullptr) return;
                *report = box->text();
                box->button(QMessageBox::Ok)->click();
              }});
  const auto rows = table->model()->rowCount();
  // Generation runs in a nested loop of its own until the report closes.
  action->trigger();
  if (!ctx.WaitUntil(
          {}, [&]() { return !report->isEmpty(); }, {},
          u"key-generated-reported"_s)) {
    return false;
  }

  static const QRegularExpression kEmail(u"[\\w.+-]+@[\\w.-]+"_s);
  const auto email = kEmail.match(*report).captured();
  if (!ctx.Check(!email.isEmpty(), u"report-names-the-key"_s,
                 report->left(160))) {
    return false;
  }
  if (ctx.Engine() == BattleEngine::kGNUPG) {
    // The passphrase went in through the agent's prompt, not around it.
    const auto log = ReadPinentryLog();
    if (!ctx.Check(log.answered >= 1, u"pinentry-gave-the-passphrase"_s,
                   u"%1 answered of %2"_s.arg(log.answered).arg(log.asked))) {
      return false;
    }
  }
  return WaitKeyListed(ctx, table, email, true, u"generated-key-listed"_s) &&
         ctx.Check(table->model()->rowCount() == rows + 1, u"one-key-added"_s,
                   u"%1 -> %2"_s.arg(rows).arg(table->model()->rowCount()));
}

/**
 * @brief Append the own key's public part to the editor: an armored public
 *        key, nothing secret, that imports again.
 */
auto ExportPublic(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, QString());
  if (window == nullptr) return false;
  const auto email = ctx.Keys().own_email;
  if (!SelectKeyRow(ctx, KeyTable(window), email.toLatin1().constData())) {
    return false;
  }
  auto* action = window->findChild<QAction*>(u"append_selected_keys"_s);
  if (!ctx.Check(action != nullptr && action->isEnabled(),
                 u"append-key-enabled"_s)) {
    return false;
  }
  action->trigger();
  ctx.Step(u"append-public-key"_s);

  const auto text = EditorText(window);
  if (!ctx.Check(text.contains("-----BEGIN PGP PUBLIC KEY BLOCK-----"_L1),
                 u"editor-holds-public-key"_s, text.left(80)) ||
      !ctx.Check(!text.contains("PRIVATE KEY"_L1), u"nothing-secret-exported"_s,
                 text.left(80))) {
    return false;
  }
  return ImportKeyData(ctx, text.toUtf8()) &&
         WaitKeyListed(ctx, KeyTable(window), email, true,
                       u"key-still-listed"_s);
}

/**
 * @brief Key details of the own key: every tab shows, and the ones about
 *        the key name it.
 */
auto DetailsTabs(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, QString());
  if (window == nullptr) return false;
  const auto email = ctx.Keys().own_email;
  auto* action = window->findChild<QAction*>(u"show_key_details"_s);
  if (!ctx.Check(action != nullptr, u"show-details-available"_s) ||
      !SelectKeyRow(ctx, KeyTable(window), email.toLatin1().constData())) {
    return false;
  }
  auto* dialog = WaitForTopLevel(
      ctx, [&]() { action->trigger(); }, kKeyDetailsClass,
      u"key-details-shown"_s);
  if (dialog == nullptr) return false;
  auto* tabs = dialog->findChild<QTabWidget*>();
  if (!ctx.Check(tabs != nullptr && tabs->count() >= 3, u"details-tabs"_s,
                 QString::number(tabs != nullptr ? tabs->count() : 0))) {
    return false;
  }
  for (int i = 0; i < tabs->count(); ++i) {
    auto* tab = tabs->widget(i);
    const auto name = QString::fromLatin1(tab->metaObject()->className());
    if (!ctx.WaitUntil([&]() { tabs->setCurrentIndex(i); },
                       [&]() { return tab->isVisible(); }, {},
                       u"tab-shown:"_s + name)) {
      return false;
    }
    ctx.Step(u"tab:"_s + name);
  }

  auto* detail = ShowTab(ctx, dialog, "GpgFrontend::UI::KeyPairDetailTab");
  if (detail == nullptr) return false;
  QStringList labels;
  for (auto* label : detail->findChildren<QLabel*>()) {
    labels.append(label->text());
  }
  if (!ctx.Check(labels.join(u'\n').contains(email), u"detail-names-email"_s,
                 email)) {
    return false;
  }
  auto* subkeys = ShowTab(ctx, dialog, "GpgFrontend::UI::KeyPairSubkeyTab");
  auto* subkey_list =
      subkeys != nullptr ? subkeys->findChild<QTableWidget*>() : nullptr;
  if (!ctx.Check(subkey_list != nullptr && subkey_list->rowCount() >= 2,
                 u"subkeys-listed"_s,
                 QString::number(
                     subkey_list != nullptr ? subkey_list->rowCount() : -1))) {
    return false;
  }
  auto* uids = ShowTab(ctx, dialog, "GpgFrontend::UI::KeyPairUIDTab");
  auto* uid_list = uids != nullptr ? uids->findChild<QTableWidget*>() : nullptr;
  bool named = false;
  for (int row = 0; uid_list != nullptr && row < uid_list->rowCount(); ++row) {
    for (int col = 0; col < uid_list->columnCount(); ++col) {
      const auto* item = uid_list->item(row, col);
      if (item != nullptr && item->text().contains(email)) named = true;
    }
  }
  if (!ctx.Check(named, u"uid-listed"_s, email)) return false;
  dialog->close();
  return true;
}

}  // namespace

void RegisterKeyBattles(QList<BattleScenario>& scenarios) {
  auto windows = BattleBaseWindows();
  windows.append(QString::fromLatin1(kKeyMgmtClass));
  scenarios.append({u"key-import-delete"_s,
                    {u"smoke"_s},
                    {BattleEngine::kGNUPG, BattleEngine::kRPGP},
                    windows,
                    ImportDelete});
  scenarios.append({u"key-export-public"_s,
                    {u"smoke"_s},
                    {BattleEngine::kGNUPG, BattleEngine::kRPGP},
                    BattleBaseWindows(),
                    ExportPublic});
  auto details_windows = BattleBaseWindows();
  details_windows.append(QString::fromLatin1(kKeyDetailsClass));
  scenarios.append({u"key-details-tabs"_s,
                    {u"smoke"_s},
                    {BattleEngine::kGNUPG, BattleEngine::kRPGP},
                    details_windows,
                    DetailsTabs});
  scenarios.append({u"key-quick-generate"_s,
                    {u"smoke"_s, u"needs:pinentry"_s},
                    {BattleEngine::kGNUPG, BattleEngine::kRPGP},
                    BattleBaseWindows(),
                    QuickGenerate});
}

}  // namespace GpgFrontend::Screenshot
