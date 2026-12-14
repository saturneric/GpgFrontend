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

#include "shell/rules/KeyDatabaseNames.h"

#include "core/model/KeyDatabaseInfo.h"
#include "core/utils/FilesystemUtils.h"
#include "core/utils/GpgUtils.h"

namespace GpgFrontend {

namespace {

/// Only kKeyDatabaseNamePattern's characters.
auto MatchesKeyDatabaseNamePattern(const QString& name) -> bool {
  static const QRegularExpression kAllowed(
      QStringLiteral("^%1$").arg(QLatin1StringView(kKeyDatabaseNamePattern)));
  return kAllowed.match(name).hasMatch();
}

}  // namespace

auto IsKeyDatabaseNameText(const QString& name) -> bool {
  // A name Windows keeps for a device ("CON", "nul.txt") cannot be a folder
  // there; ManagedKeyDatabasePath() would refuse it later without a word.
  return MatchesKeyDatabaseNamePattern(name) &&
         !IsOSReservedFileName(name.trimmed());
}

auto CheckKeyDatabaseName(const QString& name,
                          const QList<KeyDatabaseInfo>& others)
    -> KeyDatabaseNameProblem {
  const auto trimmed = name.trimmed();
  if (trimmed.isEmpty()) return KeyDatabaseNameProblem::kEmpty;
  if (!MatchesKeyDatabaseNamePattern(trimmed)) {
    return KeyDatabaseNameProblem::kInvalidText;
  }
  if (IsOSReservedFileName(trimmed)) return KeyDatabaseNameProblem::kDeviceName;
  if (IsReservedKeyDatabaseName(trimmed)) {
    return KeyDatabaseNameProblem::kReserved;
  }
  if (IsKeyDatabaseNameTaken(trimmed, others)) {
    return KeyDatabaseNameProblem::kTaken;
  }
  return KeyDatabaseNameProblem::kNone;
}

auto DescribeKeyDatabaseNameProblem(KeyDatabaseNameProblem problem) -> QString {
  // The phone's words, which were first; their context keeps their
  // translations. Spelled out at each call: lupdate drops a constant one.
  switch (problem) {
    case KeyDatabaseNameProblem::kNone:
      return {};
    case KeyDatabaseNameProblem::kEmpty:
      return QCoreApplication::translate(
          "GpgFrontend::Mobile::KeyDatabasesController",
          "Give the key database a name.");
    case KeyDatabaseNameProblem::kInvalidText:
      return QCoreApplication::translate(
          "GpgFrontend::Mobile::KeyDatabasesController",
          "Use only letters A to Z, digits, spaces, \"-\" and \"_\".");
    case KeyDatabaseNameProblem::kDeviceName:
      return QCoreApplication::translate(
          "GpgFrontend::Mobile::KeyDatabasesController",
          "Windows keeps this name for a device, so no folder can have it. "
          "Choose another name.");
    case KeyDatabaseNameProblem::kReserved:
      return QCoreApplication::translate(
          "GpgFrontend::Mobile::KeyDatabasesController",
          "This name is reserved for the built-in key database.");
    case KeyDatabaseNameProblem::kTaken:
      return QCoreApplication::translate(
          "GpgFrontend::Mobile::KeyDatabasesController",
          "A key database with this name already exists.");
  }
  return {};
}

auto IsKeyDatabaseNameTaken(const QString& name,
                            const QList<KeyDatabaseInfo>& infos) -> bool {
  const auto trimmed = name.trimmed();
  return std::any_of(
      infos.cbegin(), infos.cend(), [&trimmed](const KeyDatabaseInfo& info) {
        return info.name.compare(trimmed, Qt::CaseInsensitive) == 0 ||
               KeyDatabaseDisplayName(info.id, info.name)
                       .compare(trimmed, Qt::CaseInsensitive) == 0;
      });
}

auto SuggestKeyDatabaseName(const QString& prefix,
                            const QList<KeyDatabaseInfo>& infos,
                            const QString& app_data_path) -> QString {
  // The first unused number, rather than one more than the count: after the
  // first of two is removed, the count names the one that is left.
  for (int n = 1;; ++n) {
    const auto candidate = u"%1 %2"_s.arg(prefix).arg(n);
    if (IsKeyDatabaseNameTaken(candidate, infos)) continue;
    if (!app_data_path.isEmpty() &&
        QFileInfo::exists(ManagedKeyDatabasePath(app_data_path, candidate))) {
      continue;
    }
    return candidate;
  }
}

}  // namespace GpgFrontend
