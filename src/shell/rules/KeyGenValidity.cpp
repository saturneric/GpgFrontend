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

#include "shell/rules/KeyGenValidity.h"

#include <algorithm>
#include <cstdlib>

namespace GpgFrontend {

auto KeyGenValidityPresets() -> QStringList {
  return {u"3m"_s, u"6m"_s, u"1y"_s, u"2y"_s, u"5y"_s, u"10y"_s, u"forever"_s};
}

auto IsNeverExpiringValidity(const QString& validity) -> bool {
  return validity == u"forever"_s || validity == u"none"_s;
}

auto ParseKeyGenValidity(const QString& validity, const QDateTime& now)
    -> QDateTime {
  if (IsNeverExpiringValidity(validity)) return now.addYears(100);
  if (validity.size() >= 2) {
    bool ok = false;
    const auto n = validity.left(validity.size() - 1).toLongLong(&ok);
    if (ok && n > 0) {
      switch (validity.back().unicode()) {
        case 'y':
          return now.addYears(static_cast<int>(n));
        case 'm':
          return now.addMonths(static_cast<int>(n));
        case 'd':
          return now.addDays(n);
        case 't':
          return now.addSecs(n);
        default:
          break;
      }
    }
  }
  return now.addYears(2);
}

auto KeyGenValidityFor(bool non_expired, const QDateTime& expire,
                       const QDateTime& now) -> QString {
  if (non_expired) return u"forever"_s;

  constexpr qint64 kDay = 24LL * 3600;
  for (const auto& preset : KeyGenValidityPresets()) {
    if (IsNeverExpiringValidity(preset)) continue;
    if (std::abs(ParseKeyGenValidity(preset, now).secsTo(expire)) < kDay) {
      return preset;
    }
  }

  const auto days = std::max<qint64>(1, (now.secsTo(expire) + kDay / 2) / kDay);
  return u"%1d"_s.arg(days);
}

auto KeyGenValidityDisplayName(const QString& validity) -> QString {
  if (IsNeverExpiringValidity(validity)) return QObject::tr("Never");

  // Spelled out rather than "%n year(s)": a plural form only reads right
  // through a translation, and the source language has none loaded.
  bool ok = false;
  const auto n = validity.left(validity.size() - 1).toInt(&ok);
  if (!ok || n <= 0) return validity;

  switch (validity.back().unicode()) {
    case 'y':
      return n == 1 ? QObject::tr("1 year") : QObject::tr("%1 years").arg(n);
    case 'm':
      return n == 1 ? QObject::tr("1 month") : QObject::tr("%1 months").arg(n);
    case 'd':
      return n == 1 ? QObject::tr("1 day") : QObject::tr("%1 days").arg(n);
    case 't': {
      const int days = n < 24 * 3600 ? 1 : n / (24 * 3600);
      return days == 1 ? QObject::tr("1 day")
                       : QObject::tr("%1 days").arg(days);
    }
    default:
      return validity;
  }
}

}  // namespace GpgFrontend
