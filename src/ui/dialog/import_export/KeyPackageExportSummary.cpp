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

#include "ui/dialog/import_export/KeyPackageExportSummary.h"

namespace GpgFrontend::UI {

namespace {

/// Spelled out per number instead of a "%n key(s)" plural: without a translator
/// loaded Qt keeps the literal "(s)".
auto DescribeKeyCount(int count) -> QString {
  return count == 1 ? QObject::tr("1 key") : QObject::tr("%1 keys").arg(count);
}

auto FileName(const QString& path) -> QString {
  return QFileInfo(path).fileName();
}

}  // namespace

auto KeyPackageExportStepTitle(KeyPackageExportStep step) -> QString {
  switch (step) {
    case KeyPackageExportStep::kKeys:
      return QObject::tr("Keys");
    case KeyPackageExportStep::kPurpose:
      return QObject::tr("Purpose");
    case KeyPackageExportStep::kPin:
      return QObject::tr("PIN");
    case KeyPackageExportStep::kSave:
      return QObject::tr("Save");
  }
  return {};
}

auto KeyPackageExportStepCount(KeyPackageProtection protection) -> int {
  return protection == KeyPackageProtection::kPIN_FILE ? 4 : 3;
}

auto KeyPackageExportStepNumber(KeyPackageExportStep step,
                                KeyPackageProtection protection) -> int {
  if (step == KeyPackageExportStep::kSave) {
    return KeyPackageExportStepCount(protection) - 1;
  }
  return static_cast<int>(step);
}

auto NextKeyPackageExportStep(KeyPackageExportStep step,
                              KeyPackageProtection protection)
    -> std::optional<KeyPackageExportStep> {
  switch (step) {
    case KeyPackageExportStep::kKeys:
      return KeyPackageExportStep::kPurpose;
    case KeyPackageExportStep::kPurpose:
      return protection == KeyPackageProtection::kPIN_FILE
                 ? KeyPackageExportStep::kPin
                 : KeyPackageExportStep::kSave;
    case KeyPackageExportStep::kPin:
      return KeyPackageExportStep::kSave;
    case KeyPackageExportStep::kSave:
      return std::nullopt;
  }
  return std::nullopt;
}

auto KeyPackageKeepsKey(bool has_private, const KeyPackageExportChoice& choice)
    -> bool {
  return has_private || !choice.only_with_private;
}

auto KeyPackageExportCount(const KeyPackageExportChoice& choice) -> int {
  return choice.only_with_private ? choice.with_private : choice.selected;
}

auto CountKeyPackageV5Keys(const QList<KeyPackageKeyEntry>& keys,
                           const KeyPackageExportChoice& choice) -> int {
  return static_cast<int>(
      std::count_if(keys.begin(), keys.end(), [&](const auto& key) {
        return key.version == kKeyPackageGfPipeUnreadableKeyVersion &&
               KeyPackageKeepsKey(key.has_private, choice);
      }));
}

auto KeyPackageIncludesPrivate(const KeyPackageExportChoice& choice) -> bool {
  return choice.include_private && choice.with_private > 0;
}

auto KeyPackageEffectiveProtection(const KeyPackageExportChoice& choice)
    -> KeyPackageProtection {
  return KeyPackageIncludesPrivate(choice) || choice.protect_public
             ? choice.protection
             : KeyPackageProtection::kPUBLIC_ONLY;
}

auto KeyPackageWritesLegacy(const KeyPackageExportChoice& choice) -> bool {
  // Version 2 knows only the PIN, whose step a package of public keys skips.
  return choice.legacy_format && KeyPackageEffectiveProtection(choice) ==
                                     KeyPackageProtection::kPIN_FILE;
}

auto KeyPackageIncludesGfPipe(const KeyPackageExportChoice& choice) -> bool {
  return choice.for_gfpipe && choice.protection == KeyPackageProtection::kPLAIN;
}

auto KeyPackageRemovesPassphrase(const KeyPackageExportChoice& choice) -> bool {
  return choice.remove_passphrase &&
         choice.protection == KeyPackageProtection::kPLAIN &&
         KeyPackageIncludesPrivate(choice);
}

auto CanUseKeyPackageWithScripts(const KeyPackageExportChoice& choice) -> bool {
  return choice.v5_kept <= 0;
}

auto DescribeKeyPackageScriptsUnavailable(const KeyPackageExportChoice& choice)
    -> QString {
  if (CanUseKeyPackageWithScripts(choice)) return {};
  return choice.v5_kept == 1
             ? QObject::tr(
                   "Not available: 1 key uses the version 5 format, "
                   "which gfpipe cannot read.")
             : QObject::tr(
                   "Not available: %1 keys use the version 5 format, "
                   "which gfpipe cannot read.")
                   .arg(choice.v5_kept);
}

auto DescribeKeyPackageProtectionOption(KeyPackageProtection protection,
                                        bool public_only) -> QString {
  if (public_only) {
    return protection == KeyPackageProtection::kPLAIN
               ? QObject::tr(
                     "Only public keys, so no PIN and no key are needed. "
                     "gfpipe can check signatures and encrypt with them.")
               : QObject::tr(
                     "Only public keys, so no PIN is needed. To import, you "
                     "need just the package.");
  }
  switch (protection) {
    case KeyPackageProtection::kPIN_FILE:
      return QObject::tr(
          "Protected by a PIN. To import, you need the package, its key file "
          "and the PIN.");
    case KeyPackageProtection::kPLAIN:
      return QObject::tr(
          "No PIN. The folder holds a key that opens the package, so keep the "
          "folder private.");
    case KeyPackageProtection::kPUBLIC_ONLY:
      return QObject::tr("Only public keys, so nothing needs to protect it.");
  }
  return {};
}

auto CanIncludePrivateKeys(const KeyPackageExportChoice& choice) -> bool {
  return choice.with_private > 0;
}

auto CanFilterToPrivateKeys(const KeyPackageExportChoice& choice) -> bool {
  return choice.with_private > 0 && choice.with_private < choice.selected;
}

auto KeyPackageExportLayout(const KeyPackageExportChoice& choice,
                            const QString& gfpipe_file_name)
    -> KeyPackageExportFiles {
  if (choice.location.isEmpty() || choice.name.isEmpty()) return {};

  const QDir folder(QDir(choice.location).filePath(choice.name));
  KeyPackageExportFiles files;
  files.folder = folder.path();
  files.package = folder.filePath(choice.name + kKeyPackageExtension);
  switch (KeyPackageEffectiveProtection(choice)) {
    case KeyPackageProtection::kPIN_FILE:
      files.key = folder.filePath(choice.name + kKeyPackageKeyFileExtension);
      break;
    case KeyPackageProtection::kPLAIN:
      files.key = folder.filePath(choice.name + kKeyPackagePlainKeyExtension);
      break;
    case KeyPackageProtection::kPUBLIC_ONLY:
      break;  // nothing opens it, so there is no key file
  }
  if (KeyPackageIncludesGfPipe(choice) && !gfpipe_file_name.isEmpty()) {
    files.gfpipe = folder.filePath(gfpipe_file_name);
  }
  return files;
}

auto KeyPackageExportProblems(KeyPackageExportStep step,
                              const KeyPackageExportChoice& choice)
    -> QList<KeyPackageExportProblem> {
  QList<KeyPackageExportProblem> problems;

  // The pages come in the enum's order; a purpose without a PIN only skips
  // one.
  const auto reached = [step](KeyPackageExportStep page) {
    return static_cast<int>(step) >= static_cast<int>(page);
  };

  if (KeyPackageExportCount(choice) <= 0) {
    problems.append(KeyPackageExportProblem::kNoKeys);
  }
  if (!reached(KeyPackageExportStep::kPurpose)) return problems;

  const auto plain = choice.protection == KeyPackageProtection::kPLAIN;
  if (plain && !CanUseKeyPackageWithScripts(choice)) {
    problems.append(KeyPackageExportProblem::kV5KeysNeedPin);
  }
  if (!reached(KeyPackageExportStep::kPin)) return problems;

  if (KeyPackageEffectiveProtection(choice) ==
          KeyPackageProtection::kPIN_FILE &&
      !choice.pin_acceptable) {
    problems.append(KeyPackageExportProblem::kNoPin);
  }
  if (!reached(KeyPackageExportStep::kSave)) return problems;

  if (choice.location.isEmpty() || choice.name.isEmpty()) {
    problems.append(KeyPackageExportProblem::kNoLocation);
  } else if (!choice.location_writable) {
    problems.append(KeyPackageExportProblem::kLocationNotWritable);
  }
  return problems;
}

auto CanAdvanceKeyPackageExport(KeyPackageExportStep step,
                                const KeyPackageExportChoice& choice) -> bool {
  return KeyPackageExportProblems(step, choice).isEmpty();
}

auto DescribeKeyPackageExportProblem(KeyPackageExportProblem problem)
    -> QString {
  switch (problem) {
    case KeyPackageExportProblem::kNoKeys:
      return QObject::tr("There are no keys to export.");
    case KeyPackageExportProblem::kV5KeysNeedPin:
      return QObject::tr(
          "gfpipe cannot read version 5 keys. Choose to move them to another "
          "device instead.");
    case KeyPackageExportProblem::kNoPin:
      return QObject::tr("Choose a PIN to protect the key file.");
    case KeyPackageExportProblem::kNoLocation:
      return QObject::tr("Choose where to save the folder.");
    case KeyPackageExportProblem::kLocationNotWritable:
      return QObject::tr("This folder cannot be written to. Choose another.");
  }
  return {};
}

auto DescribeKeyPackageContents(const KeyPackageExportChoice& choice)
    -> QString {
  const auto selected =
      choice.selected == 1
          ? QObject::tr("1 key selected")
          : QObject::tr("%1 keys selected").arg(choice.selected);

  if (choice.with_private == 0) {
    return QObject::tr("%1, none with a private key.").arg(selected);
  }
  if (choice.with_private == choice.selected) {
    return choice.selected == 1
               ? QObject::tr("%1, with its private key.").arg(selected)
               : QObject::tr("%1, all with a private key.").arg(selected);
  }
  return QObject::tr("%1, %2 with a private key.")
      .arg(selected)
      .arg(choice.with_private);
}

auto DescribeKeyPackageContentLimits(const KeyPackageExportChoice& choice)
    -> QString {
  if (CanIncludePrivateKeys(choice)) return {};
  return QObject::tr(
      "None of the selected keys has a private key, so only public keys can "
      "be exported.");
}

auto KeyPackageKeyColumns() -> QStringList {
  return {QObject::tr("Name"), QObject::tr("Email"), QObject::tr("Key ID"),
          QObject::tr("Included")};
}

auto BuildKeyPackageKeyRows(const QList<KeyPackageKeyEntry>& keys,
                            const KeyPackageExportChoice& choice)
    -> QList<KeyPackageKeyRow> {
  QList<KeyPackageKeyRow> rows;

  for (const auto& key : keys) {
    KeyPackageKeyRow row{key.name, key.email, key.id, {}, false};
    const auto v5 = key.version == kKeyPackageGfPipeUnreadableKeyVersion;

    if (!KeyPackageKeepsKey(key.has_private, choice)) {
      row.exported = QObject::tr("Left out: no private key");
      row.left_out = true;
    } else if (key.has_private && KeyPackageIncludesPrivate(choice)) {
      row.exported = v5 ? QObject::tr("Public and private (v5)")
                        : QObject::tr("Public and private");
    } else {
      row.exported = v5 ? QObject::tr("Public (v5)") : QObject::tr("Public");
    }

    rows.append(row);
  }

  return rows;
}

auto BuildKeyPackageReviewRows(const KeyPackageExportChoice& choice,
                               const KeyPackageExportFiles& files)
    -> QList<MetaListRow> {
  QList<MetaListRow> rows;

  rows.append({.caption = QObject::tr("Keys"),
               .value = DescribeKeyCount(KeyPackageExportCount(choice))});

  const auto with_private = KeyPackageIncludesPrivate(choice);
  // Not a danger in itself: a private key keeps its passphrase. Removing it
  // is, and that row says so.
  rows.append({.caption = QObject::tr("Private keys"),
               .value = with_private ? QObject::tr("Included")
                                     : QObject::tr("Not included")});

  if (with_private && choice.protection == KeyPackageProtection::kPLAIN) {
    const auto removed = KeyPackageRemovesPassphrase(choice);
    rows.append({.caption = QObject::tr("Passphrases"),
                 .value = removed ? QObject::tr("Removed from the private keys")
                                  : QObject::tr("Kept"),
                 .danger = removed});
  }

  // Never a row that reads as protected when it is not: the rows are built
  // from the choice, not from where the wizard happens to be.
  switch (KeyPackageEffectiveProtection(choice)) {
    case KeyPackageProtection::kPIN_FILE:
      rows.append({.caption = QObject::tr("Protection"),
                   .value = choice.pin_acceptable
                                ? QObject::tr("A PIN")
                                : QObject::tr("No PIN chosen yet"),
                   .danger = !choice.pin_acceptable});
      break;
    case KeyPackageProtection::kPLAIN:
      rows.append({.caption = QObject::tr("Protection"),
                   .value = QObject::tr("A key saved in the folder")});
      break;
    case KeyPackageProtection::kPUBLIC_ONLY:
      rows.append({.caption = QObject::tr("Protection"),
                   .value = QObject::tr("None needed: public keys only")});
      break;
  }

  if (KeyPackageWritesLegacy(choice)) {
    rows.append({.caption = QObject::tr("Format"),
                 .value = QObject::tr("Version 2, for older versions")});
  }

  if (files.folder.isEmpty()) {
    rows.append({.caption = QObject::tr("New folder"),
                 .value = QObject::tr("Not chosen yet"),
                 .dimmed = true});
    return rows;
  }

  rows.append({.caption = QObject::tr("New folder"),
               .value = QDir::toNativeSeparators(files.folder),
               .emphasis = true,
               .path = true});
  rows.append({.caption = QObject::tr("Key package"),
               .value = FileName(files.package),
               .path = true});
  if (!files.key.isEmpty()) {
    rows.append({.caption = QObject::tr("Key file"),
                 .value = FileName(files.key),
                 .path = true});
  }
  if (!files.gfpipe.isEmpty()) {
    rows.append({.caption = QObject::tr("gfpipe"),
                 .value = FileName(files.gfpipe),
                 .path = true});
  }
  return rows;
}

auto BuildKeyPackageExportDoneRows(const KeyPackageExportFiles& files,
                                   bool plain) -> QList<MetaListRow> {
  QList<MetaListRow> rows = {
      {.caption = QObject::tr("Folder"),
       .value = QDir::toNativeSeparators(files.folder),
       .emphasis = true,
       .path = true},
      {.caption = QObject::tr("Key package"),
       .value = FileName(files.package),
       .path = true},
  };
  if (!files.key.isEmpty()) {
    rows.append(
        {.caption = QObject::tr("Key file"),
         .value = FileName(files.key),
         .detail = plain ? QObject::tr("Opens the package. Keep it private.")
                         : QObject::tr("Needed with the PIN to import."),
         .danger = plain,
         .path = true});
  }
  if (!files.gfpipe.isEmpty()) {
    rows.append({.caption = QObject::tr("gfpipe"),
                 .value = FileName(files.gfpipe),
                 .path = true});
  }
  return rows;
}

auto BuildKeyPackageExportDoneNotes(const KeyPackageExportFiles& files,
                                    bool plain) -> KeyPackageExportDoneNotes {
  KeyPackageExportDoneNotes notes;
  const auto with_gfpipe = !files.gfpipe.isEmpty();
  // Public keys only: no key file, and nothing in the folder is secret.
  const auto public_only = files.key.isEmpty();

  if (with_gfpipe) {
    notes.git_command = u"git config --global gpg.program \"%1\""_s.arg(
        QDir::toNativeSeparators(files.gfpipe));
  }
  // Said on its own line: with a plain key, the folder is all it takes.
  if (!public_only && (plain || with_gfpipe)) {
    notes.caution =
        QObject::tr("Anyone who can read this folder can use your keys.");
  }

  if (public_only && with_gfpipe) {
    notes.usage = QObject::tr(
        "Run gfpipe from this folder as you would run gpg, to check "
        "signatures and encrypt. The folder holds public keys only. To check "
        "signed commits with git, run:");
  } else if (public_only) {
    notes.usage = QObject::tr(
        "The package holds public keys only. Share it as it is: it opens "
        "without a PIN.");
  } else if (with_gfpipe) {
    notes.usage = QObject::tr(
        "Run gfpipe from this folder as you would run gpg. To sign with git, "
        "run:");
  } else if (plain) {
    notes.usage = QObject::tr(
        "For a CI secret or the GFPIPE_KEY variable, copy the key.");
  } else {
    notes.usage = QObject::tr(
        "Move the folder to the other device, or send the package and its key "
        "file separately. Tell the PIN another way. Delete the folder once the "
        "keys are imported.");
  }
  return notes;
}

auto DescribeKeyPackageLeftOutKeys(int left_out) -> QString {
  if (left_out <= 0) return {};
  return left_out == 1
             ? QObject::tr(
                   "1 key could not be read, so it was left out of the "
                   "package.")
             : QObject::tr(
                   "%1 keys could not be read, so they were left out of the "
                   "package.")
                   .arg(left_out);
}

auto DescribeKeyPackageProtection(const KeyPackageExportChoice& choice)
    -> QString {
  if (KeyPackageWritesLegacy(choice)) {
    return QObject::tr(
        "The keys are encrypted with a random 256-character passphrase "
        "(XChaCha20-Poly1305). That passphrase is sealed with your PIN "
        "(Argon2id) and written to the key file.");
  }
  switch (KeyPackageEffectiveProtection(choice)) {
    case KeyPackageProtection::kPIN_FILE:
      return QObject::tr(
          "The keys are encrypted with a random key (XChaCha20-Poly1305). "
          "That key is sealed with your PIN (Argon2id) and written to the key "
          "file.");
    case KeyPackageProtection::kPLAIN:
      return QObject::tr(
          "The keys are encrypted with a random key (XChaCha20-Poly1305). "
          "That key is written to the key file as it is.");
    case KeyPackageProtection::kPUBLIC_ONLY:
      return QObject::tr(
          "Public keys are not secret, so anyone can open the package. It is "
          "still sealed (XChaCha20-Poly1305), so a damaged or changed package "
          "is not read.");
  }
  return {};
}

}  // namespace GpgFrontend::UI
