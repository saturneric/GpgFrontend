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

/**
 * @file SmartCardOpSupport.h
 * @brief Engine/version support tags for smart card operations.
 */

#include "core/function/openpgp/helper/OpSupport.h"

namespace GpgFrontend {

GF_DEF_OP_SUPPORT_TRAITS(ListSmartCardsOpTag, "op_list_smart_cards",
                         {OpenPGPEngine::kGNUPG, "2.2.0"},
                         {OpenPGPEngine::kRPGP, "0.1.0"});

GF_DEF_OP_SUPPORT_TRAITS(ReadSmartCardOpTag, "op_read_smart_card",
                         {OpenPGPEngine::kGNUPG, "2.2.0"},
                         {OpenPGPEngine::kRPGP, "0.1.0"});

GF_DEF_OP_SUPPORT_TRAITS(SetSmartCardAttributeOpTag,
                         "op_set_smart_card_attribute",
                         {OpenPGPEngine::kGNUPG, "2.2.0"},
                         {OpenPGPEngine::kRPGP, "0.1.0"});

GF_DEF_OP_SUPPORT_TRAITS(ChangeSmartCardCodeOpTag, "op_change_smart_card_code",
                         {OpenPGPEngine::kGNUPG, "2.2.0"},
                         {OpenPGPEngine::kRPGP, "0.1.0"});

/// Linking a key to the card that holds its secret, and unlinking it.
GF_DEF_OP_SUPPORT_TRAITS(LinkSmartCardOpTag, "op_link_smart_card",
                         {OpenPGPEngine::kRPGP, "0.1.0"});

GF_DEF_OP_SUPPORT_TRAITS(UnlinkSmartCardOpTag, "op_unlink_smart_card",
                         {OpenPGPEngine::kRPGP, "0.1.0"});

/// What GpgSmartCardManager alone does: keys made on a card or moved to it,
/// and the public key fetched from the address on it.
GF_DEF_OP_SUPPORT_TRAITS(FillSmartCardOpTag, "op_fill_smart_card",
                         {OpenPGPEngine::kGNUPG, "2.2.0"});

}  // namespace GpgFrontend
