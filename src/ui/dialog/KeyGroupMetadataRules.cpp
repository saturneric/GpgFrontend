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

#include "KeyGroupMetadataRules.h"

namespace GpgFrontend::UI {

// The translate() context below is spelled out at every call site on purpose.
// lupdate is a static parser: hoisting it into a constant silently drops every
// string here from the .ts files, with no warning and no compile error.

auto DescribeKeyGroupMembership(int direct, int nested, int missing)
    -> QString {
  if (direct <= 0 && nested <= 0 && missing <= 0) {
    return QCoreApplication::translate("GpgFrontend::UI::KeyGroupMetadataRules",
                                       "This group is empty.");
  }

  // Plural forms: the English catalog, always installed beneath the chosen
  // one, spells them out, so no "(s)" is ever shown. Each count is a plain
  // variable: lupdate skips the whole file when one is a function call.
  QStringList parts;

  const auto keys = qMax(0, direct);
  parts << QCoreApplication::translate("GpgFrontend::UI::KeyGroupMetadataRules",
                                       "%n key(s)", nullptr, keys);

  if (nested > 0) {
    parts << QCoreApplication::translate(
        "GpgFrontend::UI::KeyGroupMetadataRules", "%n nested group(s)", nullptr,
        nested);
  }

  const auto joiner = QCoreApplication::translate(
      "GpgFrontend::UI::KeyGroupMetadataRules", " and ");
  const auto summary = parts.join(joiner);

  auto ret = QCoreApplication::translate(
                 "GpgFrontend::UI::KeyGroupMetadataRules", "Contains %1.")
                 .arg(summary);

  if (missing > 0) {
    ret += " " + QCoreApplication::translate(
                     "GpgFrontend::UI::KeyGroupMetadataRules",
                     "%n member(s) are no longer in your keyring.", nullptr,
                     missing);
  }

  return ret;
}

auto DescribeKeyGroupCreation(int keys) -> QString {
  const auto count = qMax(0, keys);

  return QCoreApplication::translate(
      "GpgFrontend::UI::KeyGroupMetadataRules",
      "%n checked key(s) will be added to this group.", nullptr, count);
}

}  // namespace GpgFrontend::UI
