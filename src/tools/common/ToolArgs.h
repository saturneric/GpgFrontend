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

#include <QStringList>
#include <QTextStream>

/**
 * @file ToolArgs.h
 * @brief The flag values the module tools take, read one way.
 *
 * gf_module_keygen links no gf_core, so this stays header-only.
 */

namespace GpgFrontend::Tools {

/// The value after args[i], advancing i. A flag at the end of the line, or
/// one followed directly by another flag, has none: that is reported as
/// "<tool>: <flag> needs a value" and @p missing set, rather than the next
/// flag being taken as the value (which let `--assert-no-native-outside
/// --print-entries` drop the release gate).
inline auto TakeValue(const char* tool, const QStringList& args, int& i,
                      bool& missing, QTextStream& err) -> QString {
  if (i + 1 >= args.size() || args.at(i + 1).startsWith(QLatin1String("--"))) {
    err << tool << ": " << args.at(i) << " needs a value\n";
    missing = true;
    return {};
  }
  return args.at(++i);
}

/// The value of a numeric flag. A malformed one is a refusal: toInt() would
/// turn it into 0, and a descriptor would be signed with an SDK ABI or a
/// security epoch nobody asked for.
inline auto ParseIntFlag(const char* tool, const QString& flag,
                         const QString& text, int minimum, int& out,
                         QTextStream& err) -> bool {
  auto ok = false;
  const auto parsed = text.toInt(&ok);
  if (!ok || parsed < minimum) {
    err << tool << ": " << flag << " needs an integer of at least " << minimum
        << ", got \"" << text << "\"\n";
    return false;
  }
  out = parsed;
  return true;
}

}  // namespace GpgFrontend::Tools
