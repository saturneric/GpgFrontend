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

#include "core/function/openpgp/CardPromptService.h"

namespace GpgFrontend::UI {

/**
 * @brief Asks for a smart card, or for a touch of it, while an operation
 * waits. It goes away by itself once the card is there.
 */
class GF_UI_EXPORT SmartCardPromptDialog : public QDialog {
  Q_OBJECT
 public:
  explicit SmartCardPromptDialog(QWidget* parent = nullptr);

  /// Whether @p prompt asks the user to do something. A card at work asks
  /// for nothing: the operation's own waiting dialog says enough.
  static auto Asks(CardPrompt prompt) -> bool;

  /**
   * @brief Say what @p prompt asks for.
   *
   * @param serial the card needed, as it is shown; empty for any card
   */
  void SetPrompt(CardPrompt prompt, const QString& serial);

  /// The user gives up. A card waiting for a touch cannot be told so: its
  /// prompt only goes out of the way.
  void reject() override;

 private:
  CardPrompt prompt_ = CardPrompt::kNONE;
  QLabel* title_label_ = nullptr;
  QLabel* text_label_ = nullptr;
  QPushButton* button_ = nullptr;
};

}  // namespace GpgFrontend::UI
