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

#include "core/function/basic/GpgFunctionObject.h"
#include "core/function/gpg/GpgAssuanHelper.h"
#include "core/function/gpg/GpgComponentManager.h"
#include "core/function/openpgp/OpenPGPContext.h"
#include "core/model/GpgOpenPGPCard.h"
#include "core/typedef/GpgErrorTypedef.h"
#include "core/typedef/GpgTypedef.h"

namespace GpgFrontend {

class GpgSubKey;
class GFBuffer;

/**
 * @brief Escape a value for an Assuan command line the way scdaemon's
 * percent-plus unescaping reads it back.
 *
 * A space becomes '+'; '%', '+' and every control byte become %XX; every other
 * byte, including each byte of a UTF-8 sequence, is passed through unchanged.
 *
 * @param data the raw value
 * @return the escaped value
 */
auto GF_CORE_EXPORT PercentPlusEscapeAssuanData(const QByteArray& data)
    -> QByteArray;

/**
 * @brief
 *
 */
class GF_CORE_EXPORT GpgSmartCardManager
    : public SingletonFunctionObject<GpgSmartCardManager> {
 public:
  /// Belongs to one key database's context: released with its channel once
  /// that channel is retired and nothing holds it any more.
  static constexpr bool kEngineScoped = true;

  /**
   * @brief Construct the smart card manager for one key database channel
   *
   * @param channel
   */
  explicit GpgSmartCardManager(
      int channel = SingletonFunctionObject::GetDefaultChannel());

  /**
   * @brief Get the Serial Numbers object
   *
   * @return QStringList
   */
  auto GetSerialNumbers() -> QStringList;

  /**
   * @brief Make the card with this serial number the one gpg-agent talks to
   * (SCD SWITCHCARD).
   *
   * @return {GPG_ERR_NO_ERROR, ""} on success; otherwise the error and the
   * agent's status text (GPG_ERR_USER_1 when the reply has an unexpected form).
   */
  auto SelectCardBySerialNumber(const QString&)
      -> std::tuple<GpgError, QString>;

  /**
   * @brief Read the card's OpenPGP application data (SCD LEARN --force).
   *
   * @return the card info, or nullptr when the engine has no GnuPG, the serial
   * number is empty, the command fails or the reply cannot be parsed.
   */
  auto FetchCardInfoBySerialNumber(const QString&)
      -> QSharedPointer<GpgOpenPGPCard>;

  /**
   * @brief Run the card-edit "fetch" command for the card @p serial_number,
   * which retrieves the public key from the URL stored on the card.
   *
   * @return GPG_ERR_NO_ERROR (0) on success, otherwise the error.
   */
  auto Fetch(const QString& serial_number) -> GpgError;

  /**
   * @brief Set a card attribute (SCD SETATTR @p attr @p value).
   *
   * @return {GPG_ERR_NO_ERROR, status} on success; {error, message} otherwise
   * (GPG_ERR_INV_ARG for an empty or malformed @p attr or an empty @p value).
   */
  auto ModifyAttr(const QString& attr, const QString& value)
      -> std::tuple<GpgError, QString>;

  /**
   * @brief Change or reset a card PIN (SCD PASSWD); gpg-agent asks for the
   * PINs through pinentry.
   *
   * @param pin_ref OPENPGP.1 (PIN), OPENPGP.3 (Admin PIN) or OPENPGP.2
   * (resets the PIN with the Reset Code); other values are passed as they are.
   * @return {GPG_ERR_NO_ERROR, status} on success; {error, message} otherwise
   */
  auto ModifyPin(const QString& pin_ref) -> std::tuple<GpgError, QString>;

  /**
   * @brief Generate a new key on the card @p serial_number (card-edit
   * "generate"), with the user ID made of @p name, @p email and @p comment.
   *
   * @return {GPG_ERR_NO_ERROR, status} on success; {error, message} otherwise
   */
  auto GenerateKey(const QString& serial_number, const QString& name,
                   const QString& email, const QString& comment,
                   const QDateTime& expire, bool non_expire)
      -> std::tuple<GpgError, QString>;

  /**
   * @brief Move an existing on-disk (sub)key onto the OpenPGP smart card
   * @p serial_number, via the gpg-agent `KEYTOCARD` Assuan command.
   *
   * This is destructive: gpg-agent replaces the on-disk private key with a card
   * stub, so callers must warn/back up first. @p subkey_index indexes
   * `key->SubKeys()` (index 0 is the primary). @p card_slot selects the target
   * slot (1 = signature, 2 = encryption, 3 = authentication) and must match one
   * of the key's capabilities (see CandidateSlots). For ECDH encryption keys
   * the required KDF parameters are derived from the public key automatically.
   *
   * @return {GPG_ERR_NO_ERROR, status} on success; {error, message} otherwise
   */
  auto MoveKeyToCard(const GpgKeyPtr& key, int subkey_index,
                     const QString& serial_number, int card_slot)
      -> std::tuple<GpgError, QString>;

  /**
   * @brief The card slots a (sub)key may be stored in, derived from its
   * capabilities: signature/certify -> 1, encryption -> 2, authentication -> 3.
   */
  static auto CandidateSlots(const GpgSubKey& skey) -> QList<int>;

  /**
   * @brief Build the gpg-agent `KEYTOCARD` command line. Pure/side-effect free
   * so it can be unit-tested without a card. An empty @p ecdh is omitted; an
   * empty
   * @p serial becomes the "-" (no-check) placeholder.
   */
  static auto BuildKeyToCardCommand(const QString& hexgrip,
                                    const QString& serial, int slot,
                                    const QString& timestamp,
                                    const QString& ecdh) -> QString;

  /**
   * @brief Version byte of the first OpenPGP key packet in a binary key block.
   *
   * Parses just the leading Public-Key packet framing (RFC 9580 §4.2, old- and
   * new-format headers) and returns the packet body's first byte: the key
   * version (4, 5 or 6). Returns 0 when the block is empty, is not a key
   * packet, or cannot be parsed. Pure/side-effect free so it is unit-testable.
   *
   * Needed because gpgme does not expose a key's packet version and the rPGP
   * engine cannot parse GnuPG's non-standard v5 packets, so a v5 encryption key
   * must be rejected before its ECDH KDF parameters are derived via rPGP.
   */
  static auto FirstKeyPacketVersion(const GFBuffer& binary) -> int;

  /**
   * @brief Whether the scdaemon in use is 2.3.0 or later, which the card
   * functions need.
   */
  auto IsSCDVersionSupported() -> bool;

  /// Whether scdaemon @p version is 2.3.0 or later; false when unknown.
  static auto IsSCDVersionSupported(const QString& version) -> bool;

 private:
  OpenPGPContext& ctx_ =
      OpenPGPContext::GetInstance(SingletonFunctionObject::GetChannel());  ///<
  GpgAssuanHelper& assuan_ =
      GpgAssuanHelper::GetInstance(SingletonFunctionObject::GetChannel());  ///<
  GpgComponentManager& info_ = GpgComponentManager::GetInstance(
      SingletonFunctionObject::GetChannel());  ///<

  QString cached_scd_serialno_status_hash_;
  QList<QString> cache_scd_card_serial_numbers_;
};

}  // namespace GpgFrontend
