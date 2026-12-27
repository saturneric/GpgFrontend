/*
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

namespace GpgFrontend::UI {

/**
 * @brief The smart cards the rPGP engine uses: what is on them, and which of
 * the user's keys they are linked to.
 *
 * Nothing on a card is changed here. SmartCardControllerDialog, which sets
 * cards up, is GnuPG's.
 */
class GF_UI_EXPORT SmartCardKeysDialog : public GeneralDialog {
  Q_OBJECT
 public:
  /// A card, and the keys on it as the key databases know them.
  struct CardView {
    GpgOpenPGPCard card;
    QList<Shell::CardKeyRow> rows;
  };

  explicit SmartCardKeysDialog(QWidget* parent = nullptr);

  /// Show @p cards, or that there is none.
  void ShowCards(const QList<CardView>& cards);

  /// Show why no card could be read.
  void ShowFailure(const GFError& err);

 signals:
  /// The user wants GnuPG to use smart cards.
  void SignalUseGnuPG();

 protected:
  void showEvent(QShowEvent* event) override;

 private:
  /// Read the cards again, without a word when @p quiet.
  void refresh(bool quiet);

  /// Show the card chosen in the list.
  void show_selected();

  void show_notice(const QString& title, const QString& text);

  void fill_table(const QList<Shell::CardKeyRow>& rows);

  void link_selected();

  void unlink_selected();

  /// Run @p change on the card shown, then read it again.
  void change_selected(const QString& title,
                       const std::function<GFError(const GpgOpenPGPCard&,
                                                   const QList<int>&)>& change);

  QList<CardView> cards_;
  bool reading_ = false;
  bool waiting_for_card_ = false;  ///< look again by itself until there is one

  QStackedWidget* pages_ = nullptr;
  QWidget* notice_page_ = nullptr;
  QWidget* card_page_ = nullptr;
  QLabel* notice_title_ = nullptr;
  QLabel* notice_text_ = nullptr;

  QComboBox* card_box_ = nullptr;
  QLabel* holder_label_ = nullptr;
  QLabel* ident_label_ = nullptr;
  QLabel* pin_label_ = nullptr;
  QLabel* url_label_ = nullptr;
  QTableWidget* keys_table_ = nullptr;
  QLabel* hint_label_ = nullptr;

  QPushButton* link_button_ = nullptr;
  QPushButton* refresh_button_ = nullptr;
  QAction* unlink_action_ = nullptr;
  QTimer* timer_ = nullptr;
};

}  // namespace GpgFrontend::UI
