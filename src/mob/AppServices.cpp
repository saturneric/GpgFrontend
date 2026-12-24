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

#include "AppServices.h"

#include <QStandardPaths>

#include "core/function/CoreSignalStation.h"
#include "core/function/GlobalSettingStation.h"
#include "core/function/SettingCatalog.h"
#include "core/function/openpgp/ChannelHandle.h"
#include "core/function/openpgp/PassphraseService.h"
#include "core/function/rpgp/PasswordFetcher.h"
#include "core/profile/ProfileSession.h"
#include "files/FileOperations.h"
#include "model/KeyCategoriesController.h"
#include "model/KeyNotesController.h"
#include "model/KeyPackageImportController.h"
#include "model/OtherAppsController.h"
#include "model/ProfilesController.h"
#include "openpgpapi/ApiApps.h"
#include "openpgpapi/ApiUnlock.h"
#include "plat/common/PlatformClipboard.h"
#include "plat/common/PlatformOpenPgpApi.h"
#include "plat/common/PlatformRestart.h"
#include "plat/common/PlatformShare.h"

namespace GpgFrontend::Mobile {

namespace {

/// The name the mail applications' passphrase holds are forgotten under.
const QString kApiPassphraseHolder = QStringLiteral("openpgp-api");

/// Runs before the staging area is made, so this run's own is never taken.
auto CleanStagingRoot() -> QString {
  StagingArea::RemoveOrphans(AppServices::StagingRoot());
  return AppServices::StagingRoot();
}

}  // namespace

auto AppServices::StagingRoot() -> QString {
  return QStandardPaths::writableLocation(QStandardPaths::CacheLocation) +
         QStringLiteral("/staging");
}

auto AppServices::RetentionIndexFile() -> QString {
  return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) +
         QStringLiteral("/share-retention.json");
}

auto AppServices::KeptFilesRoot() -> QString {
  auto workspace = ProfileSession::Loaded()
                       ? ProfileSession::Instance().Accessor().PathOf(
                             ProfileArea::kWorkspace)
                       : QString();
  // A storage that names no folder for it: the application's own.
  if (workspace.isEmpty()) {
    workspace =
        QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) +
        QStringLiteral("/workspace");
  }
  return workspace + QStringLiteral("/files");
}

AppServices::AppServices(QSharedPointer<BootContext> ctx)
    : bridge(nullptr),
      startup(std::move(ctx), &bridge),
      passphrases(nullptr),
      lifecycle(&bridge, &passphrases),
      operations(&passphrases),
      keys(nullptr),
      selection(keys.Keys()),
      staging(CleanStagingRoot()),
      retention(SharedFilesRoot(), RetentionIndexFile(), {},
                [](const QString& path) { RevokeSharedFile(path); }),
      files(&operations, &lifecycle),
      api(api_config()) {
  InteractionBridge::SetInstance(&bridge);
  StartupController::SetInstance(&startup);
  PassphraseBroker::SetInstance(&passphrases);
  AppLifecycle::SetInstance(&lifecycle);
  OperationQueue::SetInstance(&operations);
  KeyListController::SetInstance(&keys);
  WorkSelection::SetInstance(&selection);
  // The database of the keys the list shows, not the one just switched to
  // and not read yet: a choice is checked against the keys it is of.
  selection.SetDatabaseSource([this]() {
    return keys.Loaded()
               ? keys.LoadedDatabase()
               : LookupChannelHandle(UsableDefaultChannelHandle()).database_id;
  });
  SetFileStores(&staging, &retention);
  FileWorkspace::SetInstance(&files);
  // Forgetting the passphrases forgets what a mail application's call
  // unlocked too.
  SetPassphraseHolder(kApiPassphraseHolder,
                      [this]() { api.Passphrases().Clear(); });

  // The core has just read every key database as it started: what it holds
  // is shown as it is, not read a second time.
  QObject::connect(&startup, &StartupController::SignalReady, &keys,
                   &KeyListController::ShowLoaded);
  // The profile is open: the files it kept from the last run are listed
  // again, and new ones are kept with them.
  QObject::connect(&startup, &StartupController::SignalReady, &files,
                   [this]() { files.OpenKept(KeptFilesRoot()); });
  // The first listing of a profile's keys; later ones the selection hears
  // from the list itself.
  QObject::connect(
      &keys, &KeyListController::SignalRefreshed, &selection,
      [this]() { selection.SetKeysReady(); }, Qt::SingleShotConnection);
  // Every time the list is read again, the quick path is checked against it.
  QObject::connect(&keys, &KeyListController::SignalRefreshed, &selection,
                   [this]() { selection.KeysRefreshed(); });
  // A key gone (deleted, another database's) leaves the categories it was
  // in: their counts are told again.
  QObject::connect(&keys, &KeyListController::SignalRefreshed, &keys, []() {
    KeyCategoriesController::NotifyChanged();
    KeyNotesController::NotifyChanged();
  });

  // Another key database in use (a switch, here or by the core): its keys
  // and its categories, at once. The old channel's table goes as the new one
  // comes in; it is reclaimed soon after.
  QObject::connect(
      CoreSignalStation::GetInstance(),
      &CoreSignalStation::SignalKeyDatabaseRuntimePublished, &keys,
      [this](int, int) {
        keys.refresh();
        KeyCategoriesController::NotifyChanged();
        KeyNotesController::NotifyChanged();
      },
      Qt::QueuedConnection);

  // Opening another profile: the core is shut down, then the application
  // starts again and opens it. Quit either way: the core is gone, and the
  // next start opens the profile chosen.
  ProfilesController::SetRestarter([this]() {
    Shutdown();
    const auto restarted = RestartApplication();
    QMetaObject::invokeMethod(
        QCoreApplication::instance(), []() { QCoreApplication::quit(); },
        Qt::QueuedConnection);
    return restarted;
  });

  // Start and every return are the store's chances to clean up.
  retention.Cleanup(QDateTime::currentDateTimeUtc());
  // Nothing of an earlier run is still writing or reading one.
  ProfilesController::RemoveLeftPackages();
  KeyPackageImportController::RemoveLeftFiles();
  QObject::connect(&lifecycle, &AppLifecycle::SignalResumed, [this]() {
    retention.Cleanup(QDateTime::currentDateTimeUtc());
  });
  // Mail applications are served once the profile is open.
  QObject::connect(&startup, &StartupController::SignalReady, &startup,
                   [this]() { serve_api(); });
  QObject::connect(&lifecycle, &AppLifecycle::SignalSuspended, [this]() {
    in_front_ = false;
    api.Passphrases().DropExpired(QDateTime::currentMSecsSinceEpoch());
  });
  QObject::connect(&lifecycle, &AppLifecycle::SignalResumed, [this]() {
    in_front_ = true;
    api.Passphrases().DropExpired(QDateTime::currentMSecsSinceEpoch());
  });
}

