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

#pragma once

namespace GpgFrontend {

/// Reads of one field of a stored cache object. A field that is missing or of
/// another JSON type leaves @p out as it was.
inline void ReadJsonField(const QJsonObject& j, const QString& key,
                          QString& out) {
  if (const auto v = j[key]; v.isString()) out = v.toString();
}

inline void ReadJsonField(const QJsonObject& j, const QString& key, bool& out) {
  if (const auto v = j[key]; v.isBool()) out = v.toBool();
}

/// A time stored as seconds since the epoch.
inline void ReadJsonField(const QJsonObject& j, const QString& key,
                          QDateTime& out) {
  if (const auto v = j[key]; v.isDouble()) {
    out = QDateTime::fromSecsSinceEpoch(v.toInteger());
  }
}

/// A list of strings; entries that are not strings are skipped.
inline void ReadJsonField(const QJsonObject& j, const QString& key,
                          QStringList& out) {
  if (const auto v = j[key]; v.isArray()) {
    for (const auto& i : v.toArray()) {
      if (i.isString()) out.append(i.toString());
    }
  }
}

}  // namespace GpgFrontend
