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
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QInputDialog>
#include <QLineEdit>
#include <QMenu>
#include <QPointer>
#include <QPushButton>
#include <QRegularExpression>
#include <QToolButton>
#include <QWizard>

#include "core/function/GlobalSettingStation.h"
#include "core/model/GFBuffer.h"
#include "core/profile/ProfilePackage.h"
#include "shot/battle/BattleScenario.h"
#include "shot/battle/BattleSteps.h"
#include "shot/scenarios/ScenarioHelpers.h"
#include "ui/function/ProfileController.h"
#include "ui/main_window/MainWindow.h"
#include "ui/widgets/MetaListPanel.h"

/**
 * @file ProfileBattles.cpp
 * @brief What a profile keeps: from one start to the next, where each
 *        scenario has stages, each a process of its own on the same profile;
 *        and in a profile package, exported and imported again.
 */

namespace GpgFrontend::Screenshot {

namespace {

/// On the mock key server and in no database a battle run starts with.
const auto kGraceEmail = u"grace@example.org"_s;
const auto kGraceKeyFile =
    u"../keyserver/3818A814A0DE75F628AF39C9F32819327EBEC29F.asc"_s;

/// Stage 1: import a key.
auto ImportBeforeRestart(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, u"before the restart"_s);
  const auto data = ReadFixture(ctx, kGraceKeyFile);
  if (window == nullptr || data.isEmpty()) return false;
  return ImportKeyData(ctx, data) &&
         WaitKeyListed(ctx, KeyTable(window), kGraceEmail, true,
                       u"imported-key-listed"_s);
}

/// Stage 2: the key is still there, and the demo keys with it.
auto KeyAfterRestart(BattleContext& ctx) -> bool {
  auto* window = OpenBattleWindow(ctx, u"after the restart"_s);
  if (window == nullptr) return false;
  return WaitKeyListed(ctx, KeyTable(window), kGraceEmail, true,
                       u"imported-key-kept"_s) &&
         WaitKeyListed(ctx, KeyTable(window), ctx.Keys().own_email, true,
                       u"demo-key-kept"_s);
}

// --- Profile packages ------------------------------------------------------

/// Peggy's key pair, from scripts/battle/gen_fixtures.sh.
const auto kPeggyEmail = u"peggy@example.org"_s;
const auto kPeggyKeyFile = u"battle/protected-secret.asc"_s;

const auto kPackagePassphrase = u"Correct-Horse-Battery-42"_s;

/// What the export wizard calls the key databases the profile holds.
const auto kKeysRowCaption = u"Keys stored inside this profile"_s;

/// The Ok of @p dialog's button box.
auto OkButton(QWidget* dialog) -> QAbstractButton* {
  for (auto* box : dialog->findChildren<QDialogButtonBox*>()) {
    if (auto* ok = box->button(QDialogButtonBox::Ok); ok != nullptr) return ok;
  }
  return nullptr;
}

/// The push button of @p root whose text, without its mnemonic, is @p text.
auto ButtonNamed(QWidget* root, const QString& text) -> QPushButton* {
  for (auto* button : root->findChildren<QPushButton*>()) {
    if (button->text().remove(u'&') == text) return button;
  }
  return nullptr;
}

/// Every password field @p root shows gets @p secret.
void FillSecret(QWidget* root, const QString& secret) {
  for (auto* edit : root->findChildren<QLineEdit*>()) {
    if (edit->echoMode() == QLineEdit::Password && edit->isVisibleTo(root)) {
      edit->setText(secret);
    }
  }
}

/// The bytes of every file below @p dir.
auto TreeSize(const QString& dir) -> qint64 {
  qint64 total = 0;
  QDirIterator it(dir, QDir::Files | QDir::Hidden | QDir::NoSymLinks,
                  QDirIterator::Subdirectories);
  while (it.hasNext()) total += it.nextFileInfo().size();
  return total;
}

/**
 * @brief Add a key database in Settings > Key Databases on the run's
 *        engine, as a person does, and wait for the main window to offer it.
 *
 * @param outside empty for one inside the profile (Add Key Database); else
 *        a folder for one on this computer, outside the profile
 */
auto AddKeyDatabase(BattleContext& ctx, UI::MainWindow* window,
                    const QString& name, const QString& outside) -> bool {
  auto [settings, page] =
      OpenSettingsPage(ctx, window, "GpgFrontend::UI::KeyDatabasesTab");
  if (settings == nullptr || page == nullptr) return false;

  const auto engine = BattleEngineName(ctx.Engine()).toUpper();
  const auto filled = QSharedPointer<bool>::create(false);
  if (!outside.isEmpty()) {
    ExpectFileDialog(ctx, u"key-database-folder"_s, u"Open Directory"_s,
                     outside);
  }
  ctx.Expect(
      {u"key-database-dialog"_s, u"GpgFrontend::UI::KeyDatabaseEditDialog"_s,
       QRegularExpression(), [=](QWidget* dialog) {
         if (auto* edit =
                 dialog->findChild<QLineEdit*>(u"keyDBNameLineEdit"_s)) {
           edit->setText(name);
         }
         if (auto* combo =
                 dialog->findChild<QComboBox*>(u"keyDBBackendTypeComboBox"_s)) {
           const auto index = combo->findData(engine);
           if (index >= 0) combo->setCurrentIndex(index);
         }
         if (!outside.isEmpty()) {
           if (auto* choose =
                   dialog->findChild<QPushButton*>(u"selectKeyDBButton"_s)) {
             choose->click();
           }
         }
         *filled = true;
         if (auto* ok = OkButton(dialog)) ok->click();
       }});

  auto* add = page->findChild<QPushButton*>(
      outside.isEmpty() ? u"addNewKeyDatabaseButton"_s
                        : u"addExternalKeyDatabaseButton"_s);
  if (!ctx.Check(add != nullptr && add->isEnabled(), u"add-database-offered"_s,
                 name) ||
      !ctx.WaitUntil([&]() { add->click(); }, [filled]() { return *filled; },
                     {}, u"key-database-dialog-answered"_s)) {
    return false;
  }

  // OK applies the list, behind a waiting dialog of its own.
  auto* ok = OkButton(settings);
  const QPointer<QWidget> open_settings(settings);
  if (!ctx.Check(ok != nullptr, u"settings-ok"_s) ||
      !ctx.WaitUntil([&]() { ok->click(); },
                     [&]() {
                       return open_settings == nullptr ||
                              !open_settings->isVisible();
                     },
                     {}, u"settings-applied"_s)) {
    return false;
  }

  // Offered in the main window's database menu once the runtime is rebuilt.
  auto* button = window->findChild<QToolButton*>(u"switchContextButton"_s);
  const auto entry = [&]() -> QAction* {
    for (auto* action : button != nullptr && button->menu() != nullptr
                            ? button->menu()->actions()
                            : QList<QAction*>{}) {
      if (action->text().contains(name)) return action;
    }
    return nullptr;
  };
  if (!ctx.WaitUntil(
          {}, [&]() { return entry() != nullptr; }, {},
          u"key-database-offered"_s)) {
    return false;
  }
  auto* action = entry();
  if (!ctx.WaitUntil([&]() { action->trigger(); },
                     [&]() { return button->text().contains(name); }, {},
                     u"key-database-switched"_s)) {
    return false;
  }
  ctx.Step(u"key-database-added:"_s + name);
  return true;
}

/// Peggy's protected key pair, imported into the database the main window
/// shows.
auto ImportPeggy(BattleContext& ctx, UI::MainWindow* window) -> bool {
  const auto data = ReadFixture(ctx, kPeggyKeyFile);
  return !data.isEmpty() && ImportKeyData(ctx, data) &&
         WaitKeyListed(ctx, KeyTable(window), kPeggyEmail, true,
                       u"protected-key-listed"_s);
}

/// Open Export Profile on the main window.
auto OpenProfileExport(BattleContext& ctx, UI::MainWindow* window) -> QWizard* {
  auto* action = window->findChild<QAction*>(u"export_profile"_s);
  if (!ctx.Check(action != nullptr && action->isEnabled(),
                 u"export-profile-offered"_s)) {
    return nullptr;
  }
  auto* wizard = qobject_cast<QWizard*>(WaitForTopLevel(
      ctx, [&]() { action->trigger(); }, "GpgFrontend::UI::ProfileExportDialog",
      u"profile-export-shown"_s));
  ctx.Check(wizard != nullptr, u"profile-export-is-a-wizard"_s);
  return wizard;
}

/// What the export wizard's first page says the profile's own key
/// databases hold, in bytes; -1 when it does not say.
auto KeysRowBytes(QWizard* wizard) -> qint64 {
  for (auto* panel :
       wizard->currentPage()->findChildren<UI::MetaListPanel*>()) {
    for (const auto& row : panel->Rows()) {
      if (row.caption == kKeysRowCaption) return row.bytes;
    }
  }
  return -1;
}

/// The keys row of a profile export, read and the wizard closed again.
auto MeasureProfileKeys(BattleContext& ctx, UI::MainWindow* window)
    -> std::optional<qint64> {
  auto* wizard = OpenProfileExport(ctx, window);
  if (wizard == nullptr) return std::nullopt;
  const auto bytes = KeysRowBytes(wizard);
  const QPointer<QWizard> guard(wizard);
  wizard->reject();
  if (!ctx.Check(bytes >= 0, u"keys-row-shown"_s) ||
      !ctx.WaitUntil(
          {}, [&]() { return guard == nullptr || !guard->isVisible(); }, {},
          u"profile-export-closed"_s)) {
    return std::nullopt;
  }
  ctx.Step(u"keys-row=%1"_s.arg(bytes));
  return bytes;
}

/**
 * @brief Export the profile to @p path through every page of the wizard and
 *        its Finish button.
 */
auto ExportProfile(BattleContext& ctx, UI::MainWindow* window,
                   const QString& path) -> bool {
  auto* wizard = OpenProfileExport(ctx, window);
  if (wizard == nullptr || !AdvanceWizard(ctx, wizard, 1)) return false;

  FillSecret(wizard->currentPage(), kPackagePassphrase);
  auto* next = wizard->button(QWizard::NextButton);
  if (!ctx.WaitUntil(
          {}, [&]() { return next->isEnabled(); }, {},
          u"passphrase-accepted"_s) ||
      !AdvanceWizard(ctx, wizard, 1)) {
    return false;
  }

  ExpectFileDialog(ctx, u"profile-destination"_s, u"Export Profile"_s, path);
  auto* browse = ButtonNamed(wizard->currentPage(), u"Browse..."_s);
  auto* finish = wizard->button(QWizard::FinishButton);
  if (!ctx.Check(browse != nullptr, u"destination-browse"_s) ||
      !ctx.WaitUntil([&]() { browse->click(); },
                     [&]() { return finish->isEnabled(); }, {},
                     u"destination-chosen"_s)) {
    return false;
  }

  const auto exported = QSharedPointer<bool>::create(false);
  ctx.Expect({u"profile-exported"_s, u"GpgFrontend::UI::MetaListDialog"_s,
              QRegularExpression(u"Profile Exported"_s),
              [exported](QWidget* w) {
                *exported = true;
                if (auto* done = ButtonNamed(w, u"Done"_s)) done->click();
              }});
  return ctx.WaitUntil([&]() { finish->click(); },
                       [exported]() { return *exported; }, {},
                       u"profile-export-announced"_s) &&
         ctx.Check(QFileInfo(path).size() > 0, u"profile-package-written"_s,
                   path);
}

/// The key databases @p path says it carries.
auto PackedDatabases(BattleContext& ctx, const QString& path)
    -> std::optional<QList<ProfilePackageKeyDatabaseEntry>> {
  const auto read =
      PeekProfilePackageManifest(path, GFBuffer(kPackagePassphrase.toUtf8()));
  if (!ctx.Check(read.Ok(), u"package-manifest-read"_s, read.detail)) {
    return std::nullopt;
  }
  QStringList names;
  for (const auto& db : read.manifest.key_databases) {
    names << u"%1%2"_s.arg(db.name, db.external ? u" (external)"_s : QString());
  }
  ctx.Step(u"packed:"_s + names.join(u", "_s));
  return read.manifest.key_databases;
}

/**
 * @brief Import the profile package at @p path as a new profile called
 *        @p name, without opening it.
 *
 * @return the new profile's folder, or empty after recording the failure
 */
auto ImportProfileAs(BattleContext& ctx, UI::MainWindow* window,
                     const QString& path, const QString& name) -> QString {
  auto* action = window->findChild<QAction*>(u"import_profile"_s);
  if (!ctx.Check(action != nullptr && action->isEnabled(),
                 u"import-profile-offered"_s)) {
    return {};
  }
  ExpectFileDialog(ctx, u"profile-file"_s, u"Import Profile File"_s, path);
  ctx.Expect({u"profile-passphrase"_s, u"GpgFrontend::UI::AppKeyPinDialog"_s,
              QRegularExpression(), [](QWidget* dialog) {
                FillSecret(dialog, kPackagePassphrase);
                if (auto* ok = OkButton(dialog)) ok->click();
              }});
  ctx.Expect({u"profile-name"_s, u"QInputDialog"_s,
              QRegularExpression(u"Name This Profile"_s), [name](QWidget* w) {
                if (auto* input = qobject_cast<QInputDialog*>(w)) {
                  input->setTextValue(name);
                  input->accept();
                }
              }});
  const auto imported = QSharedPointer<bool>::create(false);
  // "Open" starts another process; the package is checked from here.
  ctx.Expect({u"profile-imported"_s, u"GpgFrontend::UI::MetaListDialog"_s,
              QRegularExpression(u"Profile Imported"_s),
              [imported](QWidget* w) {
                *imported = true;
                if (auto* later = ButtonNamed(w, u"Not Now"_s)) later->click();
              }});
  if (!ctx.WaitUntil([&]() { action->trigger(); },
                     [imported]() { return *imported; }, {},
                     u"profile-import-announced"_s)) {
    return {};
  }
  for (const auto& entry : UI::LoadProfiles().profiles) {
    if (entry.name == name) return entry.root;
  }
  ctx.Check(false, u"imported-profile-listed"_s, name);
  return {};
}

/**
 * @brief Keys in a key database inside the profile travel with it: export
 *        the profile, import the package as a new profile, and the database
 *        arrives with them.
 */
auto CarriesManagedDatabase(BattleContext& ctx) -> bool {
  const auto dir = BattleFilesDir(ctx);
  auto* window = OpenBattleWindow(ctx, QString());
  if (window == nullptr || dir.isEmpty()) return false;
  const auto engine = BattleEngineName(ctx.Engine());

  if (!AddKeyDatabase(ctx, window, u"Travel"_s, {})) return false;
  const auto before = MeasureProfileKeys(ctx, window);
  if (!before || !ImportPeggy(ctx, window)) return false;
  const auto after = MeasureProfileKeys(ctx, window);
  if (!after || !ctx.Check(*after > *before, u"keys-row-grew"_s,
                           u"%1 -> %2"_s.arg(*before).arg(*after))) {
    return false;
  }

  const auto package = QDir(dir).filePath(u"travel-%1.gfp"_s.arg(engine));
  if (!ExportProfile(ctx, window, package)) return false;
  const auto packed = PackedDatabases(ctx, package);
  if (!packed) return false;
  const auto travel =
      std::find_if(packed->begin(), packed->end(),
                   [](const auto& db) { return db.name == u"Travel"_s; });
  if (!ctx.Check(travel != packed->end() && !travel->external &&
                     travel->backend_type == engine,
                 u"database-packed"_s,
                 travel != packed->end()
                     ? u"%1 %2"_s.arg(travel->stored_path, travel->backend_type)
                     : u"missing"_s)) {
    return false;
  }

  const auto root =
      ImportProfileAs(ctx, window, package, u"Travel %1"_s.arg(engine));
  if (root.isEmpty()) return false;
  const auto source = QDir(GlobalSettingStation::GetInstance().GetAppDataPath())
                          .filePath(u"dbs/Travel"_s);
  const auto arrived = QDir(root).filePath(u"dbs/Travel"_s);
  const auto source_size = TreeSize(source);
  const auto arrived_size = TreeSize(arrived);
  // The keyring travels, not the agent's sockets and locks beside it.
  return ctx.Check(
      QFileInfo(arrived).isDir() && arrived_size > 0 &&
          arrived_size * 2 >= source_size,
      u"database-arrived"_s,
      u"%1: %2 of %3 bytes"_s.arg(arrived).arg(arrived_size).arg(source_size));
}

/**
 * @brief Keys kept outside the profile stay on this computer: a key
 *        database there changes nothing the package carries.
 */
auto LeavesExternalDatabase(BattleContext& ctx) -> bool {
  const auto dir = BattleFilesDir(ctx);
  auto* window = OpenBattleWindow(ctx, QString());
  if (window == nullptr || dir.isEmpty()) return false;
  const auto outside = QDir(dir).filePath(u"outside"_s);
  if (!ctx.Check(QDir().mkpath(outside), u"outside-folder"_s, outside)) {
    return false;
  }

  const auto before = MeasureProfileKeys(ctx, window);
  if (!before || !AddKeyDatabase(ctx, window, u"Outside"_s, outside) ||
      !ImportPeggy(ctx, window)) {
    return false;
  }
  if (!ctx.Check(TreeSize(outside) > 0, u"keys-written-outside"_s, outside)) {
    return false;
  }
  const auto after = MeasureProfileKeys(ctx, window);
  if (!after || !ctx.Check(*after == *before, u"keys-row-unchanged"_s,
                           u"%1 -> %2"_s.arg(*before).arg(*after))) {
    return false;
  }

  const auto package = QDir(dir).filePath(u"outside.gfp"_s);
  if (!ExportProfile(ctx, window, package)) return false;
  const auto packed = PackedDatabases(ctx, package);
  if (!packed) return false;
  const auto carried = std::any_of(
      packed->begin(), packed->end(),
      [](const auto& db) { return db.name == u"Outside"_s && !db.external; });
  return ctx.Check(!carried, u"outside-not-carried"_s);
}

}  // namespace

void RegisterProfileBattles(QList<BattleScenario>& scenarios) {
  BattleScenario keeps_key{u"profile-restart-keeps-key"_s,
                           {u"smoke"_s},
                           {BattleEngine::kGNUPG, BattleEngine::kRPGP},
                           BattleBaseWindows(),
                           ImportBeforeRestart};
  keeps_key.next_stages = {KeyAfterRestart};
  scenarios.append(keeps_key);

  auto package_windows = BattleBaseWindows();
  package_windows << u"GpgFrontend::UI::SettingsDialog"_s
                  << u"GpgFrontend::UI::ProfileExportDialog"_s;
  scenarios.append({u"profile-package-carries-managed-db"_s,
                    {u"full"_s},
                    {BattleEngine::kGNUPG, BattleEngine::kRPGP},
                    package_windows,
                    CarriesManagedDatabase});
  scenarios.append({u"profile-package-leaves-external-db"_s,
                    {u"full"_s},
                    {BattleEngine::kGNUPG, BattleEngine::kRPGP},
                    package_windows,
                    LeavesExternalDatabase});
}

}  // namespace GpgFrontend::Screenshot