auto AppServices::api_config() -> OpenPgpApiHandler::Config {
  return {
      .channel = []() { return UsableDefaultChannelHandle(); },
      .enabled =
          []() {
            return ProfileSession::Loaded() &&
                   SettingItems::kOpenPgpApi.Read(GetSettings());
          },
      .check_app =
          [](const QString& package, const QString& cert) {
            return CheckApiApp(GetSettings(), package, cert);
          },
      .now_ms = []() { return QDateTime::currentMSecsSinceEpoch(); },
      // Away from the screen, the phone keeps no passphrase in the engine
      // (AppLifecycle): what an application's call unlocked goes with it.
      .after_operation =
          [this]() {
            if (!in_front_) ClearRpgpPasswordCache();
          },
  };
}

void AppServices::serve_api() {
  ServeOpenPgpApi(OpenPgpApiHooks{
      .execute =
          [this](const OpenPgpApiCall& call) { return api.Execute(call); },
      .allow =
          [](const QString& caller, const QString& cert, const QString& label) {
            auto settings = GetSettings();
            AllowApiApp(settings, caller, cert, label,
                        QDateTime::currentDateTimeUtc());
            OtherAppsController::NotifyChanged();
          },
      .unlock =
          [this](const QString& fpr, const QString& caller,
                 const QString& action, std::function<void(bool)> done) {
            OpenPgpApiUnlock::Ask(
                UsableDefaultChannelHandle(), fpr,
                OpenPgpApiUnlock::Purpose(caller, action), api.Passphrases(),
                []() { return QDateTime::currentMSecsSinceEpoch(); },
                std::move(done));
          },
  });
}

AppServices::~AppServices() {
  SetPassphraseHolder(kApiPassphraseHolder, {});
  ProfilesController::SetRestarter({});
  FileWorkspace::SetInstance(nullptr);
  SetFileStores(nullptr, nullptr);
  WorkSelection::SetInstance(nullptr);
  KeyListController::SetInstance(nullptr);
  OperationQueue::SetInstance(nullptr);
  AppLifecycle::SetInstance(nullptr);
  PassphraseBroker::SetInstance(nullptr);
  StartupController::SetInstance(nullptr);
  InteractionBridge::SetInstance(nullptr);
}

auto AppServices::Shutdown(int timeout_ms) -> bool {
  // No call is served from now on; one that comes opens GpgFrontend again.
  // One still running uses this object: if it does not end, the process is
  // abandoned rather than this object destroyed under it.
  const bool calls_ended = ServeOpenPgpApi(std::nullopt);
  api.Passphrases().Clear();
  operations.Close();
  passphrases.Close();
  // Decrypted text copied a moment ago does not outlive the application.
  ExpireSensitiveCopy(true);
  return startup.Shutdown(timeout_ms) && calls_ended;
}

}  // namespace GpgFrontend::Mobile
