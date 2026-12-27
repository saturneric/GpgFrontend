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

#include "core/function/openpgp/SmartCardOperation.h"

namespace GpgFrontend {

/// SmartCardOperation::List() with the rPGP engine.
auto ListCardsRpgpImpl(OpenPGPContext& ctx) -> std::tuple<GFError, QStringList>;

/// SmartCardOperation::Read() with the rPGP engine.
auto ReadCardRpgpImpl(OpenPGPContext& ctx, const QString& serial)
    -> std::tuple<GFError, GpgOpenPGPCard>;

/// SmartCardOperation::SetAttribute() with the rPGP engine.
auto SetCardAttributeRpgpImpl(OpenPGPContext& ctx, const QString& serial,
                              const QString& name, const QString& value)
    -> std::tuple<GFError, QString>;

/// SmartCardOperation::ChangeCode() with the rPGP engine.
auto ChangeCardCodeRpgpImpl(OpenPGPContext& ctx, const QString& serial,
                            CardCode code) -> std::tuple<GFError, QString>;

/// SmartCardOperation::Link() with the rPGP engine.
auto LinkCardRpgpImpl(OpenPGPContext& ctx, const GpgOpenPGPCard& card,
                      const GpgKeyPtr& key)
    -> std::tuple<GFError, SmartCardLinkResult>;

/// SmartCardOperation::Unlink() with the rPGP engine.
auto UnlinkCardRpgpImpl(OpenPGPContext& ctx, const GpgOpenPGPCard& card,
                        const GpgKeyPtr& key) -> GFError;

}  // namespace GpgFrontend
