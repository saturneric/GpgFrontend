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
 * @brief On-disk representation of the notes on the keys of one key database.
 *
 * Persisted through the durable cache under the key "knotes:<key_db_id>" by
 * LoadKeyDatabaseScopedCache() and SaveKeyDatabaseScopedCache(), as
 * KeyCategoriesCO is. Each key has an object of its own: the note's text and
 * the nickname, either of which may be missing.
 */
struct KeyNotesCO {
  /// What the user wrote about one key.
  struct Entry {
    QString text;      ///< the note
    QString nickname;  ///< the user's own name for the key

    [[nodiscard]] auto IsEmpty() const -> bool {
      return text.isEmpty() && nickname.isEmpty();
    }

    auto operator==(const Entry& o) const -> bool {
      return text == o.text && nickname == o.nickname;
    }
  };

  QString key_db_name;
  QMap<QString, Entry> notes;  ///< upper-case fingerprint -> entry

  KeyNotesCO() = default;

  explicit KeyNotesCO(const QJsonObject& j) {
    ReadJsonField(j, "key_db_name", key_db_name);

    const auto stored = j["notes"].toObject();
    for (auto it = stored.constBegin(); it != stored.constEnd(); ++it) {
      const auto fields = it.value().toObject();
      Entry entry;
      ReadJsonField(fields, "text", entry.text);
      ReadJsonField(fields, "nickname", entry.nickname);
      if (!entry.IsEmpty()) notes.insert(it.key(), entry);
    }
  }

  [[nodiscard]] auto ToJson() const -> QJsonObject {
    QJsonObject stored;
    for (auto it = notes.constBegin(); it != notes.constEnd(); ++it) {
      QJsonObject fields;
      if (!it->text.isEmpty()) fields["text"] = it->text;
      if (!it->nickname.isEmpty()) fields["nickname"] = it->nickname;
      stored[it.key()] = fields;
    }

    QJsonObject j;
    j["key_db_name"] = key_db_name;
    j["notes"] = stored;
    return j;
  }
};

}  // namespace GpgFrontend
