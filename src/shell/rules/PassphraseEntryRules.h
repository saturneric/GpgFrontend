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
