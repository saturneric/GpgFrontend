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

#include <optional>

#include "core/model/GFBuffer.h"

namespace GpgFrontend {
class GpgPassphraseContext;
}

namespace GpgFrontend::UI {

/**
 * @brief Shows passphrase prompts one after another, never two at once.
 *
 * Operations running at once can each ask for a passphrase. A second modal
 * prompt stacked on the first hid which key each was for and took the first
 * one's input. A request arriving while one is shown waits and is shown once
 * that one closed; one the service closes before then is never shown.
 *
 * Used on one thread, the GUI's.
 */
class GF_UI_EXPORT SerialPromptQueue {
 public:
  /// Shows @p context and returns once it was answered or closed.
  using ShowFn =
      std::function<void(const QSharedPointer<GpgPassphraseContext>&)>;

  explicit SerialPromptQueue(ShowFn show);

  /// Shows @p context now, or after the prompts before it closed.
  void Request(const QSharedPointer<GpgPassphraseContext>& context);

  /// Forgets @p context if it is still waiting: the service closed it.
  void Drop(const QSharedPointer<GpgPassphraseContext>& context);

  /// How many requests wait behind the one shown.
  [[nodiscard]] auto Waiting() const -> qsizetype;

 private:
  ShowFn show_;
  QList<QSharedPointer<GpgPassphraseContext>> waiting_;
  bool showing_ = false;
};

/**
 * @brief Subscribe the modal passphrase prompt the engine asks for.
 *
 * Contexted on the application object rather than on any window, because the
 * request can arrive at any point in an operation and must be answered even
 * when the window that started it has gone. Idempotent.
 */
void GF_UI_EXPORT InstallPassphrasePromptHandler();

/**
 * @brief Ask the user for a new symmetric password, with confirmation, before
 * an operation starts.
 *
 * Used when one password should serve several symmetric encryptions, so the
 * engine does not ask for each of them.
 *
 * @param channel the key database the operation runs on
 * @param info what the password is for, shown in the dialog
 * @param parent
 * @return the password, or nothing when the user declined
 */
auto GF_UI_EXPORT PromptNewSymmetricPassphrase(int channel, const QString& info,
                                               QWidget* parent)
    -> std::optional<GFBuffer>;

}  // namespace GpgFrontend::UI
