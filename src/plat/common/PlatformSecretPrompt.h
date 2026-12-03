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

#include <functional>
#include <optional>

#include "core/model/GFBuffer.h"

/**
 * @file PlatformSecretPrompt.h
 * @brief Asking for a passphrase in the platform's own dialog.
 *
 * Only a field of the platform's own takes part in what the platform offers
 * for secrets: its selection toolbar's Paste (which GrapheneOS still allows
 * an application denied the clipboard) and password managers' autofill. The
 * dialog belongs to the platform, the words in it to the caller: everything
 * arrives translated.
 */

namespace GpgFrontend {

/// What the dialog says. Empty strings are left out.
struct SecretPromptSpec {
  QString title;
  QString purpose;  ///< what the passphrase is asked for, under the title
  QString message;
  QString error;  ///< why it is asked again, in the error colour
  QString label;  ///< the field's hint
  QString show;   ///< the check box that shows what was typed
  QString ok;
  QString cancel;
  QString remember;  ///< a check box offered beside the field; empty: none
  /// A new passphrase, typed twice: the second field's hint; empty: one
  /// field. The answer is given only once both are the same, not empty.
  QString repeat;
  QString mismatch;  ///< said while the two differ
  /// The key the passphrase unlocks, shown apart from the message; all
  /// empty: no key.
  QString key_name;
  QString key_email;
  QString key_id;
};

/// The answer: the secret, or none when the person cancelled.
struct SecretPromptAnswer {
  std::optional<GFBuffer> secret;
  bool remember = false;
};

using SecretPromptCallback = std::function<void(SecretPromptAnswer)>;

/// Whether this platform has a dialog of its own for a secret.
auto HasNativeSecretPrompt() -> bool;

/**
 * @brief Show the dialog; @p done is called once, on the interface thread,
 * unless the dialog is dismissed first (DismissSecretPrompt()).
 *
 * One at a time: a dialog still showing is dismissed for the new one.
 */
void ShowSecretPrompt(const SecretPromptSpec& spec, SecretPromptCallback done);

/// Empty the dialog's field, leaving the dialog where it is.
void ClearSecretPrompt();

/// Take the dialog away unanswered; its callback is not called.
void DismissSecretPrompt();

}  // namespace GpgFrontend
