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

#include <GFSDKBuffer.h>
#include <GFSDKContext.h>

#include <QMap>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <cstring>
#include <string>
#include <type_traits>

#include "GFModuleMemory.h"

/**
 * @file GFModuleConvert.h
 * @brief Formatting, and moving plain values across the C boundary.
 *
 * What remains after the event transport moved into gf_module_runtime: the
 * conversions a module still performs itself, because it still calls SDK
 * entry points directly. The ownership rules are in GFModuleMemory.h.
 *
 * Event parameters are NOT converted here any more. The runtime hands a module
 * a GFEvent, so the wire is no longer a module author's problem -- which is
 * what let the metadata-array conversion go entirely, along with the four
 * event/param converters.
 */

// ---------------------------------------------------------------- formatting

/// One argument as the text a single `QString::arg()` would put in its place.
inline auto FormatArgText(const std::string& arg) -> QString {
  return QString::fromStdString(arg);
}

inline auto FormatArgText(const QString& arg) -> QString { return arg; }

template <typename T>
auto FormatArgText(T arg) -> QString {
  return QStringLiteral("%1").arg(arg);
}

/**
 * @brief Qt-style `%1`/`%2` substitution. NOTE: `%1`, not printf's `%s`.
 *
 * Every argument is turned into text first and substituted in ONE pass.
 * Chained `arg()` calls also scanned the text already substituted, so a
 * value holding `%2` -- a percent-encoded URL, a server's error text -- had
 * the next argument spliced into it.
 */
template <typename... Args>
auto FormatString(const QString& format, Args... args) -> QString {
  if constexpr (sizeof...(Args) == 0) {
    return format;
  } else {
    return format.arg(FormatArgText(args)...);
  }
}
