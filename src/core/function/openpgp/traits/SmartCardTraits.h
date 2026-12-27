/*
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

/**
 * @file SmartCardTraits.h
 * @brief OpTraits specializations for smart card operations.
 */

#include "core/function/openpgp/helper/Op.h"
#include "core/function/openpgp/support/SmartCardOpSupport.h"

// Engine Impl
#if GF_ENGINE_GNUPG
#include "core/function/gpg/GpgSmartCardManager.h"
#endif
#include "core/function/rpgp/CardHost.h"

namespace GpgFrontend {

GF_DEF_OP_IMPL_TRAITS(ListSmartCardsOpTag, &ListCardsRpgpImpl,
                      {OpenPGPEngine::kRPGP, &ListCardsRpgpImpl},
                      GF_GNUPG_IMPL(&ListCardsGnuPGImpl));

GF_DEF_OP_IMPL_TRAITS(ReadSmartCardOpTag, &ReadCardRpgpImpl,
                      {OpenPGPEngine::kRPGP, &ReadCardRpgpImpl},
                      GF_GNUPG_IMPL(&ReadCardGnuPGImpl));

GF_DEF_OP_IMPL_TRAITS(SetSmartCardAttributeOpTag, &SetCardAttributeRpgpImpl,
                      {OpenPGPEngine::kRPGP, &SetCardAttributeRpgpImpl},
                      GF_GNUPG_IMPL(&SetCardAttributeGnuPGImpl));

GF_DEF_OP_IMPL_TRAITS(ChangeSmartCardCodeOpTag, &ChangeCardCodeRpgpImpl,
                      {OpenPGPEngine::kRPGP, &ChangeCardCodeRpgpImpl},
                      GF_GNUPG_IMPL(&ChangeCardCodeGnuPGImpl));

GF_DEF_OP_IMPL_TRAITS(LinkSmartCardOpTag, &LinkCardRpgpImpl,
                      {OpenPGPEngine::kRPGP, &LinkCardRpgpImpl});

GF_DEF_OP_IMPL_TRAITS(UnlinkSmartCardOpTag, &UnlinkCardRpgpImpl,
                      {OpenPGPEngine::kRPGP, &UnlinkCardRpgpImpl});

}  // namespace GpgFrontend
