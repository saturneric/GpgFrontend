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

#include "GFShellExport.h"
#include "core/function/openpgp/SmartCardOperation.h"
#include "core/model/GpgOpenPGPCard.h"

// Which of the user's keys a smart card holds, across every key database of
// the rPGP engine.

namespace GpgFrontend::Shell {

/// What the user's key databases make of one key on a card.
enum class CardKeyState : std::uint8_t {
  kNO_KEY,       ///< no open database has the public key
  kNOT_LINKED,   ///< its public key is there, and the card can be linked to it
  kLINKED,       ///< it is used from this card
  kOTHER_CARD,   ///< it is used from another card, which holds it as well
  kSECRET_HERE,  ///< its secret is in the database, which uses that one
};

/// One key slot of a card, and the key it belongs to.
struct GF_SHELL_EXPORT CardKeyRow {
  int slot = 0;  ///< 1 signs, 2 decrypts, 3 authenticates
  QString fingerprint;
  QString algorithm;
  QDateTime created;
  bool touch = false;  ///< the card wants to be touched each time it is used

  CardKeyState state = CardKeyState::kNO_KEY;
  int channel = -1;     ///< the database that has the key; -1 for none
  QString key_name;     ///< as the key is shown to the user
  QString primary_fpr;  ///< of the key this is a part of
};

/// The open key databases that use smart cards through the rPGP engine.
auto GF_SHELL_EXPORT SmartCardChannels() -> QList<int>;

/**
 * @brief The keys on @p card, in the order of its slots.
 *
 * A key that several databases have stands for the one where most is left to
 * do, so a card is shown as linked only when it is linked everywhere.
 */
auto GF_SHELL_EXPORT DescribeCardKeys(const GpgOpenPGPCard& card,
                                      const QList<int>& channels)
    -> QList<CardKeyRow>;

/// Whether linking the card would change any of @p rows.
auto GF_SHELL_EXPORT CanLinkCard(const QList<CardKeyRow>& rows) -> bool;

/// Whether any of @p rows is used from the card.
auto GF_SHELL_EXPORT CanUnlinkCard(const QList<CardKeyRow>& rows) -> bool;

/**
 * @brief Link @p card to every key in @p channels that it holds a part of.
 *
 * Goes on after a key that cannot be linked. Not for the interface's own
 * thread.
 *
 * @return the first error, or kNO_KEY when no database has such a key, and
 * what was done in all of them
 */
auto GF_SHELL_EXPORT LinkCard(const GpgOpenPGPCard& card,
                              const QList<int>& channels)
    -> std::tuple<GFError, SmartCardLinkResult>;

/**
 * @brief Unlink every key in @p channels that is used from @p card. Not for
 * the interface's own thread.
 *
 * @return the first error, or kNO_KEY when there was no such key
 */
auto GF_SHELL_EXPORT UnlinkCard(const GpgOpenPGPCard& card,
                                const QList<int>& channels) -> GFError;

}  // namespace GpgFrontend::Shell
