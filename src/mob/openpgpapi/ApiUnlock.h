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

#include <QCoreApplication>
#include <functional>

#include "openpgpapi/ApiHandler.h"

namespace GpgFrontend::Mobile {

/**
 * @brief Asks the person for a key's passphrase for another application's
 * call (OpenPgpApiInteraction::kUNLOCK), over the API's own activity: from
 * the biometric vault when the key has an entry there, else typed into the
 * platform's dialog. What is given is held for the calls that follow
 * (ApiPassphrases); it is never saved.
 */
class OpenPgpApiUnlock {
  Q_DECLARE_TR_FUNCTIONS(GpgFrontend::Mobile::OpenPgpApiUnlock)

 public:
  /// What @p caller (an application's name) asks a key for with a call of
  /// the action @p action (OpenPgpApiCall::action), in a line.
  static auto Purpose(const QString& caller, const QString& action) -> QString;

  /// Ask for the passphrase of the key @p fpr (as the engine named it) on
  /// @p channel, saying @p purpose; @p done(true) once it is held in
  /// @p held. On the interface thread.
  static void Ask(int channel, const QString& fpr, const QString& purpose,
                  ApiPassphrases& held, const std::function<qint64()>& now,
                  const std::function<void(bool)>& done);
};

}  // namespace GpgFrontend::Mobile
