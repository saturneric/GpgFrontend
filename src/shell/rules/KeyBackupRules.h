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

#include "GFShellExport.h"
#include "core/model/GFBuffer.h"
#include "core/model/GpgImportInformation.h"

namespace GpgFrontend::Shell {

/**
 * @brief An encrypted key backup: keys in a message only a password opens,
 * as OpenKeychain's "Backup key" writes one.
 *
 * Its armor headers may say what the password looks like.
 */
struct GF_SHELL_EXPORT KeyBackup {
  /// "Passphrase-Format: numeric9x4": OpenKeychain's backup code, nine
  /// groups of four digits joined by dashes.
  bool numeric_9x4 = false;
  /// "Passphrase-Begin": the code's first digits, a reminder of which code.
  QString code_begins;
};

/**
 * @brief @p data as an encrypted key backup, or nothing.
 *
 * Any message only a password opens counts, armored or binary (read with
 * rPGP whichever engine is in use); whether keys are inside is known only
 * once it is open. Nothing is decrypted here.
 */
auto GF_SHELL_EXPORT ReadKeyBackup(const GFBuffer& data)
    -> std::optional<KeyBackup>;

/**
 * @brief The code as @p backup was locked with, from what was typed.
 *
 * For a numeric9x4 backup, 36 digits typed with any spaces or dashes between
 * them become "1234-5678-...". Anything else is returned as typed.
 */
auto GF_SHELL_EXPORT NormalizeKeyBackupCode(const KeyBackup& backup,
                                            const GFBuffer& typed) -> GFBuffer;

/**
 * @brief Why opening a key backup brought no keys in.
 */
// NOLINTNEXTLINE(performance-enum-size)
enum class KeyBackupProblem {
  kNone,
  kWrongCode,  ///< the code did not open it
  kNoKeys,     ///< it opened, but holds no key to import
};

/**
 * @brief What opening a key backup came to.
 */
struct GF_SHELL_EXPORT KeyBackupImport {
  KeyBackupProblem problem = KeyBackupProblem::kNone;
  /// The import's report; null unless keys were read.
  QSharedPointer<GpgImportInformation> info;
};

/**
 * @brief Open @p data with @p code and import the keys inside on
 * @p channel.
 *
 * The code is normalized first (NormalizeKeyBackupCode) and handed to the
 * engine directly: nothing is asked for, and a wrong code fails at once. The
 * opened keys stay in secure memory. Runs the engine, so call it off the
 * GUI thread.
 */
auto GF_SHELL_EXPORT ImportKeyBackup(int channel, const KeyBackup& backup,
                                     const GFBuffer& data, const GFBuffer& code)
    -> KeyBackupImport;

/**
 * @brief Words for the code prompt, or for a problem: a title and a line.
 */
struct GF_SHELL_EXPORT KeyBackupText {
  QString title;
  QString text;
};

/**
 * @brief What the prompt for @p backup's code says.
 */
auto GF_SHELL_EXPORT KeyBackupCodePrompt(const KeyBackup& backup)
    -> KeyBackupText;

/**
 * @brief The words for @p problem; empty for kNone.
 */
auto GF_SHELL_EXPORT DescribeKeyBackupProblem(KeyBackupProblem problem)
    -> KeyBackupText;

}  // namespace GpgFrontend::Shell
