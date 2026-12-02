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

#include "core/function/openpgp/OpenPGPContext.h"
#include "core/typedef/GpgTypedef.h"

namespace GpgFrontend {

/**
 * @brief Add a user ID to a key with the rPGP engine.
 *
 * @param ctx the context of the key database the key is in
 * @param key the key to change
 * @param uid the new user ID, "Name (Comment) <email>"
 * @return an Ok() GFError on success, otherwise the reason
 */
auto AddUIDRpgpImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                    const QString& uid) -> GFError;

/**
 * @brief Remove a user ID from a key with the rPGP engine.
 *
 * @param ctx the context of the key database the key is in
 * @param key the key to change
 * @param uid the full user ID text, as GpgUID::GetUID() gives it
 * @return an Ok() GFError on success, otherwise the reason
 */
auto DeleteUIDRpgpImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                       const QString& uid) -> GFError;

/**
 * @brief Make a user ID the primary one with the rPGP engine.
 *
 * @param ctx the context of the key database the key is in
 * @param key the key to change
 * @param uid the full user ID text, as GpgUID::GetUID() gives it
 * @return an Ok() GFError on success, otherwise the reason
 */
auto SetPrimaryUIDRpgpImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                           const QString& uid) -> GFError;

/**
 * @brief Revoke a user ID with the rPGP engine.
 *
 * @param ctx the context of the key database the key is in
 * @param key the key to change
 * @param uid the full user ID text, as GpgUID::GetUID() gives it
 * @param reason_code 0 (no reason) or 4 (user ID no longer valid);
 * other values give no reason
 * @param reason_text optional free text stored in the revocation
 * @return an Ok() GFError on success, otherwise the reason
 */
auto RevokeUIDRpgpImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                       const QString& uid, int reason_code,
                       const QString& reason_text) -> GFError;
}  // namespace GpgFrontend
