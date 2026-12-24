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

#include "model/KeyNotesController.h"

#include "core/function/openpgp/ChannelHandle.h"
#include "core/function/openpgp/KeyNoteRepository.h"
#include "core/profile/ProfileSession.h"
#include "model/ChangeRelay.h"
#include "shell/present/KeyPresentation.h"

namespace GpgFrontend::Mobile {

namespace {

/// Notes live beside the open profile's key database: none before.
auto Ready() -> bool { return ProfileSession::Loaded(); }

}  // namespace

auto KeyNotesRelay() -> ChangeRelay& {
  static ChangeRelay relay;
  return relay;
}

KeyNotesController::KeyNotesController(QObject* parent) : QObject(parent) {
  connect(&KeyNotesRelay(), &ChangeRelay::SignalChanged, this,
          &KeyNotesController::SignalChanged);
}

auto KeyNotesController::MaxLength() -> int { return kMaxKeyNoteLength; }

auto KeyNotesController::MaxNicknameLength() -> int {
  return kMaxKeyNicknameLength;
}

auto KeyNotesController::DatabaseId() -> QString {
  if (!Ready()) return {};
  return LookupChannelHandle(UsableDefaultChannelHandle()).database_id;
}

void KeyNotesController::NotifyChanged() {
  emit KeyNotesRelay().SignalChanged();
}

auto KeyNotesController::noteOf(const QString& fingerprint) const -> QString {
  if (!Ready() || fingerprint.isEmpty()) return {};
  return KeyNoteRepository::GetInstance(UsableDefaultChannelHandle())
      .NoteOf(fingerprint);
}

auto KeyNotesController::setNote(const QString& fingerprint,
                                 const QString& text, const QString& database)
    -> bool {
  if (!Ready()) return false;
  const auto channel = database.isEmpty() ? UsableDefaultChannelHandle()
                                          : ResolveDatabaseHandle(database);
  if (channel < 0 ||
      !KeyNoteRepository::GetInstance(channel).SetNote(fingerprint, text)) {
    return false;
  }
  NotifyChanged();
  return true;
}

auto KeyNotesController::nicknameOf(const QString& fingerprint) const
    -> QString {
  if (!Ready() || fingerprint.isEmpty()) return {};
  return KeyNoteRepository::GetInstance(UsableDefaultChannelHandle())
      .NicknameOf(fingerprint);
}

auto KeyNotesController::setNickname(const QString& fingerprint,
                                     const QString& nickname,
                                     const QString& database) -> bool {
  if (!Ready()) return false;
  const auto channel = database.isEmpty() ? UsableDefaultChannelHandle()
                                          : ResolveDatabaseHandle(database);
  if (channel < 0 || !KeyNoteRepository::GetInstance(channel).SetNickname(
                         fingerprint, nickname)) {
    return false;
  }
  NotifyChanged();
  return true;
}

auto KeyNotesController::textIn(QQuickTextDocument* document) const -> QString {
  if (document == nullptr) return {};
  return Shell::KeyNoteTextOf(*document->textDocument());
}

auto KeyNotesController::cutToLimit(QQuickTextDocument* document,
                                    int insertedEnd, int limit) const -> bool {
  return document != nullptr &&
         Shell::CutKeyNoteToLimit(*document->textDocument(), insertedEnd,
                                  limit);
}

}  // namespace GpgFrontend::Mobile
