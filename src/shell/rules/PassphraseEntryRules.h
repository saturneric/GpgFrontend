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

#include "GFShellExport.h"
#include "core/typedef/GFTypedef.h"

namespace GpgFrontend::Shell {

/**
 * @brief What stops a passphrase prompt's answer from being sent.
 */
// NOLINTNEXTLINE(performance-enum-size)
enum class PassphraseEntryProblem {
  kNone,
  kEmpty,     ///< a new passphrase was asked for and none was typed
  kMismatch,  ///< the two entries of a new passphrase differ
};

/**
 * @brief Whether the answer to a passphrase prompt may be sent.
 *
 * Only a new passphrase, typed twice, is checked: an empty answer to an
 * ordinary prompt is the engine's to judge.
 *
 * @param passphrase what was typed
 * @param confirmation what was typed again; ignored unless @p confirm
 * @param confirm the prompt asks for a new passphrase twice
 * @return kNone when it may be sent
 */
auto GF_SHELL_EXPORT CheckPassphraseEntry(const QString& passphrase,
                                          const QString& confirmation,
                                          bool confirm)
    -> PassphraseEntryProblem;

/**
 * @brief The problem in words: a title and a sentence.
 */
struct GF_SHELL_EXPORT PassphraseEntryProblemText {
  QString title;
  QString text;
};

/**
 * @brief The words for @p problem; empty for kNone.
 */
auto GF_SHELL_EXPORT DescribePassphraseEntryProblem(
    PassphraseEntryProblem problem) -> PassphraseEntryProblemText;

/**
 * @brief The line a passphrase prompt adds when the passphrase typed before
 * was wrong, the same on the desktop and the phone.
 */
auto GF_SHELL_EXPORT PassphraseRetryLine() -> QString;

/// The shortest @p code a smart card takes. A shorter one is not worth a try.
constexpr auto CardCodeMinLength(CardCode code) -> int {
  return code == CardCode::kPIN ? 6 : 8;
}

/// What @p code of a smart card is called.
auto GF_SHELL_EXPORT CardCodeName(CardCode code) -> QString;

/**
 * @brief What a prompt for a smart card's PIN says about wrong ones: how many
 * the card still takes, once it has had some.
 *
 * @param tries_left the wrong ones it still takes, or -1 when not known
 * @return the line, or empty while the card has had none
 */
auto GF_SHELL_EXPORT CardPinTriesLine(int tries_left,
                                      CardCode code = CardCode::kPIN)
    -> QString;

/**
 * @brief Why a prompt asks for a passphrase, as far as the prompt itself
 * tells, in a line: a new passphrase for a key, the passphrase of a new key or
 * subkey, or, with no key behind it, a message's own.
 *
 * Empty for an existing key's passphrase: the key is shown instead, and the
 * operation that asks is for the interface to say, which knows it.
 *
 * @param ask_for_new a new passphrase is chosen
 * @param for_key the prompt is for a key that exists already
 * @param info the engine's own words for what it asks (e.g. "Generate Primary
 * Key"), read here and never shown
 * @return the line, or empty
 */
auto GF_SHELL_EXPORT DescribePassphrasePurpose(bool ask_for_new, bool for_key,
                                               const QString& info) -> QString;

/**
 * @brief What making a key without a passphrase means, for a warning shown
 * while the choice is made, on the desktop and the phone alike.
 */
auto GF_SHELL_EXPORT NoPassphraseKeyWarning() -> QString;

/**
 * @brief Score how hard a secret would be to guess, from 0 to 100.
 *
 * Length and character-class variety score, then repeated characters and
 * sequential runs are penalised so that "abcd1234" does not read as strong.
 *
 * Advisory only: every caller shows the result, none of them gate on it.
 *
 * @param text secret to score
 * @return strength between 0 and 100
 */
auto GF_SHELL_EXPORT CalculatePassphraseStrength(const QString& text) -> int;

/**
 * @brief How strong a score reads, in steps for a meter.
 */
// NOLINTNEXTLINE(performance-enum-size)
enum class PassphraseStrengthLevel {
  kVeryWeak,  ///< below 20
  kWeak,      ///< below 40
  kFair,      ///< below 60
  kGood,      ///< below 80
  kStrong,
};

/// The level of a CalculatePassphraseStrength() score.
auto GF_SHELL_EXPORT PassphraseStrengthLevelOf(int strength)
    -> PassphraseStrengthLevel;

/**
 * @brief Human wording for a strength score.
 *
 * @param strength score from CalculatePassphraseStrength()
 * @return translated description, "Very weak" through "Strong"
 */
auto GF_SHELL_EXPORT PassphraseStrengthDescription(int strength) -> QString;

/**
 * @brief Bar colour for a strength score, red through green.
 *
 * @param strength score from CalculatePassphraseStrength()
 * @return the colour as "#rrggbb"
 */
auto GF_SHELL_EXPORT PassphraseStrengthColor(int strength) -> QString;

}  // namespace GpgFrontend::Shell
