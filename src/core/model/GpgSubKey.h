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

#include "core/model/GpgAbstractKey.h"
#include "core/typedef/GFTypedef.h"

namespace GpgFrontend {

class GpgKey;

/**
 * @brief
 *
 */
class GF_CORE_EXPORT GpgSubKey : public GpgAbstractKey {
 public:
  /**
   * @brief Construct a new Gpg Sub Key object
   *
   */
  GpgSubKey();

  /**
   * @brief Construct a new Gpg Sub Key object
   *
   * @param subkey
   */
  explicit GpgSubKey(QSharedPointer<GFKeyMetadata> km_ref,
                     const GFSubKeyMetadata &s_key_meta);

  /**
   * @brief Construct a new Gpg Sub Key object
   *
   */
  GpgSubKey(const GpgSubKey &);

  /**
   * @brief Destroy the Gpg Sub Key object
   *
   */
  virtual ~GpgSubKey() override;

  /**
   * @brief
   *
   * @return GpgSubKey&
   */
  auto operator=(const GpgSubKey &) -> GpgSubKey &;

  [[nodiscard]] auto ID() const -> QString override;

  [[nodiscard]] auto Fingerprint() const -> QString override;

  /**
   * @brief The keygrip of this subkey, used to address it individually in
   * gpg-agent (e.g. the Assuan PASSWD command).
   *
   * Only meaningful for the GnuPG engine; empty for rPGP keys, which have no
   * agent-side key store.
   *
   * @return QString
   */
  [[nodiscard]] auto Keygrip() const -> QString;

  [[nodiscard]] auto KeyType() const -> GpgAbstractKeyType override;

  [[nodiscard]] auto IsGood() const -> bool override;

  [[nodiscard]] auto Name() const -> QString override;

  [[nodiscard]] auto Email() const -> QString override;

  [[nodiscard]] auto Comment() const -> QString override;

  [[nodiscard]] auto PublicKeyAlgo() const -> QString override;

  [[nodiscard]] auto Algo() const -> QString override;

  /**
   * @brief The canonical KeyAlgo id of this key's algorithm, for either
   * engine; KeyGenerateInfo::SearchKeyAlgoByAlgoId() turns it into the
   * KeyAlgo and its metadata.
   *
   * @return the id, or an empty string when the algorithm is unknown
   */
  [[nodiscard]] auto AlgoId() const -> QString;

  /**
   * @brief GnuPG's name for an algorithm (gpgme_pubkey_algo_string) as a
   * canonical KeyAlgo id: lower case, with GnuPG's "cv448" for X448 and
   * "ky1024" for Kyber-1024 spelled as the KeyAlgo ids do.
   *
   * @param gnupg_name e.g. "ky1024_cv448", "brainpoolP256r1"
   * @return QString
   */
  static auto AlgoIdFromGnuPGName(const QString &gnupg_name) -> QString;

  /**
   * @brief
   *
   * @return unsigned int
   */
  [[nodiscard]] auto KeyLength() const -> unsigned int;

  [[nodiscard]] auto IsHasEncrCap() const -> bool override;

  [[nodiscard]] auto IsHasSignCap() const -> bool override;

  [[nodiscard]] auto IsHasCertCap() const -> bool override;

  [[nodiscard]] auto IsHasAuthCap() const -> bool override;

  [[nodiscard]] auto IsPrivateKey() const -> bool override;

  // A subkey of a key that is expired, revoked or disabled is so too.
  [[nodiscard]] auto IsExpired() const -> bool override;

  [[nodiscard]] auto IsRevoked() const -> bool override;

  [[nodiscard]] auto IsDisabled() const -> bool override;

  /**
   * @brief Whether the secret part of this subkey is held; the same answer as
   * IsPrivateKey(), under the name the subkey views use.
   *
   * @return true
   * @return false
   */
  [[nodiscard]] auto IsSecretKey() const -> bool;

  /**
   * @brief
   *
   * @return true
   * @return false
   */
  [[nodiscard]] auto IsCardKey() const -> bool;

  [[nodiscard]] auto CreationTime() const -> QDateTime override;

  [[nodiscard]] auto ExpirationTime() const -> QDateTime override;

  /**
   * @brief
   *
   * @return true
   * @return false
   */
  [[nodiscard]] auto IsADSK() const -> bool;

  /**
   * @brief
   *
   * @return true
   * @return false
   */
  [[nodiscard]] auto IsMarked() const -> bool;

  /**
   * @brief
   *
   * @return QString
   */
  [[nodiscard]] auto SmartCardSerialNumber() const -> QString;

  /**
   * @brief
   *
   * @return QString
   */
  [[nodiscard]] auto Convert2GpgKey() const -> QSharedPointer<GpgKey>;

 private:
  QSharedPointer<GFKeyMetadata> km_ref_;
  QSharedPointer<GFSubKeyMetadata> skm_ref_;
};

}  // namespace GpgFrontend
