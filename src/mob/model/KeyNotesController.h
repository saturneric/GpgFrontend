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
#include <QQuickTextDocument>

namespace GpgFrontend::Mobile {

/**
 * @brief The user's own notes on the keys and key groups of the default key
 * database, and nicknames for its keys, the same ones the desktop's key details show. A group's id stands
 * where a key's fingerprint does.
 *
 * Every instance reads and writes the same store (KeyNoteRepository), and
 * hears of what another changed.
 */
class KeyNotesController : public QObject {
  Q_OBJECT
  QML_ELEMENT

  /// The longest note kept, as String.length counts.
  Q_PROPERTY(int maxLength READ MaxLength CONSTANT)
  /// The longest nickname kept.
  Q_PROPERTY(int maxNicknameLength READ MaxNicknameLength CONSTANT)
  /// The key database whose notes noteOf() reads: the one in use.
  Q_PROPERTY(QString databaseId READ DatabaseId NOTIFY SignalChanged)

 public:
  explicit KeyNotesController(QObject* parent = nullptr);

  [[nodiscard]] static auto MaxLength() -> int;
  [[nodiscard]] static auto MaxNicknameLength() -> int;
  [[nodiscard]] static auto DatabaseId() -> QString;

  /// Tell every controller the notes may have changed (another key database
  /// is in use, say).
  static void NotifyChanged();

  /// The note on the key @p fingerprint; empty when there is none.
  [[nodiscard]] Q_INVOKABLE QString noteOf(const QString& fingerprint) const;

  /// Write the note on the key @p fingerprint; a blank one removes it. It
  /// goes to the key database @p database, the one in use when empty: what
  /// was typed on one database's key is not the next one's.
  /// @return whether it is kept as given
  Q_INVOKABLE bool setNote(const QString& fingerprint, const QString& text,
                           const QString& database = {});

  /// The user's own name for the key @p fingerprint; empty without one.
  [[nodiscard]] Q_INVOKABLE QString
  nicknameOf(const QString& fingerprint) const;

  /// Write the nickname of the key @p fingerprint, as setNote() does the note;
  /// kept as KeyNoteRepository::CleanNickname() gives it.
  Q_INVOKABLE bool setNickname(const QString& fingerprint,
                               const QString& nickname,
                               const QString& database = {});

  /// A text field's text, every character as typed (Shell::KeyNoteTextOf);
  /// its own text property makes a non-breaking space a common one.
  [[nodiscard]] Q_INVOKABLE QString textIn(QQuickTextDocument* document) const;

  /// Shell::CutKeyNoteToLimit() on a text field.
  Q_INVOKABLE bool cutToLimit(QQuickTextDocument* document, int insertedEnd,
                              int limit) const;

 signals:
  void SignalChanged();
};

}  // namespace GpgFrontend::Mobile
