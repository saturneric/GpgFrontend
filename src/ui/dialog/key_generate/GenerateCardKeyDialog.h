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

#include "ui/dialog/GeneralDialog.h"

class Ui_GenerateCardKeyDialog;

namespace GpgFrontend::UI {

class ExpiryPicker;

class GenerateCardKeyDialog : public GeneralDialog {
  Q_OBJECT

 public:
  /**
   * @brief Construct a new Generate Card Key Dialog object
   *
   * @param parent
   */
  explicit GenerateCardKeyDialog(int channel_, const QString& serial_number,
                                 QWidget* parent);

 private:
  /**
   * @brief
   *
   */
  void slot_generate_card_key();

  /**
   * @brief Say under each field what is wrong with it.
   *
   * @param generating whether Generate was pressed: only then is an empty
   * name or email a mistake
   * @return whether the card can be given this user ID
   */
  auto refresh_identity_problems(bool generating) -> bool;

 private:
  int channel_;
  QString serial_number_;
  QSharedPointer<Ui_GenerateCardKeyDialog> ui_;  ///<
  QLabel* name_problem_{};     ///< what is wrong with the name
  QLabel* email_problem_{};    ///< what is wrong with the email
  QLabel* comment_problem_{};  ///< what is wrong with the comment
  ExpiryPicker* expiry_{};     ///< when the card's keys expire
};
};  // namespace GpgFrontend::UI