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

#include "core/model/GpgAbstractKey.h"
#include "core/typedef/GpgTypedef.h"

namespace GpgFrontend::UI {

/**
 * @brief The user's own note on a key or a key group: one text box, and
 * nothing to press. Above it, for a key, the user's nickname for it; a key
 * group has a name of the user's already.
 *
 * What is typed is kept shortly after the typing stops, and at the latest
 * when the tab is left or the dialog closed.
 */
class GF_UI_EXPORT KeyPairNotesTab : public QWidget {
  Q_OBJECT

 public:
  explicit KeyPairNotesTab(int channel, const GpgAbstractKeyPtr& key,
                           QWidget* parent = nullptr);

  /**
   * @brief Save the note and the nickname now, each if it changed since it was
   * last saved.
   */
  void Save();

 protected:
  void hideEvent(QHideEvent* event) override;

 private slots:
  /**
   * @brief Keep to the limit, and have the text saved in a moment.
   */
  void slot_text_changed();

  /**
   * @brief Show the note and the nickname as they are kept now, but for one
   * that has text of its own to save.
   */
  void slot_notes_changed();

 private:
  /// Whether the key database still has the key or key group.
  [[nodiscard]] auto is_listed() const -> bool;

  /// Put @p note in the box; not a change to save.
  void show_note(const QString& note);

  /// Show the nickname as it is kept, unless one is being typed.
  void show_kept_nickname();

  int current_gpg_context_channel_;
  QString fingerprint_;
  QLineEdit* nickname_edit_ = nullptr;  ///< none for a key group
  QPlainTextEdit* edit_;
  QLabel* limit_label_;  ///< shown only when text had to be cut
  QTimer* save_timer_;
  bool unsaved_ = false;           ///< the note
  bool nickname_unsaved_ = false;  ///< apart from the note
  bool listed_ = false;   ///< in the key database when this was opened
  bool loading_ = false;  ///< the box is being filled, not typed into
};

}  // namespace GpgFrontend::UI
