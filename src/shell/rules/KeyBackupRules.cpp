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

#include "shell/rules/KeyBackupRules.h"

#include "core/function/openpgp/KeyImportExportOperation.h"
#include "core/function/openpgp/MessageCryptoOperation.h"
#include "core/model/DataObject.h"
#include "core/model/GpgDecryptResult.h"
#include "core/utils/RustUtils.h"

namespace GpgFrontend::Shell {

namespace {

// Every translate() below spells its context out: lupdate is a static parser
// and does not read a constant.

/// OpenKeychain's backup code: nine groups of four digits.
constexpr int kCodeGroups = 9;
constexpr int kCodeGroupDigits = 4;
constexpr int kCodeDigits = kCodeGroups * kCodeGroupDigits;

/// The armor headers of the first armored message in @p data, as name and
/// value: the lines after its BEGIN line, up to the first empty one.
auto ArmorHeaders(const GFBuffer& data)
    -> QList<QPair<QByteArray, QByteArray>> {
  // Still encrypted: an ordinary copy holds nothing secret.
  const auto text = data.ConvertToQByteArray();
  const auto begin = text.indexOf("-----BEGIN PGP MESSAGE-----");
  if (begin < 0) return {};

  QList<QPair<QByteArray, QByteArray>> headers;
  const auto lines = text.mid(begin).split('\n');
  for (qsizetype i = 1; i < lines.size(); ++i) {
    const auto line = lines[i].trimmed();
    const auto colon = line.indexOf(':');
    if (line.isEmpty() || colon <= 0) break;
    headers.append({line.left(colon).trimmed(), line.mid(colon + 1).trimmed()});
  }
  return headers;
}

auto IsHeader(const QByteArray& name, const char* wanted) -> bool {
  return name.compare(wanted, Qt::CaseInsensitive) == 0;
}

auto IsCodeSeparator(char c) -> bool {
  return c == '-' || c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

}  // namespace

auto ReadKeyBackup(const GFBuffer& data) -> std::optional<KeyBackup> {
  if (!IsPasswordOnlyMessage(data)) return std::nullopt;

  KeyBackup backup;
  for (const auto& [name, value] : ArmorHeaders(data)) {
    if (IsHeader(name, "Passphrase-Format")) {
      backup.numeric_9x4 =
          value.compare("numeric9x4", Qt::CaseInsensitive) == 0;
    } else if (IsHeader(name, "Passphrase-Begin")) {
      // A reminder shown to the person: digits only, and only a few.
      const auto digits = QString::fromLatin1(value).left(kCodeGroupDigits);
      if (!digits.isEmpty() &&
          std::all_of(digits.begin(), digits.end(),
                      [](QChar c) { return c.isDigit(); })) {
        backup.code_begins = digits;
      }
    }
  }
  return backup;
}

auto NormalizeKeyBackupCode(const KeyBackup& backup, const GFBuffer& typed)
    -> GFBuffer {
  // A copy of its own whichever way it goes: the caller wipes the result, and
  // Zeroize() reaches through every share, so a share of `typed` would wipe
  // the caller's buffer too.
  if (!backup.numeric_9x4) return typed.Detached();

  std::array<char, kCodeDigits> digits{};
  int count = 0;
  bool usable = true;
  for (size_t i = 0; i < typed.Size() && usable; ++i) {
    const char c = typed.Data()[i];
    if (c >= '0' && c <= '9') {
      usable = count < kCodeDigits;
      if (usable) digits.at(count++) = c;
    } else {
      usable = IsCodeSeparator(c);
    }
  }

  GFBuffer code;
  if (usable && count == kCodeDigits) {
    for (int group = 0; group < kCodeGroups; ++group) {
      if (group > 0) code.Append("-", 1);
      code.Append(digits.data() + (group * kCodeGroupDigits), kCodeGroupDigits);
    }
  } else {
    code = typed.Detached();
  }
  std::fill(digits.begin(), digits.end(), '\0');
  return code;
}

auto ImportKeyBackup(int channel, const KeyBackup& backup, const GFBuffer& data,
                     const GFBuffer& code) -> KeyBackupImport {
  auto password = NormalizeKeyBackupCode(backup, code);
  auto [err, opened] =
      MessageCryptoOperation::GetInstance(channel).DecryptSymmetricSync(
          data, password);
  password.Zeroize();

  // A wrong code is what fails here in practice: the backup was recognised
  // as a password-only message before it was opened.
  if (!err.Ok() || opened == nullptr ||
      !opened->Check<GpgDecryptResult, GFBuffer>()) {
    return {.problem = KeyBackupProblem::kWrongCode};
  }

  auto keys = ExtractParams<GFBuffer>(opened, 1);
  auto info = KeyImportExportOperation::GetInstance(channel).ImportKey(keys);
  keys.Zeroize();

  if (info == nullptr || info->considered == 0) {
    return {.problem = KeyBackupProblem::kNoKeys};
  }
  return {.problem = KeyBackupProblem::kNone, .info = info};
}

auto KeyBackupCodePrompt(const KeyBackup& backup) -> KeyBackupText {
  KeyBackupText words;
  words.title = QCoreApplication::translate("GpgFrontend::Shell::KeyBackup",
                                            "Key Backup");
  if (!backup.numeric_9x4) {
    words.text = QCoreApplication::translate(
        "GpgFrontend::Shell::KeyBackup",
        "These keys are encrypted with a password. Enter it to import them.");
    return words;
  }
  words.text = backup.code_begins.isEmpty()
                   ? QCoreApplication::translate(
                         "GpgFrontend::Shell::KeyBackup",
                         "Enter the backup code: nine groups of four digits, "
                         "shown when the backup was made.")
                   : QCoreApplication::translate(
                         "GpgFrontend::Shell::KeyBackup",
                         "Enter the backup code: nine groups of four digits, "
                         "shown when the backup was made. It begins with %1.")
                         .arg(backup.code_begins);
  return words;
}

auto DescribeKeyBackupProblem(KeyBackupProblem problem) -> KeyBackupText {
  switch (problem) {
    case KeyBackupProblem::kNone:
      return {};
    case KeyBackupProblem::kWrongCode:
      return {
          QCoreApplication::translate("GpgFrontend::Shell::KeyBackup",
                                      "Wrong Backup Code"),
          QCoreApplication::translate(
              "GpgFrontend::Shell::KeyBackup",
              "The code did not open this backup. Check it and try again."),
      };
    case KeyBackupProblem::kNoKeys:
      return {
          QCoreApplication::translate("GpgFrontend::Shell::KeyBackup",
                                      "No Keys in Backup"),
          QCoreApplication::translate(
              "GpgFrontend::Shell::KeyBackup",
              "The backup opened, but it holds no key to import."),
      };
  }
  return {};
}

}  // namespace GpgFrontend::Shell
