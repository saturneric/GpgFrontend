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

#include "core/function/KeyPackageOperator.h"
#include "shell/rules/KeyPackageImportRules.h"
#include "ui/widgets/MetaListPanel.h"

namespace GpgFrontend::UI {

/// What a key package's files are called, as the import looks for them.
using Shell::kKeyPackageExtension;
using Shell::kKeyPackageKeyFileExtension;
using Shell::kKeyPackagePlainKeyExtension;

/**
 * @brief A page of the key package wizard, in the order they come.
 *
 * Moving the keys to another device asks for a PIN; using them with git,
 * scripts or CI goes from the purpose straight to saving.
 */
enum class KeyPackageExportStep {
  kKeys,     ///< which keys go in, and whether their private keys go with them
  kPurpose,  ///< moving them to another device, or using them with scripts
  kPin,      ///< the PIN, for moving them to another device
  kSave,     ///< where the new folder goes, and the export itself
};

/// How many pages there are, for an array holding one per page.
constexpr int kKeyPackageExportPageCount = 4;

/**
 * @brief One key the wizard was handed, as much of it as the lists show.
 *
 * A plain struct rather than the key itself, so what the lists say about a key
 * can be asserted without a key database.
 */
struct KeyPackageKeyEntry {
  QString name;
  QString email;
  QString id;
  bool has_private = false;
  int version = 0;  ///< 4, 5 or 6; 0 when it cannot be told
};

/**
 * @brief What the user has chosen so far.
 *
 * Never the PIN itself: only whether the panel accepts it. A struct that
 * carried the secret would carry it into every rule and every row built here.
 */
struct KeyPackageExportChoice {
  int selected = 0;      ///< keys the wizard was handed
  int with_private = 0;  ///< how many of those have a private part

  /// Drop the keys that have no private part. A filter on the key set, not a
  /// "public only" switch: what is exported of each key is the other option.
  bool only_with_private = false;
  /// Export the private part of every key that has one, beside the public
  /// part every key always contributes.
  bool include_private = false;
  /// How many of the keys that go in are version 5, which gfpipe cannot use.
  int v5_kept = 0;

  /// The use: a PIN for moving the keys to another device, or a plain key for
  /// git and scripts. A package without private keys needs neither; see
  /// KeyPackageEffectiveProtection().
  KeyPackageProtection protection = KeyPackageProtection::kPIN_FILE;
  /// Protect a package of public keys only all the same, as its purpose
  /// would: with a PIN, or a plain key. Off by default: such a package needs
  /// no protection.
  bool protect_public = false;
  bool pin_acceptable = false;  ///< from SecretEntryPanel::Acceptable()
  /// Write the older version 2 format (PIN only), for GpgFrontend versions
  /// that cannot read version 3.
  bool legacy_format = false;
  /// Copy gfpipe into the folder too (plain only): always, when this
  /// installation carries it.
  bool for_gfpipe = false;
  /// Write the private keys without their own passphrase (plain only).
  bool remove_passphrase = false;

