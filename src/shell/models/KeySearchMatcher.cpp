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

#include "shell/models/KeySearchMatcher.h"

#include "core/function/openpgp/ChannelHandle.h"
#include "core/function/openpgp/KeyNoteRepository.h"
#include "core/model/GpgKey.h"

namespace GpgFrontend {

auto KeySearchUids(const GpgAbstractKey* key) -> QStringList {
  QStringList uids;
  if (key == nullptr || key->KeyType() != GpgAbstractKeyType::kGPG_KEY) {
    return uids;
  }
  if (const auto* k = dynamic_cast<const GpgKey*>(key); k != nullptr) {
    for (const auto& uid : k->UIDs()) uids << uid.GetUID();
  }
  return uids;
}

auto KeySearchNotes(int channel, const GpgAbstractKey* key) -> QStringList {
  // A subkey's note is its key's.
  if (key == nullptr || IsRetiredChannelHandle(channel) ||
      (key->KeyType() != GpgAbstractKeyType::kGPG_KEY &&
       key->KeyType() != GpgAbstractKeyType::kGPG_KEYGROUP)) {
    return {};
  }
  const auto note =
      KeyNoteRepository::GetInstance(channel).NoteOf(key->Fingerprint());
  return note.isEmpty() ? QStringList{} : QStringList{note};
}

auto KeySearchNormalize(const QString& text) -> QString {
  QString out;
  out.reserve(text.size());

  for (const auto c : text) {
    if (c == ' ' || c == ':' || c == '-' || c == '\t') continue;
    out.append(c.toLower());
  }
  return out;
}

auto KeySearchMatches(const QStringList& fields, const QString& fingerprint,
                      const QString& keyword) -> bool {
  if (keyword.isEmpty()) return true;

  const auto matches_field = [&keyword](const QString& field) {
    return field.contains(keyword, Qt::CaseInsensitive);
  };
  if (std::any_of(fields.cbegin(), fields.cend(), matches_field)) return true;

  // The fingerprint is in no column, so without this the search box would
  // silently never find one — which is exactly what its placeholder promises.
  // Both sides are normalised so the grouping the user pasted does not matter.
  if (fingerprint.isEmpty()) return false;

  const auto needle = KeySearchNormalize(keyword);
  if (needle.isEmpty()) return false;

  return KeySearchNormalize(fingerprint).contains(needle);
}

}  // namespace GpgFrontend
