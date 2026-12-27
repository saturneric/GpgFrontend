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

#include "core/function/openpgp/OpenPGPContext.h"
#include "core/model/GpgOpenPGPCard.h"
#include "core/typedef/GpgTypedef.h"

namespace GpgFrontend {

/// What linking a smart card to a key did.
struct SmartCardLinkResult {
  int linked = 0;  ///< parts of the key now used on the card
  int kept = 0;    ///< parts whose secret is here, and was left alone
};

/**
 * @brief Smart cards for the keys of one rPGP key database.
 *
 * A key is linked to the card that holds its secret, and signs and decrypts
 * with it from then on. What is on the card is never changed. GnuPG's cards
 * are GpgSmartCardManager's.
 *
 * Every call but KeysOn() may wait for a card or its answer: not for the
 * interface's own thread.
 */
class GF_CORE_EXPORT SmartCardOperation
    : public SingletonFunctionObject<SmartCardOperation> {
 public:
  /// Belongs to one key database's context: released with its channel once
  /// that channel is retired and nothing holds it any more.
  static constexpr bool kEngineScoped = true;

  explicit SmartCardOperation(
      int channel = SingletonFunctionObject::GetDefaultChannel());

  /**
   * @brief Read every OpenPGP card present.
   *
   * @param wait ask the user for a card, and wait for it, if there is none
   * @return the error (kCARD_DISABLED when cards are GnuPG's) and the cards
   */
  auto Read(bool wait) -> std::tuple<GFError, QList<GpgOpenPGPCard>>;

  /// The keys of this database that @p card holds a part of.
  auto KeysOn(const GpgOpenPGPCard& card) -> GpgKeyPtrList;

  /**
   * @brief Use the parts of @p key that @p card holds from the card. A part
   * whose secret is here already stays as it is.
   *
   * @return the error (kNO_KEY when the card holds no part of the key,
   * kUNSUPPORTED_ALGORITHM when this engine cannot use what it holds) and what
   * was done
   */
  auto Link(const GpgOpenPGPCard& card, const GpgKeyPtr& key)
      -> std::tuple<GFError, SmartCardLinkResult>;

  /**
   * @brief Forget that @p card holds parts of @p key. Links to other cards and
   * secrets held here stay.
   *
   * @return kNO_KEY when no part is linked to this card
   */
  auto Unlink(const GpgOpenPGPCard& card, const GpgKeyPtr& key) -> GFError;

 private:
  OpenPGPContext& ctx_ =
      OpenPGPContext::GetInstance(SingletonFunctionObject::GetChannel());
};

/**
 * @brief The number printed on a card or shown by its maker's tools: its
 * manufacturer and serial number, as in "0006 12345678".
 *
 * @param serial the application identifier a card reports; anything else is
 * returned as it is
 */
auto GF_CORE_EXPORT CardIdent(const QString& serial) -> QString;

/**
 * @brief Read what gfr_card_read() gives.
 *
 * @param json its answer
 * @return the cards; empty when it is not one
 */
auto GF_CORE_EXPORT ParseCardReports(const QByteArray& json)
    -> QList<GpgOpenPGPCard>;

}  // namespace GpgFrontend
