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

namespace GpgFrontend {
class GpgImportInformation;
}

namespace GpgFrontend::Shell {

/**
 * @brief How much an import changed one key, for its colour.
 */
// NOLINTNEXTLINE(performance-enum-size)
enum class KeyImportChange {
  kUnchanged,  ///< nothing new
  kNewKey,     ///< the key was not there before
  kUpdated,    ///< the key was there, and gained something
};

/**
 * @brief What an import did to one key, in words.
 *
 * Reads the status bits (GpgImportInformation::GpgImportedKey::import_status:
 * 1 new key, 2 new user ID, 4 new signature, 8 new subkey, 16 secret key) one
 * by one, so a key that gained a user ID and a signature says both.
 *
 * @param import_status the bits
 * @return e.g. "Private, New UID, New Signature"
 */
auto GF_SHELL_EXPORT DescribeKeyImportStatus(int import_status) -> QString;

/**
 * @brief How much an import changed one key.
 *
 * @param import_status the bits, as for DescribeKeyImportStatus()
 * @return the change
 */
auto GF_SHELL_EXPORT KeyImportChangeOf(int import_status) -> KeyImportChange;

/**
 * @brief What a whole import came to, for the headline of its report.
 */
// NOLINTNEXTLINE(performance-enum-size)
enum class KeyImportOutcome {
  kSomeNotImported,    ///< at least one key could not be imported
  kCheckLimitReached,  ///< a key carried more signatures than are checked
  kChanged,            ///< a key, or something on a key, was new
  kNothingNew,         ///< every key was there already, as it is
};

/**
 * @brief What a whole import came to.
 *
 * A new revocation changes a key as much as a new user ID does, so an import
 * of only a revocation certificate is a change, not "nothing new".
 *
 * @param info the counts of the import
 * @return the outcome, the first of the enum's order that applies
 */
auto GF_SHELL_EXPORT KeyImportOutcomeOf(const GpgImportInformation& info)
    -> KeyImportOutcome;

/**
 * @brief How many keys already here gained their secret part.
 *
 * A secret part comes in its own count (secret_imported), and its status bit
 * is set for a new key too; this is the rest: what restoring a backup over
 * the public key does.
 *
 * @param info the import
 * @return the number, never negative
 */
auto GF_SHELL_EXPORT SecretPartsAddedOf(const GpgImportInformation& info)
    -> int;

/**
 * @brief What a count in an import's report is, for its colour.
 */
// NOLINTNEXTLINE(performance-enum-size)
enum class KeyImportCountTone {
  kNeutral,  ///< neither good nor bad news
  kGood,     ///< something was added
  kInfo,     ///< something was read, or an existing key gained something
  kBad,      ///< something was left out
};

/**
 * @brief One count in an import's report.
 */
struct GF_SHELL_EXPORT KeyImportCount {
  QString label;            ///< what is counted, translated
  int value = 0;            ///< how many
  KeyImportCountTone tone;  ///< for its colour
};

/**
 * @brief The counts an import's report shows, in order.
 *
 * How many keys were considered is always there; every other count only when
 * it is not zero, so an import that only brought new signatures says so
 * rather than showing a column of zeros.
 *
 * @param info the counts of the import
 * @return the counts to show
 */
auto GF_SHELL_EXPORT KeyImportCounts(const GpgImportInformation& info)
    -> QList<KeyImportCount>;

}  // namespace GpgFrontend::Shell
