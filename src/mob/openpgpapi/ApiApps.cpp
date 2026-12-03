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

#include "openpgpapi/ApiApps.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include "core/function/SettingCatalog.h"

namespace GpgFrontend::Mobile {

namespace {

constexpr auto kPackage = "package";
constexpr auto kCert = "cert";
constexpr auto kLabel = "label";
constexpr auto kAllowed = "allowed";

void WriteApiApps(QSettings& settings, const QList<ApiApp>& apps) {
  QJsonArray array;
  for (const auto& app : apps) {
    array.append(QJsonObject{
        {kPackage, app.package},
        {kCert, app.cert},
        {kLabel, app.label},
        {kAllowed, app.allowed.toUTC().toString(Qt::ISODate)},
    });
  }
  settings.setValue(
      SettingItems::kOpenPgpApiApps.key,
      QString::fromUtf8(QJsonDocument(array).toJson(QJsonDocument::Compact)));
}

}  // namespace

auto ReadApiApps(const QSettings& settings) -> QList<ApiApp> {
  const auto stored =
      settings.value(SettingItems::kOpenPgpApiApps.key).toString();
  QList<ApiApp> apps;
  for (const auto& entry : QJsonDocument::fromJson(stored.toUtf8()).array()) {
    const auto object = entry.toObject();
    ApiApp app{
        object.value(kPackage).toString(),
        object.value(kCert).toString().toUpper(),
        object.value(kLabel).toString(),
        QDateTime::fromString(object.value(kAllowed).toString(), Qt::ISODate),
    };
    if (app.package.isEmpty() || app.cert.isEmpty()) continue;
    apps.append(app);
  }
  return apps;
}

auto CheckApiApp(const QSettings& settings, const QString& package,
                 const QString& cert) -> ApiAppStatus {
  if (package.isEmpty() || cert.isEmpty()) return ApiAppStatus::kUNKNOWN;
  for (const auto& app : ReadApiApps(settings)) {
    if (app.package != package) continue;
    return app.cert == cert.toUpper() ? ApiAppStatus::kALLOWED
                                      : ApiAppStatus::kREPLACED;
  }
  return ApiAppStatus::kUNKNOWN;
}

void AllowApiApp(QSettings& settings, const QString& package,
                 const QString& cert, const QString& label,
                 const QDateTime& now) {
  if (package.isEmpty() || cert.isEmpty()) return;
  auto apps = ReadApiApps(settings);
  apps.removeIf(
      [&package](const ApiApp& app) { return app.package == package; });
  apps.append(
      {package, cert.toUpper(), label.isEmpty() ? package : label, now});
  WriteApiApps(settings, apps);
}

void ForgetApiApp(QSettings& settings, const QString& package) {
  auto apps = ReadApiApps(settings);
  if (apps.removeIf([&package](const ApiApp& app) {
        return app.package == package;
      }) > 0) {
    WriteApiApps(settings, apps);
  }
}

}  // namespace GpgFrontend::Mobile
