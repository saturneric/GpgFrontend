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

#include "GFShellExport.h"

namespace GpgFrontend {

// How long a new key or subkey lives, as the key generation profiles and
// dialogs spell it: a preset id ("2y", "forever") or "<N>d" / "<N>t".

/// The validity a new key or subkey is offered first, as a preset id.
inline constexpr QLatin1StringView kDefaultKeyValidity{"2y"};

/// The validity choices offered, in order. "custom" is not among them.
auto GF_SHELL_EXPORT KeyGenValidityPresets() -> QStringList;

/**
 * @brief Whether a validity string means the key never expires.
 */
auto GF_SHELL_EXPORT IsNeverExpiringValidity(const QString& validity) -> bool;

/**
 * @brief When a key given @p validity from @p now expires.
 *
 * Understands the presets and the "<N>d" (days) and "<N>t" (seconds) forms.
 * Anything else means two years. A never-expiring validity gives a date a
 * century away, which is only a placeholder: the caller marks the key as not
 * expiring.
 */
auto GF_SHELL_EXPORT ParseKeyGenValidity(const QString& validity,
                                         const QDateTime& now) -> QDateTime;

/**
 * @brief The validity string that describes an expiry.
 *
 * A preset when @p expire is that preset from @p now give or take a day, so
 * saving a profile right after choosing "1 year" keeps saying "1 year".
 * Otherwise the whole days to it, as "<N>d".
 */
auto GF_SHELL_EXPORT KeyGenValidityFor(bool non_expired,
                                       const QDateTime& expire,
                                       const QDateTime& now) -> QString;

/**
 * @brief How a validity string is shown: "2 years", "Never", "90 days".
 */
auto GF_SHELL_EXPORT KeyGenValidityDisplayName(const QString& validity)
    -> QString;

}  // namespace GpgFrontend
