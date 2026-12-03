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

#include "model/OtherAppsController.h"

#include <QLocale>

#include "core/function/GlobalSettingStation.h"
#include "core/function/SettingCatalog.h"
#include "core/profile/ProfileSession.h"
#include "model/ChangeRelay.h"
#include "openpgpapi/ApiApps.h"

namespace GpgFrontend::Mobile {

namespace {

auto AppsRelay() -> ChangeRelay& {
  static ChangeRelay relay;
  return relay;
}

/// The settings are the open profile's: none before.
auto Ready() -> bool { return ProfileSession::Loaded(); }

}  // namespace

OtherAppsController::OtherAppsController(QObject* parent) : QObject(parent) {
  connect(&AppsRelay(), &ChangeRelay::SignalChanged, this,
          &OtherAppsController::SignalChanged);
  // The dates are written as the language in use writes them.
  connect(&LanguageRelay(), &ChangeRelay::SignalChanged, this,
          &OtherAppsController::SignalChanged);
}

auto OtherAppsController::Enabled() const -> bool {
  if (!Ready()) return SettingItems::kOpenPgpApi.Default();
  return SettingItems::kOpenPgpApi.Read(GetSettings());
}

void OtherAppsController::SetEnabled(bool enabled) {
  if (!Ready() || enabled == Enabled()) return;
  auto settings = GetSettings();
  SettingItems::kOpenPgpApi.Write(settings, enabled);
  NotifyChanged();
}

auto OtherAppsController::Apps() const -> QVariantList {
  QVariantList apps;
  if (!Ready()) return apps;
  const QLocale locale;
  for (const auto& app : ReadApiApps(GetSettings())) {
    apps.append(QVariantMap{
        {QStringLiteral("package"), app.package},
        {QStringLiteral("label"),
         app.label.isEmpty() ? app.package : app.label},
        {QStringLiteral("allowed"),
         app.allowed.isValid()
             ? locale.toString(app.allowed.toLocalTime().date(),
                               QLocale::ShortFormat)
             : QString()},
    });
  }
  return apps;
}

void OtherAppsController::remove(const QString& package) {
  if (!Ready()) return;
  auto settings = GetSettings();
  ForgetApiApp(settings, package);
  NotifyChanged();
}

void OtherAppsController::NotifyChanged() { emit AppsRelay().SignalChanged(); }

}  // namespace GpgFrontend::Mobile
