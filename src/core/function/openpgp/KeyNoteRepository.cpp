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

#include "KeyNoteRepository.h"

#include "core/function/openpgp/ChannelHandle.h"
#include "core/function/openpgp/helper/KeyDatabaseScopedCache.h"

namespace GpgFrontend {

namespace {
constexpr auto kCachePrefix = "knotes";

/// @p text cut to @p limit, not between the two halves of one character.
auto CutTo(const QString& text, qsizetype limit) -> QString {
  if (text.size() <= limit) return text;
  return text.left(text.at(limit - 1).isHighSurrogate() ? limit - 1 : limit);
}

/// Whether @p c is unseen but changes how the text around it is laid out:
/// the marks, embeddings, overrides and isolates of the bidirectional
/// algorithm.
auto IsDirectionControl(QChar c) -> bool {
  const auto u = c.unicode();
  return (u >= 0x202a && u <= 0x202e) || (u >= 0x2066 && u <= 0x2069) ||
         u == 0x200e || u == 0x200f || u == 0x061c;
}

/// Whether @p c is drawn as nothing at all: besides what Unicode calls space,
/// the fillers and selectors it has among its letters, symbols and marks.
auto IsBlank(char32_t c) -> bool {
  return QChar::isSpace(c) || QChar::category(c) == QChar::Other_Format ||
         c == 0x034f || c == 0x115f || c == 0x1160 || c == 0x17b4 ||
         c == 0x17b5 || (c >= 0x180b && c <= 0x180f) || c == 0x2800 ||
         c == 0x3164 || (c >= 0xfe00 && c <= 0xfe0f) || c == 0xffa0 ||
         (c >= 0xe0100 && c <= 0xe01ef);
}
}  // namespace

KeyNoteRepository::KeyNoteRepository(int channel)
    : SingletonFunctionObject<KeyNoteRepository>(channel) {
  FlushCache();
}

auto KeyNoteRepository::NoteOf(const QString& fingerprint) -> QString {
  const std::lock_guard<std::mutex> lock(mutex_);
  return notes_.value(fingerprint.toUpper()).text;
}

auto KeyNoteRepository::NicknameOf(const QString& fingerprint) -> QString {
  const std::lock_guard<std::mutex> lock(mutex_);
  return notes_.value(fingerprint.toUpper()).nickname;
}

auto KeyNoteRepository::SetNote(const QString& fingerprint, const QString& text)
    -> bool {
  return set_field(fingerprint, &KeyNotesCO::Entry::text,
                   text.trimmed().isEmpty() ? QString{} : Clamp(text));
}

auto KeyNoteRepository::SetNickname(const QString& fingerprint,
                                    const QString& nickname) -> bool {
  return set_field(fingerprint, &KeyNotesCO::Entry::nickname,
                   CleanNickname(nickname));
}

auto KeyNoteRepository::set_field(const QString& fingerprint,
                                  QString KeyNotesCO::Entry::* field,
                                  const QString& value) -> bool {
  if (fingerprint.isEmpty()) return false;

  // A retired channel's copy was loaded before the Runtime that replaced it,
  // which has its own copy of the same database's notes by now.
  if (IsRetiredChannelHandle(GetChannel())) {
    LOG_W() << "not keeping a note on a retired channel:" << GetChannel();
    return false;
  }

  const auto id = fingerprint.toUpper();

  const std::lock_guard<std::mutex> lock(mutex_);
  auto entry = notes_.value(id);
  if (entry.*field == value) return true;

  entry.*field = value;
  if (entry.IsEmpty()) {
    notes_.remove(id);
  } else {
    notes_.insert(id, entry);
  }

  save();
  return true;
}

void KeyNoteRepository::RemoveNotes(const QStringList& fingerprints) {
  if (fingerprints.isEmpty()) return;

  // Deleting takes a while, and the databases may have been reloaded since it
  // began: the note is on the database's new channel then.
  if (IsRetiredChannelHandle(GetChannel())) {
    const auto id = LookupChannelHandle(GetChannel()).database_id;
    const auto channel = id.isEmpty() ? -1 : ResolveDatabaseHandle(id);
    if (channel >= 0) GetInstance(channel).RemoveNotes(fingerprints);
    return;
  }

  const std::lock_guard<std::mutex> lock(mutex_);
  qsizetype removed = 0;
  for (const auto& fingerprint : fingerprints) {
    removed += notes_.remove(fingerprint.toUpper());
  }
  // Once for all of them.
  if (removed > 0) save();
}

void KeyNoteRepository::save() {
  KeyNotesCO co;
  co.notes = notes_;
  SaveKeyDatabaseScopedCache(cm_, kCachePrefix, ctx_.KeyDBId(),
                             ctx_.KeyDBName(), co.ToJson());
}

auto KeyNoteRepository::FlushCache() -> bool {
  const auto json = LoadKeyDatabaseScopedCache(
      cm_, kCachePrefix, ctx_.KeyDBId(), ctx_.KeyDBName());

  const std::lock_guard<std::mutex> lock(mutex_);
  notes_.clear();
  if (!json) return true;

  // Held to what is kept of typed text: the store may be damaged, or have come
  // with a profile from somebody else, and a nickname stands in questions.
  const auto stored = KeyNotesCO(*json).notes;
  for (auto it = stored.cbegin(); it != stored.cend(); ++it) {
    const KeyNotesCO::Entry entry{
        it->text.trimmed().isEmpty() ? QString{} : Clamp(it->text),
        CleanNickname(it->nickname)};
    if (!entry.IsEmpty()) notes_.insert(it.key().toUpper(), entry);
  }
  return true;
}

auto KeyNoteRepository::Clamp(const QString& text) -> QString {
  return CutTo(text, kMaxKeyNoteLength);
}

auto KeyNoteRepository::CleanNickname(const QString& nickname) -> QString {
  // Line breaks and tabs count as space and become one; the other controls go.
  auto name = nickname.simplified();
  name.removeIf([](QChar c) {
    return c.category() == QChar::Other_Control || IsDirectionControl(c);
  });
  // Again: what was taken out may have had space on both sides.
  name = CutTo(name.simplified(), kMaxKeyNicknameLength).trimmed();
  // A text box with a limit of its own may have cut a character in half.
  if (!name.isEmpty() && name.back().isHighSurrogate()) name.chop(1);

  // Nothing to be seen is no name: the key would lose its own for a blank.
  const auto letters = name.toUcs4();
  return std::all_of(letters.cbegin(), letters.cend(), IsBlank) ? QString{}
                                                                : name;
}

}  // namespace GpgFrontend
