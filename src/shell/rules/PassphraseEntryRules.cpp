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

#include "shell/rules/PassphraseEntryRules.h"

namespace GpgFrontend::Shell {

namespace {

// Penalizes repeated characters (e.g. "aaaa") and sequential runs
// (e.g. "abcd", "4321") of three or more characters, which the
// per-character-class score would otherwise rate as strong.
auto CalculatePatternPenalty(const QString& text) -> int {
  const int length = static_cast<int>(text.size());
  if (length < 3) return 0;

  auto penalty = 0;
  auto repeat_run = 1;
  auto sequence_run = 1;

  for (int i = 1; i < length; ++i) {
    const auto prev = text[i - 1].unicode();
    const auto curr = text[i].unicode();

    repeat_run = curr == prev ? repeat_run + 1 : 1;
    if (repeat_run >= 3) penalty += 6;

    const auto step = curr - prev;
    if (i >= 2 && step == prev - text[i - 2].unicode() &&
        (step == 1 || step == -1)) {
      sequence_run += 1;
    } else {
      sequence_run = 1;
    }
    if (sequence_run >= 3) penalty += 6;
  }

  return penalty;
}

}  // namespace

auto CheckPassphraseEntry(const QString& passphrase,
                          const QString& confirmation, bool confirm)
    -> PassphraseEntryProblem {
  if (!confirm) return PassphraseEntryProblem::kNone;
  if (passphrase.isEmpty()) return PassphraseEntryProblem::kEmpty;
  if (passphrase != confirmation) return PassphraseEntryProblem::kMismatch;
  return PassphraseEntryProblem::kNone;
}

auto DescribePassphraseEntryProblem(PassphraseEntryProblem problem)
    -> PassphraseEntryProblemText {
  // The desktop's passphrase dialog said these first; its context keeps
  // their translations.
  switch (problem) {
    case PassphraseEntryProblem::kNone:
      return {};
    case PassphraseEntryProblem::kEmpty:
      return {
          QCoreApplication::translate("GpgFrontend::UI::PassphraseDialog",
                                      "Empty Passphrase"),
          QCoreApplication::translate(
              "GpgFrontend::UI::PassphraseDialog",
              "Passphrase cannot be empty. Please enter a valid passphrase."),
      };
    case PassphraseEntryProblem::kMismatch:
      return {
          QCoreApplication::translate("GpgFrontend::UI::PassphraseDialog",
                                      "Passphrase Mismatch"),
          QCoreApplication::translate(
              "GpgFrontend::UI::PassphraseDialog",
              "The two passphrases do not match. Please enter them again."),
      };
  }
  return {};
}

// The phone's passphrase prompt said these first; its context keeps their
// translations.
auto PassphraseRetryLine() -> QString {
  return QCoreApplication::translate("GpgFrontend::Mobile::PassphraseBroker",
                                     "That passphrase was wrong. Try again.");
}

auto CardCodeName(CardCode code) -> QString {
  // The smart card window said these first; its context keeps their
  // translations.
  constexpr auto kContext = "GpgFrontend::UI::SmartCardControllerDialog";
  switch (code) {
    case CardCode::kPIN:
      break;
    case CardCode::kRESET_CODE:
      return QCoreApplication::translate(kContext, "Reset Code");
    case CardCode::kADMIN_PIN:
      return QCoreApplication::translate(kContext, "Admin PIN");
  }
  return QCoreApplication::translate(kContext, "PIN");
}

auto CardPinTriesLine(int tries_left, CardCode code) -> QString {
  // A card gives three to start with.
  if (tries_left < 0 || tries_left > 2) return {};
  if (tries_left <= 1) {
    return QCoreApplication::translate(
               "GpgFrontend::Shell::PassphraseEntryRules",
               "This is the last try. Another wrong %1 blocks the smart card.")
        .arg(CardCodeName(code));
  }
  return QCoreApplication::translate(
             "GpgFrontend::Shell::PassphraseEntryRules",
             "The last %1 was wrong. The smart card takes %2 more tries.")
      .arg(CardCodeName(code))
      .arg(tries_left);
}

auto DescribePassphrasePurpose(bool ask_for_new, bool for_key,
                               const QString& info) -> QString {
  if (!ask_for_new) {
    if (for_key) return {};
    return QCoreApplication::translate(
        "GpgFrontend::Mobile::PassphraseBroker",
        "The passphrase this message was encrypted with.");
  }
  if (for_key) {
    return QCoreApplication::translate("GpgFrontend::Mobile::PassphraseBroker",
                                       "To set a new passphrase for this key");
  }
  // Nothing else asks for a new passphrase without a key but making one;
  // which, the engine says only in its own words.
  return info.contains(QLatin1String("subkey"), Qt::CaseInsensitive)
             ? QCoreApplication::translate(
                   "GpgFrontend::Mobile::PassphraseBroker",
                   "To protect the new subkey")
             : QCoreApplication::translate(
                   "GpgFrontend::Mobile::PassphraseBroker",
                   "To protect the new key");
}

auto NoPassphraseKeyWarning() -> QString {
  // The desktop's key wizard said it first; its context keeps the
  // translations.
  return QCoreApplication::translate(
      "GpgFrontend::UI::KeyGenerateWizard",
      "Without a passphrase, anyone who obtains the secret key file can sign "
      "and decrypt as you.");
}

auto CalculatePassphraseStrength(const QString& text) -> int {
  if (text.isEmpty()) return 0;

  const int length = static_cast<int>(text.size());

  bool has_lower = false;
  bool has_upper = false;
  bool has_digit = false;
  bool has_symbol = false;

  for (const auto ch : text) {
    if (ch.isLower()) {
      has_lower = true;
    } else if (ch.isUpper()) {
      has_upper = true;
    } else if (ch.isDigit()) {
      has_digit = true;
    } else {
      has_symbol = true;
    }
  }

  auto score = 0;
  score += std::min(length * 5, 35);
  score += has_lower ? 10 : 0;
  score += has_upper ? 15 : 0;
  score += has_digit ? 15 : 0;
  score += has_symbol ? 20 : 0;

  if (length >= 12) score += 5;
  if (length >= 16) score += 5;

  score -= CalculatePatternPenalty(text);

  return std::clamp(score, 0, 100);
}

auto PassphraseStrengthLevelOf(int strength) -> PassphraseStrengthLevel {
  if (strength < 20) return PassphraseStrengthLevel::kVeryWeak;
  if (strength < 40) return PassphraseStrengthLevel::kWeak;
  if (strength < 60) return PassphraseStrengthLevel::kFair;
  if (strength < 80) return PassphraseStrengthLevel::kGood;
  return PassphraseStrengthLevel::kStrong;
}

auto PassphraseStrengthDescription(int strength) -> QString {
  // The desktop said these first, through QObject::tr(); the context keeps
  // their translations.
  switch (PassphraseStrengthLevelOf(strength)) {
    case PassphraseStrengthLevel::kVeryWeak:
      return QCoreApplication::translate("QObject", "Very weak");
    case PassphraseStrengthLevel::kWeak:
      return QCoreApplication::translate("QObject", "Weak");
    case PassphraseStrengthLevel::kFair:
      return QCoreApplication::translate("QObject", "Fair");
    case PassphraseStrengthLevel::kGood:
      return QCoreApplication::translate("QObject", "Good");
    case PassphraseStrengthLevel::kStrong:
      return QCoreApplication::translate("QObject", "Strong");
  }
  return {};
}

auto PassphraseStrengthColor(int strength) -> QString {
  switch (PassphraseStrengthLevelOf(strength)) {
    case PassphraseStrengthLevel::kVeryWeak:
      return u"#e53935"_s;
    case PassphraseStrengthLevel::kWeak:
      return u"#fb8c00"_s;
    case PassphraseStrengthLevel::kFair:
      return u"#fbc02d"_s;
    case PassphraseStrengthLevel::kGood:
      return u"#7cb342"_s;
    case PassphraseStrengthLevel::kStrong:
      return u"#43a047"_s;
  }
  return {};
}

}  // namespace GpgFrontend::Shell
