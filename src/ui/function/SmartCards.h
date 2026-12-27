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

#include "core/typedef/GFTypedef.h"

namespace GpgFrontend::UI {

/// Whether an engine here can use smart cards, so the interface offers them.
/// Not in a sandbox, which keeps the card readers away.
auto GF_UI_EXPORT AreSmartCardsOffered() -> bool;

/// Open the window for smart cards that goes with the engine using them.
void GF_UI_EXPORT OpenSmartCards(QWidget* parent);

/**
 * @brief Put a new choice of the engine that uses smart cards into effect:
 * the agents of the GnuPG databases take the cards, or let go of them.
 *
 * Behind a waiting dialog, as it starts agents. A failure is shown.
 *
 * @return whether it is in effect
 */
auto GF_UI_EXPORT ApplySmartCardEngineChange(QWidget* parent) -> bool;

/// Let @p engine use smart cards, and open its window for them.
void GF_UI_EXPORT UseSmartCardsWith(QWidget* parent, OpenPGPEngine engine);

/**
 * @brief Show what an operation needs the user to do with a smart card
 * (CoreSignalStation::SignalCardPrompt). Idempotent.
 */
void GF_UI_EXPORT InstallSmartCardPromptHandler();

}  // namespace GpgFrontend::UI
