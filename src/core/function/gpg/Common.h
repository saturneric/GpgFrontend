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

namespace GpgFrontend {

/**
 * @brief The version a GnuPG engine offers features up to.
 *
 * gpg does the work while gpg-agent holds and makes the keys, and the agent
 * may come from another install: one already running for the home is used.
 * The older of the two decides.
 *
 * @param gpg_version gpg's version, empty when unknown
 * @param agent_version gpg-agent's version, empty when unknown
 * @return the older of the known versions; "0.0.0" when neither is known
 */
auto GF_CORE_EXPORT GnuPGEngineVersionOf(const QString& gpg_version,
                                         const QString& agent_version)
    -> QString;

/**
 * @brief The version of the channel's GnuPG engine.
 *
 * @see GnuPGEngineVersionOf()
 */
auto GetEngineVersionGnuPGImpl(OpenPGPContext& ctx) -> QString;

/**
 * @brief
 *
 * @param channel
 * @param args
 * @return bool
 */
auto BuildOpenPGPContextGnuPGImpl(int channel,
                                  const OpenPGPContextInitArgs& args) -> bool;

}  // namespace GpgFrontend