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
#include "core/function/KeyPackageOperator.h"

namespace GpgFrontend::Shell {

/// What a key package's files are called. The import looks for the key file
/// beside the package under the same name.
inline constexpr auto kKeyPackageExtension = ".gfpack";
inline constexpr auto kKeyPackageKeyFileExtension = ".key";
inline constexpr auto kKeyPackagePlainKeyExtension = ".gfkey";

/// Largest key package the import reads. A package holds exported keys, which
/// are small; anything this big is something else. The export says so when it
/// writes one larger (KeyPackageTooLargeToImport()), so a package made here is
/// never refused here without warning.
inline constexpr qint64 kMaxKeyPackageBytes = 256LL * 1024 * 1024;

/// Largest key file the import reads. It holds one sealed passphrase.
inline constexpr qint64 kMaxKeyPackageKeyFileBytes = 1024LL * 1024;

/**
 * @brief Where the key package import wizard is.
 */
enum class KeyPackageImportStep {
  kFiles,   ///< the package and its key file
  kUnlock,  ///< the PIN, which opens the package
  kKeys,    ///< the keys inside, which to import, and the import itself
};

/// How many steps the wizard has at most, for an array holding one per step.
constexpr int kKeyPackageImportStepCount = 3;

/**
 * @brief What is known about one chosen file, read from disk by the dialog.
 *
 * A plain struct so the rules can be asserted without touching the disk.
 */
struct KeyPackageImportFile {
  QString path;
  bool is_file = false;   ///< exists and is a regular file
  bool readable = false;  ///< can be opened for reading
  qint64 bytes = 0;
};

/**
 * @brief What the user has chosen so far. Never the PIN itself.
 */
struct KeyPackageImportChoice {
  KeyPackageImportFile package;
  KeyPackageImportFile key_file;
  bool pin_entered = false;
  int keys_selected = 0;  ///< ticked on the last step
  /// Whether the package comes with a separate key file: version 2 and PIN
  /// version 3 packages do.
  bool needs_key_file = true;
  /// Whether it takes a PIN or a key at all: a package of public keys only
  /// does not, and the Unlock step is skipped.
  bool needs_unlock = true;
  /// The package was made by a newer GpgFrontend that this one cannot read.
  bool package_too_new = false;
  /// The package starts like a version 3 one, but its header cannot be read.
  bool package_damaged = false;
};

/**
 * @brief One key found in the opened package, and what this key database
 * already holds of it.
 */
struct KeyPackageImportKey {
  KeyPackageKey key;
  bool present = false;          ///< the key is already in the key database
  bool present_private = false;  ///< ...with its private key
};

/**
 * @brief One line of the key table on the last step.
 */
struct KeyPackageImportKeyRow {
  QString name;
  QString email;
  QString id;
  /// What importing it would bring here, private key included or not.
  QString status;
  bool already_present = false;  ///< nothing new but updates, at most
};

/**
 * @brief Something that keeps the wizard from going on, in the order the
 * steps ask for things.
 */
enum class KeyPackageImportProblem {
  kNoPackage,
  kPackageUnreadable,
  kPackageTooLarge,
  kPackageTooNew,
  kPackageDamaged,
  kNoKeyFile,
  kKeyFileUnreadable,
  kKeyFileTooLarge,
  kSameFile,
  kNoPin,
  kNoKeysSelected,
};

/**
 * @brief Why an import attempt failed, in words, and whether retyping the PIN
 * could fix it.
 */
struct KeyPackageImportFailure {
  QString message;
  bool retry_pin = false;  ///< the PIN, or the pairing of the files, is wrong
};

/**
 * @brief What a step is called in the header above it.
 *
 * @param step the step
 * @return translated title
 */
auto GF_SHELL_EXPORT KeyPackageImportStepTitle(KeyPackageImportStep step)
    -> QString;

/**
 * @brief Where an export would have put the key file for this package: beside
 * it, under the same name.
 *
 * @param package_path the chosen package
 * @return the sibling key file path, or empty for an empty package path
 */
auto GF_SHELL_EXPORT KeyPackageImportKeyFileFor(const QString& package_path)
    -> QString;

/**
 * @brief Where an export would have put a plain package's key: beside it,
 * under the same name, with the plain key extension.
 *
 * @param package_path the chosen package
 * @return the sibling plain key path, or empty for an empty package path
 */
auto GF_SHELL_EXPORT
KeyPackageImportPlainKeyFileFor(const QString& package_path) -> QString;

/**
 * @brief Whether a package of @p bytes is more than the import reads.
 */
auto GF_SHELL_EXPORT KeyPackageTooLargeToImport(qint64 bytes) -> bool;

/// The error a package that opened but holds no key reports.
inline constexpr auto kKeyPackageHoldsNoKeysError =
    "The Key Package Holds No Keys";

/// The error a package that opened reports when it holds keys and none of
/// them can be read.
inline constexpr auto kKeyPackageKeysUnreadableError =
    "No Key in the Key Package Could Be Read";

/**
 * @brief Whether a package with this header comes with a separate key file:
 * version 2 and PIN version 3 packages do; a plain one opens with its key,
 * and one of public keys only with nothing.
 *
 * @param info what the package's header says
 */
auto GF_SHELL_EXPORT KeyPackageNeedsKeyFile(const KeyPackageInfo& info) -> bool;

/**
 * @brief Whether the wizard asks for what opens the package, on a step of its
 * own: a PIN always, a plain key only when no key file beside the package
 * does it. A package of public keys only asks for nothing.
 *
 * @param info what the package's header says
 * @param plain_key_file_found a plain key file beside the package that has
 * not been refused yet
 */
auto GF_SHELL_EXPORT KeyPackageImportAsksForKey(const KeyPackageInfo& info,
                                                bool plain_key_file_found)
    -> bool;

/**
 * @brief How many steps the wizard shows: the Unlock step only when the
 * package takes a PIN or a key.
 *
 * @param needs_unlock KeyPackageImportChoice::needs_unlock
 */
auto GF_SHELL_EXPORT KeyPackageImportStepCount(bool needs_unlock) -> int;

/**
 * @brief The 0-based number a step shows, for "Step 2 of 3".
 *
 * @param step the step
 * @param needs_unlock KeyPackageImportChoice::needs_unlock
 */
auto GF_SHELL_EXPORT KeyPackageImportStepNumber(KeyPackageImportStep step,
                                                bool needs_unlock) -> int;

/**
 * @brief The step after @p step, skipping Unlock when nothing opens the
 * package; nullopt after the last.
 *
 * @param step the step being left
 * @param needs_unlock KeyPackageImportChoice::needs_unlock
 */
auto GF_SHELL_EXPORT NextKeyPackageImportStep(KeyPackageImportStep step,
                                              bool needs_unlock)
    -> std::optional<KeyPackageImportStep>;

/**
 * @brief What keeps a step from being left forwards, in the order they are
 * asked for.
 *
 * @param step the step being left
 * @param choice what has been chosen
 * @return the problems; empty when the step may be left
 */
auto GF_SHELL_EXPORT KeyPackageImportProblems(
    KeyPackageImportStep step, const KeyPackageImportChoice& choice)
    -> QList<KeyPackageImportProblem>;

/**
 * @brief Whether the primary button may leave a step.
 *
 * @param step the step being left
 * @param choice what has been chosen
 * @return true when nothing blocks it
 */
auto GF_SHELL_EXPORT CanAdvanceKeyPackageImport(
    KeyPackageImportStep step, const KeyPackageImportChoice& choice) -> bool;

/**
 * @brief Wording for a problem.
 *
 * @param problem what to describe
 * @return translated text
 */
auto GF_SHELL_EXPORT
DescribeKeyPackageImportProblem(KeyPackageImportProblem problem) -> QString;

/**
 * @brief Turn what KeyPackageOperator::ImportKeyPackage() reported into words.
 *
 * The operator reports in untranslated English, one string per stage. A key
 * file that does not open with the PIN is the common case, and the one the
 * user can fix on the spot, so it is told apart from the rest.
 *
 * @param error the operator's message
 * @return the message to show, and whether to ask for the PIN again
 */
auto GF_SHELL_EXPORT DescribeKeyPackageImportError(const QString& error)
    -> KeyPackageImportFailure;

/**
 * @brief The key table's column headings, in the order of
 * KeyPackageImportKeyRow, after the checkbox.
 *
 * @return translated headings
 */
auto GF_SHELL_EXPORT KeyPackageImportKeyColumns() -> QStringList;

/**
 * @brief The keys in the package as table rows.
 *
 * Says, in one column, what importing each key would bring here and whether
 * that includes a private key, so a key that is already present in full can
 * be left unticked knowingly.
 *
 * @param keys the keys found, with what is already here
 * @return one row per key, in the order given
 */
auto GF_SHELL_EXPORT BuildKeyPackageImportKeyRows(
    const QList<KeyPackageImportKey>& keys) -> QList<KeyPackageImportKeyRow>;

/**
 * @brief One line saying how many keys are ticked.
 *
 * @param selected how many are ticked
 * @param total how many the package holds
 * @return translated sentence
 */
/**
 * @brief Says that some keys in a package could not be read, and so are not
 * listed.
 *
 * @param expected how many keys the package's header says it holds; 0 when
 * it does not say
 * @param listed how many could be read
 * @return translated sentence, or empty when none is missing
 */
auto GF_SHELL_EXPORT DescribeKeyPackageUnreadableKeys(int expected, int listed)
    -> QString;

auto GF_SHELL_EXPORT DescribeKeyPackageImportSelection(int selected, int total)
    -> QString;

/**
 * @brief What the key database on @p channel already holds of each key found
 * in an opened package.
 *
 * @param channel the key database channel the import goes into
 * @param keys what KeyPackageOperator::ListKeyPackageKeys() found
 * @return one entry per key, in the order given
 */
auto GF_SHELL_EXPORT
ResolveKeyPackageImportKeys(int channel, const QList<KeyPackageKey>& keys)
    -> QList<KeyPackageImportKey>;

/**
 * @brief What opens a package, by what its header says.
 */
enum class KeyPackageOpener {
  kNothing,   ///< a package of public keys only
  kPlainKey,  ///< a plain version 3 package's key
  kKeyFile,   ///< the PIN, which opens the key file that came with it
};

/**
 * @brief Which opener a package's header asks for.
 *
 * @param info what the package's header says
 */
auto GF_SHELL_EXPORT KeyPackageOpenerFor(const KeyPackageInfo& info)
    -> KeyPackageOpener;

/**
 * @brief What a package is opened with for an import.
 */
struct KeyPackageOpenRequest {
  QString package_path;
  QString key_path;     ///< the PIN-sealed key file; kKeyFile only
  KeyPackageInfo info;  ///< KeyPackageOperator::InspectKeyPackage() of it
  /// The PIN, or a plain package's key; unused for public keys only.
  GFBuffer secret;
};

/**
 * @brief Open a package without importing anything, with what its header
 * asks for (KeyPackageOpenerFor()).
 *
 * Blocking and deliberately slow (Argon2id): run it off the interface
 * thread, then hand what it returns to ClassifyKeyPackageOpen().
 *
 * @param channel the key database channel the import goes into
 * @param request the package and what opens it
 * @return as KeyPackageOperator::OpenKeyPackage(): the operator's error,
 * empty on success, and the key data
 */
auto GF_SHELL_EXPORT
OpenKeyPackageForImport(int channel, const KeyPackageOpenRequest& request)
    -> std::tuple<QString, GFBuffer>;

/**
 * @brief How an attempt to open a package for import ended.
 */
enum class KeyPackageOpenVerdict {
  kOpened,       ///< its keys are listed
  kWrongSecret,  ///< the PIN or the key does not open it; another try may
  kFailed,       ///< anything else, named by the error
};

/**
 * @brief An opened package's keys, or why there are none.
 */
struct KeyPackageOpenOutcome {
  KeyPackageOpenVerdict verdict = KeyPackageOpenVerdict::kFailed;
  /// The operator's words, for DescribeKeyPackageImportError(); empty when
  /// the package opened.
  QString error;
  /// What the keys are imported from (ImportKeyPackageKeys()).
  GFBuffer key_data;
  /// The keys, with what the key database already holds of each.
  QList<KeyPackageImportKey> keys;
  /// DescribeKeyPackageUnreadableKeys(); empty when every key was read.
  QString unreadable;
  /// Some private key in the package has no passphrase of its own.
  bool unprotected = false;
};

/**
 * @brief Turn what OpenKeyPackageForImport() returned into the keys to
 * offer, or into why there are none.
 *
 * A package that opened but whose keys cannot be read fails as one that
 * holds no keys does, each with its own words: the header says how many
 * there should be.
 *
 * @param channel the key database channel the import goes into
 * @param info what the package's header says
 * @param error the error OpenKeyPackageForImport() returned
 * @param key_data the key data it returned
 */
auto GF_SHELL_EXPORT ClassifyKeyPackageOpen(int channel,
                                            const KeyPackageInfo& info,
                                            const QString& error,
                                            const GFBuffer& key_data)
    -> KeyPackageOpenOutcome;

/**
 * @brief Read a plain package's key from the key file the export wrote,
 * without the white space around it.
 *
 * Trimmed in place, and the bytes read are wiped, so no second copy of the
 * key is left behind.
 *
 * @param path the key file
 * @return the key; empty when the file cannot be read or is larger than
 * kMaxKeyPackageKeyFileBytes
 */
auto GF_SHELL_EXPORT ReadKeyPackagePlainKey(const QString& path) -> GFBuffer;

/**
 * @brief Whether @p text has the shape of a plain package's key: "gfkp3:"
 * (which may be left off) and 64 hex digits, white space around it ignored.
 *
 * The engine reads a key of another shape as no key at all, not as a wrong
 * one; this tells a typing mistake apart before the package is opened.
 *
 * Read through a view: what was typed is a secret, and no copy of it is made
 * here.
 *
 * @param text what was typed
 */
auto GF_SHELL_EXPORT IsKeyPackagePlainKeyText(QStringView text) -> bool;

/**
 * @brief What a plain package's key looks like, said when the text typed for
 * one has another shape (IsKeyPackagePlainKeyText()).
 *
 * @return translated sentence
 */
auto GF_SHELL_EXPORT DescribeKeyPackagePlainKeyShape() -> QString;

/**
 * @brief One file picked for an import: its name, and what its header says.
 */
struct KeyPackagePick {
  QString name;
  /// KeyPackageOperator::InspectKeyPackage() of it.
  KeyPackageInfo info;
};

/**
 * @brief Why picked files cannot be told apart.
 */
enum class KeyPackagePickProblem {
  kNone,
  kNoPackage,        ///< none of them is a key package, and none is chosen
  kSeveralPackages,  ///< more than one key package was picked
  kSeveralKeyFiles,  ///< which of the files opens the package is not clear
};

/**
 * @brief Which of the picked files is which: indexes into the picks, -1 for
 * none.
 */
struct KeyPackagePickResult {
  int package = -1;
  int key_file = -1;   ///< the PIN-sealed key file
  int plain_key = -1;  ///< a plain package's key file
  KeyPackagePickProblem problem = KeyPackagePickProblem::kNone;
};

/**
 * @brief Tell apart the files picked together for one import: the package,
 * and the key file that opens it.
 *
 * Where the files cannot be looked for beside each other (a phone's picker
 * hands out documents, not folders), the person picks them together. A file
 * is told by its extension first: a version 2 key file is the same kind of
 * container as a version 2 package. A file with another name is a package
 * when its header says so; one left over is the key the package needs.
 *
 * @param picks the files, in the order picked
 * @param chosen the header of the package already chosen, when none of
 * @p picks is one: they are then its key file
 * @return which is which, or why that is not clear
 */
auto GF_SHELL_EXPORT
SortKeyPackagePicks(const QList<KeyPackagePick>& picks,
                    const std::optional<KeyPackageInfo>& chosen = std::nullopt)
    -> KeyPackagePickResult;

}  // namespace GpgFrontend::Shell
