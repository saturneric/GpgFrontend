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

#include "shell/rules/KeyPackageImportRules.h"

#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/utils/MemoryUtils.h"
#include "shell/rules/FileNameRules.h"

namespace GpgFrontend::Shell {

namespace {

/// The package path without its extension, for the files beside it.
auto PackageBase(const QString& package_path) -> QString {
  auto base = package_path;
  if (base.endsWith(kKeyPackageExtension, Qt::CaseInsensitive)) {
    base.chop(static_cast<int>(qstrlen(kKeyPackageExtension)));
  }
  return base;
}

/// Its header says it is a key package, readable here or not.
auto IsPackage(const KeyPackageInfo& info) -> bool {
  return info.version > 0 || info.too_new || info.damaged;
}

}  // namespace

auto KeyPackageImportStepTitle(KeyPackageImportStep step) -> QString {
  switch (step) {
    case KeyPackageImportStep::kFiles:
      return QObject::tr("Files");
    case KeyPackageImportStep::kUnlock:
      return QObject::tr("Unlock");
    case KeyPackageImportStep::kKeys:
      return QObject::tr("Keys");
  }
  return {};
}

auto KeyPackageImportKeyFileFor(const QString& package_path) -> QString {
  if (package_path.isEmpty()) return {};
  return PackageBase(package_path) + kKeyPackageKeyFileExtension;
}

auto KeyPackageImportPlainKeyFileFor(const QString& package_path) -> QString {
  if (package_path.isEmpty()) return {};
  return PackageBase(package_path) + kKeyPackagePlainKeyExtension;
}

auto KeyPackageTooLargeToImport(qint64 bytes) -> bool {
  return bytes > kMaxKeyPackageBytes;
}

auto KeyPackageImportProblems(KeyPackageImportStep step,
                              const KeyPackageImportChoice& choice)
    -> QList<KeyPackageImportProblem> {
  QList<KeyPackageImportProblem> problems;

  const auto& package = choice.package;
  if (package.path.isEmpty()) {
    problems.append(KeyPackageImportProblem::kNoPackage);
  } else if (!package.is_file || !package.readable) {
    problems.append(KeyPackageImportProblem::kPackageUnreadable);
  } else if (KeyPackageTooLargeToImport(package.bytes)) {
    problems.append(KeyPackageImportProblem::kPackageTooLarge);
  } else if (choice.package_too_new) {
    // Nothing else about it can be trusted: not even which key file it needs.
    problems.append(KeyPackageImportProblem::kPackageTooNew);
    return problems;
  } else if (choice.package_damaged) {
    // Its header is unreadable: no PIN or key will open it.
    problems.append(KeyPackageImportProblem::kPackageDamaged);
    return problems;
  }

  const auto& key_file = choice.key_file;
  if (choice.needs_key_file) {
    if (key_file.path.isEmpty()) {
      problems.append(KeyPackageImportProblem::kNoKeyFile);
    } else if (!key_file.is_file || !key_file.readable) {
      problems.append(KeyPackageImportProblem::kKeyFileUnreadable);
    } else if (key_file.bytes > kMaxKeyPackageKeyFileBytes) {
      problems.append(KeyPackageImportProblem::kKeyFileTooLarge);
    }

    if (!package.path.isEmpty() && !key_file.path.isEmpty() &&
        FileIdentityKey(package.path) == FileIdentityKey(key_file.path)) {
      problems.append(KeyPackageImportProblem::kSameFile);
    }
  }
  if (step == KeyPackageImportStep::kFiles) return problems;

  // A PIN, or a version 3 package's plain key; nothing for public keys only.
  if (choice.needs_unlock && !choice.pin_entered) {
    problems.append(KeyPackageImportProblem::kNoPin);
  }
  if (step == KeyPackageImportStep::kUnlock) return problems;

  if (choice.keys_selected <= 0) {
    problems.append(KeyPackageImportProblem::kNoKeysSelected);
  }
  return problems;
}

auto CanAdvanceKeyPackageImport(KeyPackageImportStep step,
                                const KeyPackageImportChoice& choice) -> bool {
  return KeyPackageImportProblems(step, choice).isEmpty();
}

auto DescribeKeyPackageImportProblem(KeyPackageImportProblem problem)
    -> QString {
  switch (problem) {
    case KeyPackageImportProblem::kNoPackage:
      return QObject::tr("Choose the key package to import.");
    case KeyPackageImportProblem::kPackageUnreadable:
      return QObject::tr(
          "The key package cannot be read. Make sure it is a regular file you "
          "can open.");
    case KeyPackageImportProblem::kPackageTooLarge:
      return QObject::tr("This file is too large to be a key package.");
    case KeyPackageImportProblem::kPackageTooNew:
      return QObject::tr(
          "This key package was made by a newer version of GpgFrontend. "
          "Update GpgFrontend to import it.");
    case KeyPackageImportProblem::kPackageDamaged:
      return QObject::tr(
          "This key package is damaged: its header cannot be read, so it "
          "cannot be opened.");
    case KeyPackageImportProblem::kNoKeyFile:
      return QObject::tr("Choose the key file that came with the package.");
    case KeyPackageImportProblem::kKeyFileUnreadable:
      return QObject::tr(
          "The key file cannot be read. Make sure it is a regular file you can "
          "open.");
    case KeyPackageImportProblem::kKeyFileTooLarge:
      return QObject::tr("This file is too large to be a key file.");
    case KeyPackageImportProblem::kSameFile:
      return QObject::tr(
          "The key package and the key file are the same file. Choose the key "
          "file that came with the package.");
    case KeyPackageImportProblem::kNoPin:
      return QObject::tr("Enter the PIN that protects the key file.");
    case KeyPackageImportProblem::kNoKeysSelected:
      return QObject::tr("Tick at least one key to import.");
  }
  return {};
}

auto DescribeKeyPackageImportError(const QString& error)
    -> KeyPackageImportFailure {
  // The operator's own strings, stage by stage (KeyPackageOperator.h).
  // Matched exactly: anything else falls through to the generic message
  // rather than to a wrong one.
  if (error == QLatin1String(kKeyPackageKeyFileDecryptError)) {
    return {QObject::tr("The PIN is wrong, or this key file belongs to another "
                        "package. Check both and try again."),
            true};
  }
  if (error == QLatin1String(kKeyPackageDecryptError)) {
    return {QObject::tr("The key file opened, but it does not belong to this "
                        "package. Choose the key file exported with it."),
            false};
  }
  if (error == QLatin1String(kKeyPackageReadError)) {
    return {QObject::tr("The key package could not be read."), false};
  }
  if (error == QLatin1String(kKeyPackageKeyFileReadError)) {
    return {QObject::tr("The key file could not be read."), false};
  }
  if (error == QLatin1String(kKeyPackageNoSelectedKeyError)) {
    return {QObject::tr("None of the ticked keys could be read from the "
                        "package."),
            false};
  }
  if (error == QLatin1String(kKeyPackageDamagedError)) {
    return {QObject::tr("This key package is damaged: its header cannot be "
                        "read, so it cannot be opened."),
            false};
  }
  if (error == QLatin1String(kKeyPackageContentDamagedError)) {
    return {QObject::tr("This key package is damaged: it opened, but some of "
                        "its content cannot be read."),
            false};
  }
  if (error == QLatin1String(kKeyPackageKeysUnreadableError)) {
    return {QObject::tr("The package opened, but none of its keys could be "
                        "read."),
            false};
  }
  if (error == QLatin1String(kKeyPackageHoldsNoKeysError)) {
    return {QObject::tr("The package opened, but it holds no keys."), false};
  }
  if (error == QLatin1String(kKeyPackageImportKeysError)) {
    return {QObject::tr("The package opened, but its keys could not be "
                        "imported into this key database."),
            false};
  }
  return {QObject::tr("The key package could not be imported."), false};
}

auto KeyPackageImportKeyColumns() -> QStringList {
  return {QObject::tr("Name"), QObject::tr("Email"), QObject::tr("Key ID"),
          QObject::tr("Status")};
}

auto BuildKeyPackageImportKeyRows(const QList<KeyPackageImportKey>& keys)
    -> QList<KeyPackageImportKeyRow> {
  QList<KeyPackageImportKeyRow> rows;

  for (const auto& found : keys) {
    const auto& key = found.key;
    KeyPackageImportKeyRow row;
    row.name = key.name;
    row.email = key.email;
    row.id = key.key_id;

    if (!found.present) {
      row.status = key.has_secret ? QObject::tr("New, with private key")
                                  : QObject::tr("New");
    } else if (key.has_secret && !found.present_private) {
      row.status = QObject::tr("Adds the private key");
    } else {
      // Still offered: importing it again may bring newer signatures or
      // user IDs.
      row.status = QObject::tr("Already here");
      row.already_present = true;
    }

    rows.append(row);
  }

  return rows;
}

auto DescribeKeyPackageUnreadableKeys(int expected, int listed) -> QString {
  const auto missing = expected - listed;
  if (missing <= 0) return {};
  // Spelled out per number instead of a "%n key(s)" plural: without a
  // translator loaded Qt keeps the literal "(s)".
  return missing == 1
             ? QObject::tr(
                   "1 key in this package could not be read, so it is not "
                   "listed.")
             : QObject::tr(
                   "%1 keys in this package could not be read, so they are "
                   "not listed.")
                   .arg(missing);
}

auto DescribeKeyPackageImportSelection(int selected, int total) -> QString {
  // Spelled out per number instead of a "%n key(s)" plural: without a
  // translator loaded Qt keeps the literal "(s)".
  if (total == 1) {
    return selected == 1 ? QObject::tr("The package holds 1 key; it is ticked.")
                         : QObject::tr(
                               "The package holds 1 key; it is not "
                               "ticked.");
  }
  return QObject::tr("%1 of %2 keys ticked.").arg(selected).arg(total);
}

auto KeyPackageNeedsKeyFile(const KeyPackageInfo& info) -> bool {
  // A version newer than 3 that this reader still reads keeps its own number.
  return !info.IsVersion3OrLater() ||
         info.protection == KeyPackageProtection::kPIN_FILE;
}

auto KeyPackageImportAsksForKey(const KeyPackageInfo& info,
                                bool plain_key_file_found) -> bool {
  if (!info.NeedsKey()) return false;
  return KeyPackageNeedsKeyFile(info) || !plain_key_file_found;
}

auto KeyPackageImportStepCount(bool needs_unlock) -> int {
  return needs_unlock ? kKeyPackageImportStepCount
                      : kKeyPackageImportStepCount - 1;
}

auto KeyPackageImportStepNumber(KeyPackageImportStep step, bool needs_unlock)
    -> int {
  if (!needs_unlock && step == KeyPackageImportStep::kKeys) return 1;
  return static_cast<int>(step);
}

auto NextKeyPackageImportStep(KeyPackageImportStep step, bool needs_unlock)
    -> std::optional<KeyPackageImportStep> {
  switch (step) {
    case KeyPackageImportStep::kFiles:
      return needs_unlock ? KeyPackageImportStep::kUnlock
                          : KeyPackageImportStep::kKeys;
    case KeyPackageImportStep::kUnlock:
      return KeyPackageImportStep::kKeys;
    case KeyPackageImportStep::kKeys:
      return std::nullopt;
  }
  return std::nullopt;
}

auto ResolveKeyPackageImportKeys(int channel, const QList<KeyPackageKey>& keys)
    -> QList<KeyPackageImportKey> {
  auto& repository = GpgKeyRepository::GetInstance(channel);
  QList<KeyPackageImportKey> found;
  for (const auto& key : keys) {
    KeyPackageImportKey entry;
    entry.key = key;
    const auto local = repository.GetKeyPtr(key.fpr);
    entry.present = local != nullptr && local->IsGood();
    entry.present_private = entry.present && local->IsPrivateKey();
    found.append(entry);
  }
  return found;
}

auto KeyPackageOpenerFor(const KeyPackageInfo& info) -> KeyPackageOpener {
  if (!info.NeedsKey()) return KeyPackageOpener::kNothing;
  return KeyPackageNeedsKeyFile(info) ? KeyPackageOpener::kKeyFile
                                      : KeyPackageOpener::kPlainKey;
}

auto OpenKeyPackageForImport(int channel, const KeyPackageOpenRequest& request)
    -> std::tuple<QString, GFBuffer> {
  switch (KeyPackageOpenerFor(request.info)) {
    case KeyPackageOpener::kNothing:
      return KeyPackageOperator::OpenPublicKeyPackage(request.package_path);
    case KeyPackageOpener::kPlainKey:
      return KeyPackageOperator::OpenKeyPackageWithSecret(request.package_path,
                                                          request.secret);
    case KeyPackageOpener::kKeyFile:
      break;
  }
  return KeyPackageOperator::GetInstance(channel).OpenKeyPackage(
      request.package_path, request.key_path, request.secret);
}

auto ClassifyKeyPackageOpen(int channel, const KeyPackageInfo& info,
                            const QString& error, const GFBuffer& key_data)
    -> KeyPackageOpenOutcome {
  KeyPackageOpenOutcome outcome;

  if (!error.isEmpty()) {
    outcome.error = error;
    // Nothing was typed for a package of public keys only, so nothing typed
    // can be wrong.
    outcome.verdict =
        info.NeedsKey() && DescribeKeyPackageImportError(error).retry_pin
            ? KeyPackageOpenVerdict::kWrongSecret
            : KeyPackageOpenVerdict::kFailed;
    return outcome;
  }

  const auto keys = KeyPackageOperator::ListKeyPackageKeys(key_data);
  // How many the header says are inside; only version 3 says.
  const auto expected = info.IsVersion3OrLater() ? info.key_count : 0;
  if (keys.isEmpty()) {
    // The package holds no keys, or none that can be read.
    outcome.error =
        QString::fromLatin1(expected > 0 ? kKeyPackageKeysUnreadableError
                                         : kKeyPackageHoldsNoKeysError);
    return outcome;
  }

  outcome.verdict = KeyPackageOpenVerdict::kOpened;
  outcome.key_data = key_data;
  // What this key database already holds of each, so each row can say what
  // importing it would change.
  outcome.keys = ResolveKeyPackageImportKeys(channel, keys);
  outcome.unreadable =
      DescribeKeyPackageUnreadableKeys(expected, static_cast<int>(keys.size()));
  outcome.unprotected = info.IsVersion3OrLater() && info.secrets_unprotected;
  return outcome;
}

auto ReadKeyPackagePlainKey(const QString& path) -> GFBuffer {
  QFile file(path);
  if (!file.open(QIODevice::ReadOnly)) return {};
  if (file.size() > kMaxKeyPackageKeyFileBytes) return {};

  auto bytes = file.read(kMaxKeyPackageKeyFileBytes);
  // Trimmed in place, so no second copy of the key is left behind.
  const auto is_space = [](char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
  };
  qsizetype begin = 0;
  qsizetype end = bytes.size();
  while (begin < end && is_space(bytes.at(begin))) ++begin;
  while (end > begin && is_space(bytes.at(end - 1))) --end;
  GFBuffer secret(bytes.constData() + begin, static_cast<size_t>(end - begin));
  WipeByteArray(bytes);
  return secret;
}

auto IsKeyPackagePlainKeyText(QStringView text) -> bool {
  // As the engine's parse_plain_key() reads it.
  static const QRegularExpression kShape(
      QStringLiteral("^(gfkp3:)?[0-9A-Fa-f]{64}$"));
  return kShape.matchView(text.trimmed()).hasMatch();
}

auto DescribeKeyPackagePlainKeyShape() -> QString {
  return QObject::tr(
      "This is not a key package key. It starts with gfkp3: and has 64 more "
      "letters and digits.");
}

auto SortKeyPackagePicks(const QList<KeyPackagePick>& picks,
                         const std::optional<KeyPackageInfo>& chosen)
    -> KeyPackagePickResult {
  KeyPackagePickResult result;

  QList<int> packages;
  QList<int> key_files;
  QList<int> plain_keys;
  QList<int> others;
  for (int i = 0; i < picks.size(); ++i) {
    const auto& pick = picks.at(i);
    // The name first: a version 2 key file is the same kind of container as
    // a version 2 package, so its header alone would call it one.
    if (pick.name.endsWith(kKeyPackageExtension, Qt::CaseInsensitive)) {
      packages.append(i);
    } else if (pick.name.endsWith(kKeyPackageKeyFileExtension,
                                  Qt::CaseInsensitive)) {
      key_files.append(i);
    } else if (pick.name.endsWith(kKeyPackagePlainKeyExtension,
                                  Qt::CaseInsensitive)) {
      plain_keys.append(i);
    } else if (IsPackage(pick.info)) {
      packages.append(i);
    } else {
      others.append(i);
    }
  }

  if (packages.size() > 1) {
    result.problem = KeyPackagePickProblem::kSeveralPackages;
    return result;
  }

  KeyPackageInfo info;
  if (packages.size() == 1) {
    result.package = packages.front();
    info = picks.at(result.package).info;
  } else if (chosen.has_value()) {
    info = *chosen;
  } else {
    result.problem = KeyPackagePickProblem::kNoPackage;
    return result;
  }

  // Nothing about a package this reader cannot read says what opens it, and
  // one of public keys only needs nothing.
  if (info.too_new || info.damaged || !info.NeedsKey()) return result;

  // The key the package needs: one named so, or else the one file left over.
  const auto needs_key_file = KeyPackageNeedsKeyFile(info);
  const auto& named = needs_key_file ? key_files : plain_keys;
  const auto& candidates = !named.isEmpty() ? named : others;
  if (candidates.size() > 1) {
    result.problem = KeyPackagePickProblem::kSeveralKeyFiles;
    return result;
  }
  if (candidates.size() == 1) {
    (needs_key_file ? result.key_file : result.plain_key) = candidates.front();
  }
  return result;
}

}  // namespace GpgFrontend::Shell