  QString name;      ///< the new folder's name, and its files'; generated
  QString location;  ///< the folder the new folder is made in
  bool location_writable = false;
};

/**
 * @brief Every file an export writes, all inside one new folder.
 */
struct KeyPackageExportFiles {
  QString folder;   ///< the new folder
  QString package;  ///< the key package
  QString key;      ///< the key file: PIN-sealed, or the plain key
  QString gfpipe;   ///< gfpipe; empty when it is not included
};

/**
 * @brief Something that keeps the wizard from going on, in the order the
 * steps ask for things.
 */
enum class KeyPackageExportProblem {
  kNoKeys,
  kV5KeysNeedPin,  ///< gfpipe cannot use version 5 keys
  kNoPin,
  kNoLocation,
  kLocationNotWritable,
};

/**
 * @brief What a step is called in the header above it.
 *
 * @param step the step
 * @return translated title
 */
auto GF_UI_EXPORT KeyPackageExportStepTitle(KeyPackageExportStep step)
    -> QString;

/**
 * @brief How many steps the user goes through for a purpose: four with a
 * PIN, three without.
 *
 * @param protection KeyPackageEffectiveProtection()
 * @return the step count, for "Step N of M"
 */
auto GF_UI_EXPORT KeyPackageExportStepCount(KeyPackageProtection protection)
    -> int;

/**
 * @brief Which step a page is, from 0, for "Step N of M".
 *
 * @param step the page
 * @param protection KeyPackageEffectiveProtection()
 * @return the step's index
 */
auto GF_UI_EXPORT KeyPackageExportStepNumber(KeyPackageExportStep step,
                                             KeyPackageProtection protection)
    -> int;

/**
 * @brief The page after this one: after the purpose, the PIN when it needs
 * one, otherwise saving.
 *
 * @param step the page being left
 * @param protection KeyPackageEffectiveProtection()
 * @return the next page, or none after the last
 */
auto GF_UI_EXPORT NextKeyPackageExportStep(KeyPackageExportStep step,
                                           KeyPackageProtection protection)
    -> std::optional<KeyPackageExportStep>;

/**
 * @brief Whether a key survives the content filter.
 *
 * @param has_private whether the key has a private part
 * @param choice what has been chosen
 * @return true when the key goes into the package
 */
auto GF_UI_EXPORT KeyPackageKeepsKey(bool has_private,
                                     const KeyPackageExportChoice& choice)
    -> bool;

/**
 * @brief How many keys the package will hold.
 *
 * @param choice what has been chosen
 * @return the count after the filter
 */
auto GF_UI_EXPORT KeyPackageExportCount(const KeyPackageExportChoice& choice)
    -> int;

/**
 * @brief How many of the keys that go in are version 5.
 *
 * @param keys the keys the wizard was handed
 * @param choice what has been chosen; its own v5_kept is not read
 * @return the count after the filter
 */
auto GF_UI_EXPORT CountKeyPackageV5Keys(const QList<KeyPackageKeyEntry>& keys,
                                        const KeyPackageExportChoice& choice)
    -> int;

/**
 * @brief Whether private key material will actually be written.
 *
 * Asking for private keys when none of the selected keys has one writes none,
 * and the summary must not claim otherwise.
 *
 * @param choice what has been chosen
 * @return true when at least one private part goes in
 */
auto GF_UI_EXPORT
KeyPackageIncludesPrivate(const KeyPackageExportChoice& choice) -> bool;

/**
 * @brief What protects the package that is written: the purpose's PIN or
 * plain key when a private key goes in, or when the user asks for it; none,
 * for public keys only.
 *
 * @param choice what has been chosen
 * @return the protection written
 */
auto GF_UI_EXPORT KeyPackageEffectiveProtection(
    const KeyPackageExportChoice& choice) -> KeyPackageProtection;

/**
 * @brief Whether the older version 2 format is written: only for a PIN.
 * @param choice what has been chosen
 * @return true for version 2
 */
auto GF_UI_EXPORT KeyPackageWritesLegacy(const KeyPackageExportChoice& choice)
    -> bool;

/**
 * @brief Whether gfpipe is copied into the folder: only with a plain key.
 * @param choice what has been chosen
 * @return true when gfpipe is written
 */
auto GF_UI_EXPORT KeyPackageIncludesGfPipe(const KeyPackageExportChoice& choice)
    -> bool;

/**
 * @brief Whether private keys are written without their passphrase: only
 * with a plain key, and only when private keys go in at all.
 * @param choice what has been chosen
 * @return true when the passphrases are removed
 */
auto GF_UI_EXPORT
KeyPackageRemovesPassphrase(const KeyPackageExportChoice& choice) -> bool;

/**
 * @brief Whether the keys can be used with git and scripts: gfpipe cannot
 * use version 5 keys.
 * @param choice what has been chosen
 * @return true when no key that goes in is version 5
 */
auto GF_UI_EXPORT
CanUseKeyPackageWithScripts(const KeyPackageExportChoice& choice) -> bool;

/**
 * @brief Why git and scripts cannot be chosen, when they cannot.
 * @param choice what has been chosen
 * @return translated sentence, or empty while they can
 */
auto GF_UI_EXPORT DescribeKeyPackageScriptsUnavailable(
    const KeyPackageExportChoice& choice) -> QString;

/**
 * @brief What one use means, as one sentence beside its option.
 * @param protection the use
 * @param public_only no private key goes in, so nothing protects it
 * @return translated sentence
 */
auto GF_UI_EXPORT DescribeKeyPackageProtectionOption(
    KeyPackageProtection protection, bool public_only = false) -> QString;

/**
 * @brief Whether "Include private keys" can be offered at all.
 *
 * @param choice what has been chosen
 * @return true when a selected key has a private part
 */
auto GF_UI_EXPORT CanIncludePrivateKeys(const KeyPackageExportChoice& choice)
    -> bool;

/**
 * @brief Whether "Only export keys with a private key" would change anything.
 *
 * Offered only when it can neither empty the set nor be a no-op: some selected
 * keys have a private part and some do not.
 *
 * @param choice what has been chosen
 * @return true when the filter is worth offering
 */
auto GF_UI_EXPORT CanFilterToPrivateKeys(const KeyPackageExportChoice& choice)
    -> bool;

/**
 * @brief Where every file goes: a folder named after the package inside the
 * chosen location, with each file under the same name.
 *
 * @param choice what has been chosen
 * @param gfpipe_file_name what the carried gfpipe is called ("gfpipe.exe" on
 * Windows)
 * @return the paths; all empty while the name or location is missing
 */
auto GF_UI_EXPORT KeyPackageExportLayout(const KeyPackageExportChoice& choice,
                                         const QString& gfpipe_file_name)
    -> KeyPackageExportFiles;

/**
 * @brief What keeps a step from being left forwards, most costly first.
 *
 * Each step only answers for itself and the steps before it, so the last one
 * cannot be more lenient than the first.
 *
 * @param step the step being left
 * @param choice what has been chosen
 * @return the problems; empty when the step may be left
 */
auto GF_UI_EXPORT KeyPackageExportProblems(KeyPackageExportStep step,
                                           const KeyPackageExportChoice& choice)
    -> QList<KeyPackageExportProblem>;

/**
 * @brief Whether the primary button may leave a step.
 *
 * @param step the step being left
 * @param choice what has been chosen
 * @return true when nothing blocks it
 */
auto GF_UI_EXPORT CanAdvanceKeyPackageExport(
    KeyPackageExportStep step, const KeyPackageExportChoice& choice) -> bool;

/**
 * @brief Wording for a problem.
 *
 * @param problem what to describe
 * @return translated text
 */
auto GF_UI_EXPORT
DescribeKeyPackageExportProblem(KeyPackageExportProblem problem) -> QString;

/**
 * @brief One line saying how many keys there are and how many are private.
 *
 * @param choice what has been chosen
 * @return translated sentence
 */
auto GF_UI_EXPORT
DescribeKeyPackageContents(const KeyPackageExportChoice& choice) -> QString;

/**
 * @brief Why the content options are greyed out, when they are.
 *
 * @param choice what has been chosen
 * @return translated sentence, or empty while both can be offered
 */
auto GF_UI_EXPORT DescribeKeyPackageContentLimits(
    const KeyPackageExportChoice& choice) -> QString;

/**
 * @brief One line of the key table on the first step.
 */
struct KeyPackageKeyRow {
  QString name;
  QString email;
  QString id;
  QString exported;  ///< what of the key goes in, or why it does not
  bool left_out = false;
};

/**
 * @brief The key table's column headings, in the order of KeyPackageKeyRow.
 *
 * @return translated headings
 */
auto GF_UI_EXPORT KeyPackageKeyColumns() -> QStringList;

/**
 * @brief The keys as table rows, each saying what of it goes in.
 *
 * Keys the filter drops stay listed and marked: "left out" is a fact someone
 * checking the table against their keyring needs to see. A version 5 key says
 * so, since it decides whether the keys can go to gfpipe.
 *
 * @param keys the keys the wizard was handed
 * @param choice what has been chosen
 * @return one row per key, in the order given
 */
auto GF_UI_EXPORT BuildKeyPackageKeyRows(const QList<KeyPackageKeyEntry>& keys,
                                         const KeyPackageExportChoice& choice)
    -> QList<KeyPackageKeyRow>;

/**
 * @brief What the last step shows before the button with no undo: what goes
 * in, how it is protected, and the new folder with every file in it.
 *
 * Says whether a PIN is set, never anything about it.
 *
 * @param choice what has been chosen
 * @param files where the files go, from KeyPackageExportLayout()
 * @return the rows to hand a MetaListPanel
 */
auto GF_UI_EXPORT BuildKeyPackageReviewRows(
    const KeyPackageExportChoice& choice, const KeyPackageExportFiles& files)
    -> QList<MetaListRow>;

/**
 * @brief The rows the "exported" dialog names the written folder and files
 * with.
 *
 * @param files what was written; empty paths were not
 * @param plain whether the key file is a plain key rather than a PIN-sealed
 * one
 * @return the rows to hand a MetaListPanel
 */
auto GF_UI_EXPORT BuildKeyPackageExportDoneRows(
    const KeyPackageExportFiles& files, bool plain) -> QList<MetaListRow>;

/**
 * @brief What the "exported" dialog says under its rows, in three parts so
 * the command can be shown and copied on its own and the warning is not lost
 * in a paragraph.
 */
struct KeyPackageExportDoneNotes {
  QString usage;        ///< what to do next; quiet
  QString git_command;  ///< for git, when gfpipe is in the folder; else empty
  QString caution;      ///< who can use the keys; empty when nobody else can
};

/**
 * @brief The notes for what was written.
 *
 * @param files what was written; empty paths were not
 * @param plain whether the key file is a plain key rather than a PIN-sealed
 * one
 * @return the notes, each translated
 */
auto GF_UI_EXPORT
BuildKeyPackageExportDoneNotes(const KeyPackageExportFiles& files, bool plain)
    -> KeyPackageExportDoneNotes;

/**
 * @brief Says that keys were left out of a written package because they
 * could not be read.
 *
 * @param left_out how many were left out
 * @return translated sentence, or empty when none was
 */
auto GF_UI_EXPORT DescribeKeyPackageLeftOutKeys(int left_out) -> QString;

/**
 * @brief How the package is sealed, as one sentence for the curious.
 *
 * @param choice what has been chosen
 * @return translated sentence
 */
auto GF_UI_EXPORT
DescribeKeyPackageProtection(const KeyPackageExportChoice& choice) -> QString;

}  // namespace GpgFrontend::UI
