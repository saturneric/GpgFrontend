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
#include "core/profile/ProfileLoader.h"
#include "shell/present/ProfileStatus.h"

namespace GpgFrontend {

/// What to tell someone about a profile that would not open.
struct GF_SHELL_EXPORT ProfileLoadErrorText {
  QString title;
  QString text;
};

/**
 * @brief The words for @p error, the same in every interface.
 *
 * @return nothing for a failure that needs none: the person backed out, or
 * declined a reset that was already explained
 */
auto GF_SHELL_EXPORT DescribeProfileLoadError(const ProfileLoadError &error)
    -> std::optional<ProfileLoadErrorText>;

/**
 * @brief What to show when another process already holds the profile.
 *
 * Plain data, so the wording and the shape of the list can be asserted in a
 * test; the desktop renders it in a MetaListDialog.
 */
struct GF_SHELL_EXPORT ProfileLockConflictTexts {
  QString title;          ///< header title, and the window title
  QString subtitle;       ///< one wrapped line saying what is wrong
  QList<StatusRow> rows;  ///< the profile, and who holds it
  QString note;           ///< what forcing the lock past this costs
};

/**
 * @brief Build the one prompt shown for a profile held by another process.
 *
 * @param held the refused lock, with whatever it knows about its holder
 * @return the strings for that prompt
 */
auto GF_SHELL_EXPORT BuildProfileLockConflictTexts(
    const ProfileLockResult &held) -> ProfileLockConflictTexts;

/// What to say before the profile key is reset, and on the button that does.
struct GF_SHELL_EXPORT ProfileKeyResetText {
  QString title;        ///< the window title
  QString text;         ///< what is wrong
  QString informative;  ///< why it usually happens, and what resetting costs
  QString detail;       ///< what the store said, or where the key file was
  QString reset_label;  ///< the destructive choice
};

/**
 * @brief The words for resetting the profile key for @p reason, the same in
 * every interface. On Android a lost secret has no keychain to unlock, and is
 * said so.
 *
 * @return nothing for a reason that is not explained first (a forgotten PIN:
 * the user asked for it)
 */
auto GF_SHELL_EXPORT DescribeProfileKeyReset(ProfileKeyResetReason reason)
    -> std::optional<ProfileKeyResetText>;

}  // namespace GpgFrontend
