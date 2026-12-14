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

#include <QStringView>

/**
 * @file ProjectLinks.h
 * @brief Where the project lives and who makes it, as the desktop's About
 * dialog and wizard and the phone's About page show it.
 *
 * Addresses only: each is opened, or copied, when the person asks, never
 * fetched.
 */

namespace GpgFrontend::Shell {

inline constexpr QStringView kProjectWebsiteUrl =
    u"https://gpgfrontend.bktus.com";
/// The website, as it is shown.
inline constexpr QStringView kProjectWebsiteShown = u"gpgfrontend.bktus.com";
inline constexpr QStringView kProjectDocsUrl =
    u"https://gpgfrontend.bktus.com/overview/glance";
inline constexpr QStringView kProjectContactUrl =
    u"https://gpgfrontend.bktus.com/overview/contact/";
inline constexpr QStringView kProjectSourceUrl =
    u"https://github.com/saturneric/GpgFrontend";
/// The source, as it is shown.
inline constexpr QStringView kProjectSourceShown =
    u"github.com/saturneric/GpgFrontend";
inline constexpr QStringView kProjectIssuesUrl =
    u"https://github.com/saturneric/GpgFrontend/issues";
inline constexpr QStringView kProjectReleasesUrl =
    u"https://github.com/saturneric/GpgFrontend/releases";
inline constexpr QStringView kProjectEmail = u"eric@bktus.com";
/// Plain text: escape it for rich text.
inline constexpr QStringView kProjectCopyright =
    u"\u00A9 2021-2026 Saturneric <eric@bktus.com>";

}  // namespace GpgFrontend::Shell
