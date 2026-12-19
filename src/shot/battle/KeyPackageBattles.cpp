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
#include <QCheckBox>
#include <QDir>
#include <QFileInfo>
#include <QLineEdit>
#include <QMenu>
#include <QPointer>
#include <QPushButton>
#include <QRadioButton>
#include <QRegularExpression>
#include <QToolButton>
#include <QWizard>

#include "shell/rules/KeyPackageImportRules.h"
#include "shot/battle/BattleScenario.h"
#include "shot/battle/BattleSteps.h"
#include "shot/scenarios/ScenarioHelpers.h"
#include "ui/main_window/MainWindow.h"

/**
 * @file KeyPackageBattles.cpp
 * @brief Keys moved in a key package: exported through the wizard's own
 *        Finish button, then imported back.
 */

namespace GpgFrontend::Screenshot {

namespace {

/// Peggy's key pair, from scripts/battle/gen_fixtures.sh: her secret parts
/// are protected with a passphrase, as most people's are.
const auto kPeggyEmail = u"peggy@example.org"_s;
const auto kPeggyPassphrase = u"battle-secret"_s;
const auto kPeggyKeyFile = u"battle/protected-secret.asc"_s;

const auto kPackagePin = u"Correct-Horse-42"_s;
const auto kWrongPin = u"Wrong-Horse-17"_s;

constexpr auto kExportClass = "GpgFrontend::UI::ExportKeyPackageDialog";
constexpr auto kImportClass = "GpgFrontend::UI::ImportKeyPackageDialog";

/// The import wizard's Unlock page.
constexpr int kImportUnlockPage =
    static_cast<int>(Shell::KeyPackageImportStep::kUnlock);

/// The files one export wrote.
struct ExportedPackage {
  QString package;
  QString key;
};

/**
 * @brief The entry of @p button_name's menu in Key Management whose text
 *        names a key package.
 */
auto KeyPackageEntry(BattleContext& ctx, QWidget* mgmt,
                     const QString& button_name) -> QAction* {
  auto* button = mgmt->findChild<QToolButton*>(button_name);
  QStringList offered;
  for (auto* action : button != nullptr && button->menu() != nullptr
                          ? button->menu()->actions()
                          : QList<QAction*>{}) {
    if (action->text().contains(u"Key Package"_s)) return action;
    if (!action->isSeparator()) offered.append(action->text());
  }
  ctx.Fail(kEXIT_USAGE, u"key-package-entry-missing"_s,
           button_name + u": "_s + offered.join(u" | "_s));
  return nullptr;
}

/// Every password field the wizard's current page shows gets @p secret.
void FillSecret(QWizard* wizard, const QString& secret) {
  auto* page = wizard->currentPage();
  for (auto* edit : page->findChildren<QLineEdit*>()) {
    if (edit->echoMode() == QLineEdit::Password && edit->isVisibleTo(page)) {
      edit->setText(secret);
    }
  }
}

/// The text of the type column in @p email's row: "pub", or "pub/sec" with
/// the secret key there.
auto KeyTypeOf(QTableView* table, const QString& email) -> QString {
  const auto row = RowOf(table, email);
  auto* model = table->model();
  for (int col = 0; row >= 0 && col < model->columnCount(); ++col) {
    const auto text = model->index(row, col).data().toString();
    if (text == u"pub"_s || text.startsWith(u"pub/sec"_s)) return text;
  }
  return {};
}

/**
 * @brief The main window and Key Management, with Peggy's protected key
 *        pair imported into the engine's database and selected there.
 *
 * @return Key Management's "All" table, or null after recording the failure
 */
auto OpenWithPeggy(BattleContext& ctx) -> QTableView* {
  auto* window = OpenBattleWindow(ctx, QString());
  const auto data = ReadFixture(ctx, kPeggyKeyFile);
  if (window == nullptr || data.isEmpty()) return nullptr;
  if (!ImportKeyData(ctx, data) ||
      !WaitKeyListed(ctx, KeyTable(window), kPeggyEmail, true,
                     u"protected-key-listed"_s)) {
    return nullptr;
  }
  auto* table = OpenKeyMgmtTable(ctx, window, kPeggyEmail);
  if (table == nullptr ||
      !ctx.Check(KeyTypeOf(table, kPeggyEmail).startsWith(u"pub/sec"_s),
                 u"protected-key-has-secret"_s,
                 KeyTypeOf(table, kPeggyEmail)) ||
      !SelectKeyRow(ctx, table, kPeggyEmail.toLatin1().constData())) {
    return nullptr;
  }
  return table;
}

/**
 * @brief Export the selected key with its private key, protected by
 *        kPackagePin, the way a person does: every page, then Finish.
 *
 * @return the files written, or nothing after recording the failure
 */
auto ExportPackage(BattleContext& ctx, QTableView* table, const QString& name)
    -> std::optional<ExportedPackage> {
  auto* entry = KeyPackageEntry(ctx, table->window(), u"exportKeyButton"_s);
  if (entry == nullptr) return std::nullopt;
  auto* dialog = WaitForTopLevel(
      ctx, [&]() { entry->trigger(); }, kExportClass, u"export-wizard-shown"_s);
  auto* wizard = qobject_cast<QWizard*>(dialog);
  if (!ctx.Check(wizard != nullptr, u"export-wizard-is-a-wizard"_s)) {
    return std::nullopt;
  }
  // A name of the run's own: the wizard would make up a random one.
  if (!ctx.Check(dialog->setProperty("packageName", name),
                 u"package-name-set"_s)) {
    return std::nullopt;
  }

  // Keys: the private key goes along.
  auto* include_private = dialog->findChild<QCheckBox*>(u"includePrivateBox"_s);
  if (!ctx.Check(include_private != nullptr && include_private->isEnabled(),
                 u"include-private-offered"_s)) {
    return std::nullopt;
  }
  include_private->setChecked(true);
  if (!AdvanceWizard(ctx, wizard, 1)) return std::nullopt;

  // Purpose: moved to another device with a PIN, the default.
  auto* move = dialog->findChild<QRadioButton*>(u"moveUseRadio"_s);
  if (!ctx.Check(move != nullptr && move->isChecked(), u"move-purpose"_s) ||
      !AdvanceWizard(ctx, wizard, 1)) {
    return std::nullopt;
  }

  // PIN, and its repeat.
  FillSecret(wizard, kPackagePin);
  auto* next = wizard->button(QWizard::NextButton);
  if (!ctx.WaitUntil(
          {}, [&]() { return next != nullptr && next->isEnabled(); }, {},
          u"pin-accepted"_s) ||
      !AdvanceWizard(ctx, wizard, 1)) {
    return std::nullopt;
  }

  // Save: where the wizard suggests, in the run's own home.
  auto* location_edit = dialog->findChild<QLineEdit*>(u"packageLocationEdit"_s);
  const auto location = location_edit != nullptr
                            ? QDir::fromNativeSeparators(location_edit->text())
                            : QString();
  if (!ctx.Check(!location.isEmpty() && QFileInfo(location).isDir(),
                 u"save-location"_s, location)) {
    return std::nullopt;
  }
  const auto folder = QDir(location).filePath(name);
  ExportedPackage files{QDir(folder).filePath(name + u".gfpack"_s),
                        QDir(folder).filePath(name + u".key"_s)};

  // GnuPG's agent asks for the key's own passphrase before it hands the
  // secret key over; rPGP exports it as it is stored.
  if (ctx.Engine() == BattleEngine::kGNUPG) {
    AnswerPassphrases(ctx, u"export-passphrase"_s, {kPeggyPassphrase});
  }

  const auto announced = QSharedPointer<bool>::create(false);
  ctx.Expect({u"export-done"_s, u"GpgFrontend::UI::MetaListDialog"_s,
              QRegularExpression(u"Key Package Exported"_s),
              [announced](QWidget* w) {
                *announced = true;
                for (auto* button : w->findChildren<QPushButton*>()) {
                  if (button->text().remove(u'&') == u"Done"_s) {
                    button->click();
                    return;
                  }
                }
              }});

  // The button a person presses. The export runs behind it, in the page's
  // own validation: calling the export directly would step around exactly
  // what a wizard gets wrong.
  auto* finish = wizard->button(QWizard::FinishButton);
  if (!ctx.Check(
          finish != nullptr && finish->isVisible() && finish->isEnabled(),
          u"finish-enabled"_s)) {
    return std::nullopt;
  }
  // The click returns once the export is over: the files are written behind
  // a waiting dialog of its own. A wizard still open then exported nothing,
  // whatever it shows; 2.2.6 emptied the PIN and stayed (#297).
  const QPointer<QWidget> open_wizard(wizard);
  finish->click();
  if (!ctx.Check(open_wizard == nullptr || !open_wizard->isVisible(),
                 u"finish-closed-the-wizard"_s,
                 open_wizard != nullptr && finish->isEnabled()
                     ? u"Finish still enabled"_s
                     : u"Finish disabled"_s)) {
    return std::nullopt;
  }
  if (!ctx.WaitUntil(
          {}, [announced]() { return *announced; }, {}, u"export-announced"_s,
          [&]() {
            const auto log = ReadPinentryLog();
            return u"pinentry=%1/%2"_s.arg(log.answered).arg(log.asked);
          })) {
    return std::nullopt;
  }
  ctx.Step(u"exported"_s);
  if (ctx.Engine() == BattleEngine::kGNUPG) {
    const auto log = ReadPinentryLog();
    if (!ctx.Check(log.answered >= 1, u"pinentry-gave-the-passphrase"_s,
                   u"%1 answered of %2"_s.arg(log.answered).arg(log.asked))) {
      return std::nullopt;
    }
  }

  for (const auto& path : {files.package, files.key}) {
    if (!ctx.Check(QFileInfo(path).isFile() && QFileInfo(path).size() > 0,
                   u"export-wrote-file"_s, path)) {
      return std::nullopt;
    }
  }
  return files;
}

/// Delete Peggy from @p table, confirming as asked.
auto DeletePeggy(BattleContext& ctx, QTableView* table) -> bool {
  if (!SelectKeyRow(ctx, table, kPeggyEmail.toLatin1().constData())) {
    return false;
  }
  auto* remove =
      table->window()->findChild<QAction*>(u"delete_selected_keys"_s);
  if (!ctx.Check(remove != nullptr && remove->isEnabled(),
                 u"delete-action-enabled"_s)) {
    return false;
  }
  ExpectMessageBox(ctx, u"delete-confirmation"_s, u"[Dd]elete"_s,
                   QMessageBox::Yes);
  remove->trigger();
  return WaitKeyListed(ctx, table, kPeggyEmail, false, u"deleted-key-gone"_s);
}

/**
 * @brief Open the import wizard on @p package and unlock it with @p pin.
 *
 * @return the wizard, on its Unlock page if the PIN did not open the
 *         package and past it if it did; null after recording the failure
 */
auto OpenPackage(BattleContext& ctx, QTableView* table,
                 const ExportedPackage& package, const QString& pin)
    -> QWizard* {
  auto* entry = KeyPackageEntry(ctx, table->window(), u"importKeyButton"_s);
  if (entry == nullptr) return nullptr;
  auto* dialog = WaitForTopLevel(
      ctx, [&]() { entry->trigger(); }, kImportClass, u"import-wizard-shown"_s);
  auto* wizard = qobject_cast<QWizard*>(dialog);
  if (!ctx.Check(wizard != nullptr, u"import-wizard-is-a-wizard"_s)) {
    return nullptr;
  }

  // Files: the package is picked, its key file found beside it.
  ExpectFileDialog(ctx, u"choose-package"_s, u"Choose Key Package"_s,
                   package.package);
  auto* next = wizard->button(QWizard::NextButton);
  if (!ctx.WaitUntil(
          [&]() { QMetaObject::invokeMethod(dialog, "slot_choose_package"); },
          [&]() { return next != nullptr && next->isEnabled(); }, {},
          u"package-chosen"_s) ||
      !AdvanceWizard(ctx, wizard, 1)) {
    return nullptr;
  }

  // Unlock: Continue opens the package, and moves on only if the PIN did.
  FillSecret(wizard, pin);
  const auto unlock = wizard->currentId();
  if (!ctx.WaitUntil(
          {}, [&]() { return next->isEnabled(); }, {}, u"pin-entered"_s)) {
    return nullptr;
  }
  // Opening derives the key from the PIN behind a waiting dialog; the click
  // returns once that is over, whichever way it went. A wrong PIN empties
  // the fields, so the page cannot go on until one is typed again. Clicked
  // before the wait, whose condition already holds before the click.
  auto* cancel = wizard->button(QWizard::CancelButton);
  next->click();
  if (!ctx.WaitUntil(
          {},
          [&]() {
            return wizard->currentId() != unlock ||
                   (cancel != nullptr && cancel->isEnabled());
          },
          {ScenarioContext::On(wizard, &QWizard::currentIdChanged)},
          u"package-opened"_s)) {
    return nullptr;
  }
  return wizard;
}

/**
 * @brief Export Peggy's key pair in a key package, delete it, and import it
 *        back from the package: her secret key returns with it.
 */
auto RoundTrip(BattleContext& ctx) -> bool {
  auto* table = OpenWithPeggy(ctx);
  if (table == nullptr) return false;
  const auto package = ExportPackage(ctx, table, u"BattlePack"_s);
  if (!package || !DeletePeggy(ctx, table)) return false;

  auto* wizard = OpenPackage(ctx, table, *package, kPackagePin);
  if (wizard == nullptr) return false;
  auto* finish = wizard->button(QWizard::FinishButton);
  if (!ctx.Check(finish != nullptr && finish->isVisible(),
                 u"package-opened-to-keys"_s,
                 u"at=%1"_s.arg(wizard->currentId()))) {
    return false;
  }

  // Key Management shows what was imported once its list has caught up.
  ctx.Expect({u"import-report"_s, u"GpgFrontend::UI::KeyImportDetailDialog"_s,
              QRegularExpression(), [](QWidget* w) { w->close(); }});
  if (!ctx.WaitUntil([&]() { finish->click(); },
                     [&]() { return RowOf(table, kPeggyEmail) >= 0; },
                     ModelHooks(table->model()), u"imported-key-listed"_s)) {
    return false;
  }
  const auto returned = ctx.WaitUntil(
      {},
      [&]() { return KeyTypeOf(table, kPeggyEmail).startsWith(u"pub/sec"_s); },
      ModelHooks(table->model()), u"secret-key-returned"_s,
      [&]() { return KeyTypeOf(table, kPeggyEmail); });
  return ctx.Check(returned, u"secret-key-returned"_s,
                   KeyTypeOf(table, kPeggyEmail));
}

/**
 * @brief A wrong PIN is answered on the page it was typed on, and nothing
 *        is imported.
 */
auto WrongPin(BattleContext& ctx) -> bool {
  auto* table = OpenWithPeggy(ctx);
  if (table == nullptr) return false;
  const auto package = ExportPackage(ctx, table, u"WrongPinPack"_s);
  if (!package || !DeletePeggy(ctx, table)) return false;

  auto* wizard = OpenPackage(ctx, table, *package, kWrongPin);
  if (wizard == nullptr) return false;
  const auto at = wizard->currentId();
  if (!ctx.Check(at == kImportUnlockPage, u"wrong-pin-stays-on-unlock"_s,
                 u"at=%1"_s.arg(at))) {
    return false;
  }
  // Answered where it was typed: the PIN is emptied for another try.
  bool emptied = true;
  for (auto* edit : wizard->currentPage()->findChildren<QLineEdit*>()) {
    if (edit->echoMode() == QLineEdit::Password &&
        edit->isVisibleTo(wizard->currentPage()) && !edit->text().isEmpty()) {
      emptied = false;
    }
  }
  if (!ctx.Check(emptied, u"wrong-pin-emptied"_s)) return false;
  wizard->reject();
  return ctx.Check(RowOf(table, kPeggyEmail) < 0, u"nothing-imported"_s);
}

}  // namespace

void RegisterKeyPackageBattles(QList<BattleScenario>& scenarios) {
  auto windows = BattleBaseWindows();
  windows << QString::fromLatin1(kKeyMgmtClass)
          << QString::fromLatin1(kExportClass)
          << QString::fromLatin1(kImportClass);
  scenarios.append({u"key-package-roundtrip"_s,
                    {u"smoke"_s, u"needs:pinentry"_s},
                    {BattleEngine::kGNUPG, BattleEngine::kRPGP},
                    windows,
                    RoundTrip});
  scenarios.append({u"key-package-wrong-pin"_s,
                    {u"full"_s, u"needs:pinentry"_s},
                    {BattleEngine::kGNUPG, BattleEngine::kRPGP},
                    windows,
                    WrongPin});
}

}  // namespace GpgFrontend::Screenshot
