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

#include "core/struct/cache_object/CacheObjectJson.h"

namespace GpgFrontend {

/**
 * @brief On-disk representation of a single key category.
 *
 * A key category is a named, user-defined bucket that groups keys within one
 * key database for organisational purposes (e.g. "Team A", "Team B"). Unlike a
 * GPG key group, a category is not an encryption alias and never appears as a
 * row in the key table; it only drives a filtered view. Membership is a plain
 * set of key IDs, so a key may belong to any number of categories.
 */
struct KeyCategoryCO {
  QString id;
  QString name;
  QString color;
  bool builtin = false;
  QDateTime creation_time;
  QStringList key_ids;

  KeyCategoryCO() = default;

  explicit KeyCategoryCO(const QJsonObject& j) {
    ReadJsonField(j, "id", id);
    ReadJsonField(j, "name", name);
    ReadJsonField(j, "color", color);
    ReadJsonField(j, "builtin", builtin);
    ReadJsonField(j, "creation_time", creation_time);
    ReadJsonField(j, "key_ids", key_ids);
  }

  [[nodiscard]] auto ToJson() const -> QJsonObject {
    QJsonObject j;

    j["id"] = id;
    j["name"] = name;
    j["color"] = color;
    j["builtin"] = builtin;
    j["creation_time"] = creation_time.toSecsSinceEpoch();
    j["key_ids"] = QJsonArray::fromStringList(key_ids);
    return j;
  }
};

}  // namespace GpgFrontend
