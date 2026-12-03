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

#include <QtQml/qqmlregistration.h>

#include <QObject>
#include <QVariantList>

namespace GpgFrontend::Mobile {

/**
 * @brief Other applications' use of the keys through the OpenPGP API
 * (openpgpapi/): whether it is allowed at all, and which applications the
 * person allowed, each to be taken back.
 *
 * Every instance reads the same settings and hears of what another changed,
 * and of an application allowed meanwhile (NotifyChanged()).
 */
class OtherAppsController : public QObject {
  Q_OBJECT
  QML_ELEMENT

  /// Other applications may ask at all (SettingItems::kOpenPgpApi).
  Q_PROPERTY(bool enabled READ Enabled WRITE SetEnabled NOTIFY SignalChanged)
  /// [{package, label, allowed}], in the order they were allowed; allowed is
  /// the day, as the person reads dates.
  Q_PROPERTY(QVariantList apps READ Apps NOTIFY SignalChanged)

 public:
  explicit OtherAppsController(QObject* parent = nullptr);

  [[nodiscard]] auto Enabled() const -> bool;
  void SetEnabled(bool enabled);
  [[nodiscard]] auto Apps() const -> QVariantList;

  /// Take the application @p package's permission away: its next call asks
  /// the person again.
  Q_INVOKABLE void remove(const QString& package);

  /// Tell every controller the allowed applications may have changed.
  static void NotifyChanged();

 signals:
  void SignalChanged();
};

}  // namespace GpgFrontend::Mobile
