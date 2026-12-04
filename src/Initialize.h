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

#include "GpgFrontendContext.h"

namespace GpgFrontend {

/**
 * @brief
 *
 * @param p_ctx
 */
void PreInit(const GFCxtWPtr &p_ctx);

/**
 * @brief init global PATH env
 *
 */
void InitGlobalPathEnv();

/**
 * @brief
 *
 */
void InitLocale();

/**
 * @brief
 *
 * @param args
 */
void InitGlobalBasicEnv(const GFCxtWPtr &, bool);

/**
 * @brief
 *
 * @param p_ctx
 */
void InitGlobalBasicEnvSync(const GFCxtWPtr &p_ctx);

/**
 * @brief
 *
 * @param p_ctx
 */
void ShutdownGlobalBasicEnv(const GFCxtWPtr &p_ctx);

/**
 * @brief Give back the mounted profile, if any: a package's extracted tree and
 * the profile lock. For the ways out of main() that never reach
 * ShutdownGlobalBasicEnv(), which does it itself. Idempotent.
 */
void ReleaseProfile();
}  // namespace GpgFrontend