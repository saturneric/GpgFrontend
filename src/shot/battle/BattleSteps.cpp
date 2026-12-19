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

#include "shot/battle/BattleSteps.h"

#include <QAbstractButton>
#include <QAction>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QLineEdit>
#include <QMenu>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSaveFile>
#include <QToolButton>
#include <QTreeView>

#include "core/model/GFBuffer.h"
#include "sdk/GFSDKHostCommands.hpp"
#include "shot/scenarios/ScenarioHelpers.h"
#include "ui/command/CommandRegistry.h"
#include "ui/main_window/MainWindow.h"
#include "ui/widgets/InfoBoardWidget.h"

namespace GpgFrontend::Screenshot {

namespace {

/// Big enough for the key list and the editor, small enough for a CI
/// runner's screen.
constexpr QSize kBattleWindowSize(1100, 760);

/// The button that accepts @p dialog: the Ok of its button box, else its
/// default push button. In that order: a dialog that names no default gets
/// the first auto-default button, which some platform layouts put Cancel in.
auto AcceptButton(QWidget* dialog) -> QAbstractButton* {
  for (auto* box : dialog->findChildren<QDialogButtonBox*>()) {
    if (auto* ok = box->button(QDialogButtonBox::Ok); ok != nullptr) {
      return ok;
    }
  }
  for (auto* button : dialog->findChildren<QPushButton*>()) {
    if (button->isVisible() && button->isDefault()) return button;
  }
  return nullptr;
}

}  // namespace

auto OpenBattleWindow(BattleContext& ctx, const QString& text)
    -> UI::MainWindow* {
  auto* window = OpenMainWindow(ctx, kBattleWindowSize, u"battle.txt"_s, text);
  if (window == nullptr) return nullptr;
  const auto& keys = ctx.Keys();
  if (!keys.database_name.isEmpty() &&
      !SwitchKeyDatabase(ctx, window, keys.database_name, keys.own_email)) {
    return nullptr;
  }
  ctx.Step(u"main-window"_s);
  return window;
}

auto SwitchDatabaseIn(BattleContext& ctx, QWidget* root, QTableView* table,
                      const QString& name, const QString& email) -> bool {
  auto* button = root->findChild<QToolButton*>(u"switchContextButton"_s);
  QAction* entry = nullptr;
  QStringList offered;
  for (auto* action : button != nullptr && button->menu() != nullptr
                          ? button->menu()->actions()
                          : QList<QAction*>{}) {
    if (action->text().contains(name)) entry = action;
    if (!action->isSeparator()) offered.append(action->text());
  }
  if (entry == nullptr) {
    ctx.Fail(kEXIT_USAGE, u"key-database-missing"_s,
             name + u" in: "_s + offered.join(u" | "_s));
    return false;
  }
  return ctx.WaitUntil([&]() { entry->trigger(); },
                       [&]() {
                         return button->text().contains(name) &&
                                RowOf(table, email) >= 0;
                       },
                       {}, u"key-database-switched"_s,
                       [&]() { return u"button=%1"_s.arg(button->text()); });
}

auto OpenKeyMgmtTable(BattleContext& ctx, UI::MainWindow* window,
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

void ExpectFileDialog(BattleContext& ctx, const QString& label,
                      const QString& title, const QString& path) {
  ctx.Expect({label, u"QFileDialog"_s,
              QRegularExpression(QRegularExpression::escape(title)),
              [path](QWidget* w) {
                auto* dialog = qobject_cast<QFileDialog*>(w);
                if (dialog == nullptr) return;
                dialog->selectFile(path);
                // selectFile() leaves the name box alone while it has the
                // focus, as it has where the dialog is the active window
                // (macOS): type the path there.
                if (auto* name =
                        dialog->findChild<QLineEdit*>(u"fileNameEdit"_s)) {
                  name->setText(path);
                }
                QMetaObject::invokeMethod(dialog, "accept");
              }});
}

auto CheckOnly(BattleContext& ctx, UI::MainWindow* window, const QString& email)
    -> bool {
  auto* table = KeyTable(window);
  auto* model = table->model();
  for (int row = 0; row < model->rowCount(); ++row) {
    model->setData(model->index(row, 0), Qt::Unchecked, Qt::CheckStateRole);
  }
  return CheckKeyRow(ctx, table, email.toLatin1().constData());
}

auto EditorText(UI::MainWindow* window) -> QString {
  auto* editor = CurrentEditor(window);
  return editor != nullptr ? editor->toPlainText() : QString();
}

void SetEditorText(UI::MainWindow* window, const QString& text) {
  if (auto* editor = CurrentEditor(window); editor != nullptr) {
    editor->setPlainText(text);
  }
}

auto RunTextOperation(BattleContext& ctx, UI::MainWindow* window,
                      void (UI::MainWindow::*slot)(), const QString& label)
    -> std::optional<BattleStatus> {
  return RunOperation(
      ctx, window, [window, slot]() { (window->*slot)(); }, label);
}

auto RunOperation(BattleContext& ctx, UI::MainWindow* window,
                  const std::function<void()>& action, const QString& label)
    -> std::optional<BattleStatus> {
  auto* board = window->findChild<UI::InfoBoardWidget*>();
  if (board == nullptr) {
    ctx.Fail(kEXIT_USAGE, u"no-info-board"_s);
    return std::nullopt;
  }
  std::optional<BattleStatus> status;
  const auto posted = ctx.WaitUntil(
      action, [&]() { return status.has_value(); },
      {[&](const std::function<void()>& check) {
        return QObject::connect(board, &UI::InfoBoardWidget::SignalResultPosted,
                                board, [&status, check](InfoBoardStatus s) {
                                  status = static_cast<BattleStatus>(s);
                                  check();
                                });
      }},
      label);
  if (!posted) return std::nullopt;
  ctx.Step(label);
  return status;
}

void ExpectMessageBox(BattleContext& ctx, const QString& label,
                      const QString& pattern,
                      QMessageBox::StandardButton button, int times) {
  ctx.Expect({label, u"QMessageBox"_s, QRegularExpression(pattern),
              [button](QWidget* w) {
                auto* box = qobject_cast<QMessageBox*>(w);
                if (box == nullptr) return;
                if (auto* b = box->button(button); b != nullptr) b->click();
              },
              times});
}

void ExpectPassphraseDialog(BattleContext& ctx, const QString& label,
                            const QString& passphrase, int times) {
  ctx.Expect({label, u"GpgFrontend::UI::PassphraseDialog"_s,
              QRegularExpression(),
              [passphrase](QWidget* dialog) {
                for (auto* edit : dialog->findChildren<QLineEdit*>()) {
                  if (edit->echoMode() == QLineEdit::Password) {
                    edit->setText(passphrase);
                  }
                }
                if (auto* ok = AcceptButton(dialog); ok != nullptr) {
                  ok->click();
                }
              },
              times});
}

void ExpectSigningKeyPicker(BattleContext& ctx, const QString& email) {
  ctx.Expect(
      {u"signing-key-picker"_s, u"GpgFrontend::UI::SigningKeysPicker"_s,
       QRegularExpression(), [email](QWidget* dialog) {
         // Its tree lists the primary keys at the top level.
         auto* tree = dialog->findChild<QTreeView*>();
         auto* model = tree != nullptr ? tree->model() : nullptr;
         for (int row = 0; model != nullptr && row < model->rowCount(); ++row) {
           for (int col = 0; col < model->columnCount(); ++col) {
             if (model->index(row, col).data().toString().contains(email)) {
               model->setData(model->index(row, 0), Qt::Checked,
                              Qt::CheckStateRole);
               break;
             }
           }
         }
         if (auto* ok = AcceptButton(dialog); ok != nullptr) {
           ok->click();
         }
       }});
}

void AnswerPassphrases(BattleContext& ctx, const QString& label,
                       const QStringList& answers) {
  if (ctx.Engine() == BattleEngine::kRPGP) {
    for (const auto& answer : answers) {
      if (answer == QLatin1StringView(kCancelPassphrase)) {
        ctx.Expect({label, u"GpgFrontend::UI::PassphraseDialog"_s,
                    QRegularExpression(), [](QWidget* dialog) {
                      if (auto* d = qobject_cast<QDialog*>(dialog)) d->reject();
                    }});
      } else {
        ExpectPassphraseDialog(ctx, label, answer);
      }
    }
    return;
  }
  // GnuPG asks through its agent's pinentry, which battle mode points at the
  // scripted one; it answers from this file, one line per prompt, and counts
  // what it took in a file beside it.
  const auto path = qEnvironmentVariable(kBattlePinentryAnswerEnv);
  QSaveFile file(path);
  if (path.isEmpty() || !file.open(QIODevice::WriteOnly)) {
    ctx.Fail(kEXIT_USAGE, u"pinentry-answer-unwritable"_s, path);
    return;
  }
  file.write((answers.join(u'\n') + u'\n').toUtf8());
  if (!file.commit() ||
      (QFile::exists(path + u".used"_s) && !QFile::remove(path + u".used"_s))) {
    ctx.Fail(kEXIT_USAGE, u"pinentry-answer-unwritable"_s, path);
    return;
  }
  ctx.Step(u"pinentry:"_s + label);
}

void AnswerNewKeyPassphrase(BattleContext& ctx, const QString& passphrase) {
  AnswerPassphrases(ctx, u"new-key-passphrase"_s, {passphrase});
}

auto ReadPinentryLog() -> PinentryLog {
  QFile file(qEnvironmentVariable(kBattlePinentryAnswerEnv) + u".log"_s);
  PinentryLog log;
  if (!file.open(QIODevice::ReadOnly)) return log;
  for (const auto& line : file.readAll().split('\n')) {
    if (!line.startsWith("GETPIN")) continue;
    ++log.asked;
    if (line.contains("answered=True")) ++log.answered;
  }
  return log;
}

auto ReadFixture(BattleContext& ctx, const QString& name) -> QByteArray {
  QFile file(QDir(ctx.GetOptions().fixtures).filePath(name));
  if (!file.open(QIODevice::ReadOnly)) {
    ctx.Fail(kEXIT_USAGE, u"fixture-missing"_s, file.fileName());
    return {};
  }
  return file.readAll();
}

auto BattleFilesDir(BattleContext& ctx) -> QString {
  // Beside the pinentry's answer file, which battle mode puts in the run's
  // output folder.
  const auto answer = qEnvironmentVariable(kBattlePinentryAnswerEnv);
  const auto dir = QFileInfo(answer).dir().filePath(u"files"_s);
  if (answer.isEmpty() || !QDir().mkpath(dir)) {
    ctx.Fail(kEXIT_OUTPUT, u"files-dir-unavailable"_s, dir);
    return {};
  }
  return dir;
}

auto WriteBattleFile(BattleContext& ctx, const QString& name,
                     const QByteArray& data) -> QString {
  const auto dir = BattleFilesDir(ctx);
  if (dir.isEmpty()) return {};
  QFile file(QDir(dir).filePath(name));
  if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate) ||
      file.write(data) != data.size()) {
    ctx.Fail(kEXIT_OUTPUT, u"file-write-failed"_s, file.fileName());
    return {};
  }
  return file.fileName();
}

