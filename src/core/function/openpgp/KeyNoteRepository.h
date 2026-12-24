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

#include <mutex>

#include "core/function/CacheManager.h"
#include "core/function/basic/GpgFunctionObject.h"
#include "core/function/openpgp/OpenPGPContext.h"
#include "core/struct/cache_object/KeyNotesCO.h"

namespace GpgFrontend {

/// The longest note kept, in UTF-16 units: a short text. Every search reads
/// all notes and every save writes them all, so with many keys their size is
/// what makes both slow.
constexpr int kMaxKeyNoteLength = 1000;

/// The longest nickname kept, in UTF-16 units: a name, on one line of a list.
constexpr int kMaxKeyNicknameLength = 64;

/**
 * @brief The user's own notes on, and nicknames for, the keys of one key
 * database.
 *
 * Both are plain text kept beside a key, never in it: no export of the key
 * carries them. Notes are kept by fingerprint, scoped per key database, and
 * persisted through the durable cache under the key "knotes:<key_db_id>".
 *
 * Safe to use from any thread: notes are written on the GUI thread, while a
 * deleted key's goes with it on the runner that deletes the key.
 */
class GF_CORE_EXPORT KeyNoteRepository
    : public SingletonFunctionObject<KeyNoteRepository> {
 public:
  /// Belongs to one key database's context: released with its channel once
  /// that channel is retired and nothing holds it any more.
  static constexpr bool kEngineScoped = true;

  /**
   * @brief Construct the repository for the given singleton channel.
   *
   * @param channel singleton channel identifier
   */
  explicit KeyNoteRepository(
      int channel = SingletonFunctionObject::GetDefaultChannel());

  /**
   * @brief The note on a key.
   *
   * @param fingerprint the key's fingerprint, in either case
   * @return the text, or empty when there is none
   */
  auto NoteOf(const QString& fingerprint) -> QString;

  /**
   * @brief Write the note on a key; a blank one removes it.
   *
   * @param fingerprint the key's fingerprint, in either case
   * @param text the note, cut as Clamp() does
   * @return whether the note is now kept as given. False when the channel has
   * been retired: the text belongs to the one that replaced it.
   */
  auto SetNote(const QString& fingerprint, const QString& text) -> bool;

  /**
   * @brief The user's own name for a key.
   *
   * @param fingerprint the key's fingerprint, in either case
   * @return the nickname, or empty when there is none
   */
  auto NicknameOf(const QString& fingerprint) -> QString;

  /**
   * @brief Write the nickname of a key; a blank one removes it. The note on
   * the key stays as it is, as SetNote() leaves the nickname.
   *
   * @param fingerprint the key's fingerprint, in either case
   * @param nickname the name, kept as CleanNickname() gives it
   * @return whether the nickname is now kept; false on a retired channel, as
   * for SetNote()
   */
  auto SetNickname(const QString& fingerprint, const QString& nickname) -> bool;

  /**
   * @brief Remove the notes on keys that were deleted, and their nicknames,
   * in one write.
   *
   * Works on a retired channel too, unlike SetNote(): the databases may be
   * reloaded while the keys are being deleted, and their notes are then on the
   * channel that replaced this one.
   *
   * @param fingerprints the deleted keys' fingerprints
   */
  void RemoveNotes(const QStringList& fingerprints);

  /**
   * @brief Reload the notes from persistent storage.
   *
   * @return true if the notes were reloaded
   */
  auto FlushCache() -> bool;

  /**
   * @brief @p text cut to kMaxKeyNoteLength, never through a character.
   */
  static auto Clamp(const QString& text) -> QString;

  /**
   * @brief @p nickname as it is kept: one line, no space around it, at most
   * kMaxKeyNicknameLength, and none of the characters that are not seen but
   * change how the text around them reads (controls, direction overrides).
   */
  static auto CleanNickname(const QString& nickname) -> QString;

 private:
  // OpenPGP context, used to resolve the active key database.
  OpenPGPContext& ctx_ =
      OpenPGPContext::GetInstance(SingletonFunctionObject::GetChannel());
  // The process-wide one, not one per channel; see KeyCategoryRepository.
  CacheManager& cm_ = CacheManager::GetInstance();

  std::mutex mutex_;  ///< guards notes_ and its writes
  QMap<QString, KeyNotesCO::Entry> notes_;  ///< by upper-case fingerprint

  /// Set one field of the entry of @p fingerprint, and store what changed.
  auto set_field(const QString& fingerprint, QString KeyNotesCO::Entry::* field,
                 const QString& value) -> bool;

  /// Write notes_ to persistent storage. The caller holds mutex_.
  void save();
};

}  // namespace GpgFrontend
