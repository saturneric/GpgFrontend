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

#include "shell/rules/ProfileNameRules.h"

#include "core/profile/ProfilePackage.h"
#include "core/profile/ProfileRegistry.h"
#include "shell/present/ProfileStatus.h"
#include "shell/rules/KeyExportRules.h"

namespace GpgFrontend::Shell {

auto CheckProfileName(const QString& name, const QStringList& taken)
    -> ProfileNameProblem {
  const auto trimmed = name.trimmed();
  if (trimmed.isEmpty()) return ProfileNameProblem::kEmpty;
  if (trimmed.size() > kMaxProfileNameLength) {
    return ProfileNameProblem::kTooLong;
  }
  // The names already taken are compared as they would be entered.
  const auto clash = std::any_of(
      taken.cbegin(), taken.cend(), [&trimmed](const QString& other) {
        return other.trimmed().compare(trimmed, Qt::CaseInsensitive) == 0;
      });
  if (clash) return ProfileNameProblem::kTaken;
  return ProfileNameProblem::kNone;
}

auto FreeProfileName(const QString& name, const QStringList& taken) -> QString {
  const auto wanted = name.trimmed();
  if (wanted.isEmpty()) return {};
  // Cut to leave room for what follows it, then trimmed again: a cut that
  // ends in a space would read as a different name.
  const auto fitted = [&wanted](const QString& suffix) {
    return wanted.left(kMaxProfileNameLength - suffix.size()).trimmed() +
           suffix;
  };
  if (const auto plain = fitted({});
      CheckProfileName(plain, taken) == ProfileNameProblem::kNone) {
    return plain;
  }
  for (int n = 2;; ++n) {
    const auto candidate = fitted(QStringLiteral(" (%1)").arg(n));
    if (CheckProfileName(candidate, taken) == ProfileNameProblem::kNone) {
      return candidate;
    }
  }
}

auto DescribeProfileNameProblem(ProfileNameProblem problem) -> QString {
  // The desktop's words, in their QObject context, which the phone had too.
  switch (problem) {
    case ProfileNameProblem::kTooLong:
      return QObject::tr("Use at most %1 characters.")
          .arg(kMaxProfileNameLength);
    case ProfileNameProblem::kTaken:
      return QObject::tr("A profile with this name already exists.");
    case ProfileNameProblem::kEmpty:
    case ProfileNameProblem::kNone:
      return {};
  }
  return {};
}

auto TakenProfileNames(const ProfileRegistryData& registry) -> QStringList {
  QStringList taken;
  for (const auto& entry : registry.profiles) {
    if (const auto name = entry.name.trimmed(); !name.isEmpty()) {
      taken << name;
    }
    // Shown under its kind, translated, whatever its entry is called.
    if (entry.kind == ProfileKind::kINSTALLED_ROOT ||
        entry.kind == ProfileKind::kPORTABLE_ROOT) {
      taken << ProfileKindName(entry.kind);
    }
  }
  taken.removeDuplicates();
  return taken;
}

auto ProfilePackageFileName(const QString& display_name) -> QString {
  // Sanitised: the name is the user's, and a '/' or a reserved name in it
  // would point the suggestion at another folder or at nothing.
  auto stem = SanitiseFileNameField(
      display_name.simplified().replace(' ', '-').toLower());
  if (stem.isEmpty()) stem = QStringLiteral("profile");
  return stem + QLatin1StringView(kProfilePackageExtension);
}

auto ProfilePackageSaveTargetFor(const QString& chosen)
    -> ProfilePackageSaveTarget {
  const QLatin1StringView extension(kProfilePackageExtension);
  ProfilePackageSaveTarget target;
  if (chosen.endsWith(extension, Qt::CaseInsensitive)) {
    target.path = chosen;  // the dialog asked about this very name
    return target;
  }
  target.path = chosen + extension;
  target.unasked_replace = QFileInfo::exists(target.path);
  return target;
}

}  // namespace GpgFrontend::Shell
