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

#pragma once

#include <QDateTime>
#include <QList>
#include <QSettings>
#include <QString>
#include <cstdint>

/**
 * @file ApiApps.h
 * @brief The applications the person allowed to use GpgFrontend through the
 * OpenPGP API (SettingItems::kOpenPgpApiApps), each by its package and the
 * certificate it was signed with when it was allowed.
 */

namespace GpgFrontend::Mobile {

struct ApiApp {
  QString package;
  QString cert;  ///< SHA-256 of its signing certificate, hex
  QString label;
  QDateTime allowed;
};

enum class ApiAppStatus : std::uint8_t {
  kALLOWED,
  kUNKNOWN,   ///< never allowed
  kREPLACED,  ///< allowed, but now signed with another certificate
};

/// Every application allowed, in the order they were allowed.
auto ReadApiApps(const QSettings& settings) -> QList<ApiApp>;

/// Whether @p package, signed with @p cert, may use the API.
auto CheckApiApp(const QSettings& settings, const QString& package,
                 const QString& cert) -> ApiAppStatus;

/// Allow @p package as signed with @p cert, in place of what it was allowed
/// as before.
void AllowApiApp(QSettings& settings, const QString& package,
                 const QString& cert, const QString& label,
                 const QDateTime& now);

/// Take @p package's permission away.
void ForgetApiApp(QSettings& settings, const QString& package);

}  // namespace GpgFrontend::Mobile
