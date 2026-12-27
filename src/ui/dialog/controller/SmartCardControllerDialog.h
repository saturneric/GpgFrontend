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

#include "shell/rules/SmartCardKeys.h"
#include "ui/dialog/GeneralDialog.h"

class Ui_SmartCardControllerDialog;

namespace GpgFrontend::UI {

/**
 * @brief The smart cards of one key database: what is on them, and what its
 * engine can do with them.
 *
 * rPGP databases reach the card readers themselves, GnuPG ones through
 * GnuPG's card daemon. SmartCardOperation tells them apart, not this window.
 */
class GF_UI_EXPORT SmartCardControllerDialog : public GeneralDialog {
  Q_OBJECT
 public:
  /// @param channel the key database to start with
  explicit SmartCardControllerDialog(int channel, QWidget* parent = nullptr);

  /// Show @p card, and what the key database makes of the keys on it.
  void ShowCard(const GpgOpenPGPCard& card,
                const QList<Shell::CardKeyRow>& keys);

  /// Show that there is no card, or with @p err why it could not be read.
  void ShowNoCard(const GFError& err = {});

 protected:
  void showEvent(QShowEvent* event) override;

 private:
  QSharedPointer<Ui_SmartCardControllerDialog> ui_;
  int channel_;
  bool can_link_ = false;  ///< the engine uses a card once it is linked
  bool can_fill_ = false;  ///< the engine puts keys on cards
  bool has_card_ = false;
  GpgOpenPGPCard card_info_;
  QList<Shell::CardKeyRow> card_keys_;
  /// The cards in the list; none while they are to be read again.
  std::optional<QStringList> serial_numbers_;
  bool reading_ = false;    ///< what a poll or load_card() reads is to come
  quint64 generation_ = 0;  ///< the newest poll or load_card()
  bool busy_ = false;       ///< one of this dialog's card commands is running
  QTimer* timer_ = nullptr;
  QAction* unlink_action_ = nullptr;
  QList<QAction*> fill_actions_;

  /**
   * @brief Apply every translatable string.
   *
   * The strings in the .ui file are Designer-time placeholders only.
   */
  void init_texts();

  /// Build the drop-down menus of the action bar.
  void init_actions();

  void init_connections();

  /// Offer the open key databases, with the one in use chosen.
  void fill_key_databases();

  /// Work on the key database @p channel. The next poll() is for its cards.
  void set_channel(int channel);

  /// Look which cards are there, and read one when that changed.
  void poll();

  /// Show the cards a poll found, and read the chosen one when the list
  /// changed.
  void apply_serial_numbers(const GFError& err,
                            const QStringList& serial_numbers);

  /// Read the chosen card off the GUI thread and show it.
  void load_card();

  /**
   * @brief Run @p work on the GPG runner behind a waiting dialog, with the
   * card poll held off until it is done.
   *
   * @param title the waiting dialog's title
   * @param work the card command, given the channel to run it on
   * @param err set to what the command returned, or why it did not run
   * @return false when this dialog was closed during the wait; nothing of it
   * may be touched then
   */
  auto run_card_command(const QString& title,
                        const std::function<GFError(int channel)>& work,
                        GFError* err) -> bool;

  /// Enable what can be done with the card shown.
  void update_actions();

  void show_notice(const QString& title, const QStringList& paragraphs);

  /// Fill the identity form and the header chips.
  void render_identity();

  /// Fill the retry counters, UIF and status form.
  void render_status();

  /// Fill the on-card key table.
  void render_card_keys();

  /// Fill the extended capability and additional info forms.
  void render_capabilities();

  void modify_key_attribute(const QString& attr);

  void modify_key_pin(CardCode code);

  /// Change the card shown with @p change, say how it went, and read it again.
  void change_card(
      const QString& title, const QString& done,
      const std::function<std::tuple<GFError, QString>(
          SmartCardOperation& cards, const QString& serial)>& change);

  /// Link the card shown to its keys, or undo that.
  void link_card(bool link);

#if GF_ENGINE_GNUPG
  void restart_gpg_agents();

  void fetch_card_keys();

  /// Move a secret (sub)key of the key database onto the current card.
  void move_key_to_card();
#endif
};
}  // namespace GpgFrontend::UI