auto ReadBattleFile(const QString& path) -> QByteArray {
  QFile file(path);
  if (!file.open(QIODevice::ReadOnly)) return {};
  return file.readAll();
}

auto ImportKeyData(BattleContext& ctx, const QByteArray& data) -> bool {
  auto reported = QSharedPointer<bool>::create(false);
  ctx.Expect({u"import-report"_s, u"GpgFrontend::UI::KeyImportDetailDialog"_s,
              QRegularExpression(), [reported](QWidget* w) {
                *reported = true;
                w->close();
              }});
  gf::cmd::host::KeysImport::Args args;
  args.data = UI::MakeHostBlob(GFBuffer(data));
  gf::cmd::EncodeState state;
  const auto map = gf::cmd::EncodeMap(args, state);
  const auto ticket = UI::CommandRegistry::Instance().Invoke(
      QString::fromUtf8(gf::cmd::host::KeysImport::kMeta.id), map, state.blobs,
      UI::CommandCaller{}, {}, [](const gf::cmd::RawResult&) {});
  return ctx.Check(ticket.status == GF_CMD_OK, u"import-command-accepted"_s,
                   QString::number(ticket.status)) &&
         ctx.WaitUntil(
             {}, [reported]() { return *reported; }, {}, u"import-reported"_s);
}

auto WaitKeyListed(BattleContext& ctx, QTableView* table, const QString& email,
                   bool listed, const QString& label) -> bool {
  const auto done = ctx.WaitUntil(
      {}, [&]() { return (RowOf(table, email) >= 0) == listed; },
      ModelHooks(table->model()), label,
      [&]() { return u"rows=%1"_s.arg(table->model()->rowCount()); });
  return ctx.Check(done, label, listed ? email : u"gone: "_s + email);
}

}  // namespace GpgFrontend::Screenshot
