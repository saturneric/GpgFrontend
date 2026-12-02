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

}  // namespace GpgFrontend::Shell
