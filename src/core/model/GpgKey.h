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
#include "core/model/GpgSubKey.h"
#include "core/model/GpgUID.h"
#include "core/typedef/GFTypedef.h"

namespace GpgFrontend {

/**
 * @brief
 *
 */
class GF_CORE_EXPORT GpgKey : public GpgAbstractKey {
  Q_DECLARE_TR_FUNCTIONS(GpgKey)
 public:
  /**
   * @brief Construct a new Gpg Key object
   *
   */
  GpgKey();

  /**
   * @brief Construct a new Gpg Key object
   *
   * @param km_ref
   */
  explicit GpgKey(const GFKeyMetadata& km_ref);

  /**
   * @brief Construct a new Gpg Key object
   *
   * @param k
   */
  GpgKey(const GpgKey&);

  /**
   * @brief Destroy the Gpg Key objects
   *
   */
  virtual ~GpgKey() override;

  /**
   * @brief
   *
   * @param k
   * @return GpgKey&
   */
  auto operator=(const GpgKey&) -> GpgKey&;

  /**
   * @brief The engine's own handle for the key, for that engine's backend
   * alone; null when it keeps none.
   */
  [[nodiscard]] auto Native() const -> std::shared_ptr<void>;

  [[nodiscard]] auto KeyType() const -> GpgAbstractKeyType override;

  [[nodiscard]] auto IsGood() const -> bool override;

  [[nodiscard]] auto ID() const -> QString override;

  [[nodiscard]] auto Name() const -> QString override;

  [[nodiscard]] auto Email() const -> QString override;

  [[nodiscard]] auto Comment() const -> QString override;

  [[nodiscard]] auto Fingerprint() const -> QString override;

  /**
   * @brief
   *
   * @return QString
   */
  [[nodiscard]] auto Protocol() const -> QString;

  /**
   * @brief
   *
   * @return QString
   */
  [[nodiscard]] auto OwnerTrust() const -> QString;

  /**
   * @brief
   *
   * @return int
   */
  [[nodiscard]] auto OwnerTrustLevel() const -> int;

  [[nodiscard]] auto PublicKeyAlgo() const -> QString override;

  [[nodiscard]] auto Algo() const -> QString override;

  /**
   * @brief
   *
   * @return QDateTime
   */
  [[nodiscard]] auto LastUpdateTime() const -> QDateTime;

  [[nodiscard]] auto ExpirationTime() const -> QDateTime override;

  /**
   * @brief Create a time object
   *
   * @return QDateTime
   */
  [[nodiscard]] auto CreationTime() const -> QDateTime override;

  /**
   * @brief s
   *
   * @return unsigned int
   */
  [[nodiscard]] auto PrimaryKeyLength() const -> unsigned int;

  /**
   * @brief Whether a usable part of the key can encrypt: an encryption subkey
   * that is not expired, revoked or disabled, on a key that is none of these.
   * A GpgSubKey's own IsHasEncrCap() is only that subkey's flag.
   *
   * @return true
   * @return false
   */
  [[nodiscard]] auto IsHasEncrCap() const -> bool override;

  /**
   * @brief Whether a usable subkey whose secret is held can sign.
   *
   * @return true
   * @return false
   */
  [[nodiscard]] auto IsHasSignCap() const -> bool override;

  /**
   * @brief Whether the primary key's secret is held and the key is not
   * expired, revoked or disabled, so it can certify.
   *
   * @return true
   * @return false
   */
  [[nodiscard]] auto IsHasCertCap() const -> bool override;

  /**
   * @brief Whether a usable subkey whose secret is held can authenticate.
   *
   * @return true
   * @return false
   */
  [[nodiscard]] auto IsHasAuthCap() const -> bool override;

  /**
   * @brief
   *
   * @return true
   * @return false
   */
  [[nodiscard]] auto IsHasCardKey() const -> bool;

  [[nodiscard]] auto IsPrivateKey() const -> bool override;

  [[nodiscard]] auto IsExpired() const -> bool override;

  [[nodiscard]] auto IsRevoked() const -> bool override;

  [[nodiscard]] auto IsDisabled() const -> bool override;

  /**
   * @brief
   *
   * @return true
   * @return false
   */
  [[nodiscard]] auto IsHasMasterKey() const -> bool;

  /**
   * @brief The subkeys, the primary key first.
   *
   * @return QList<GpgSubKey>
   */
  [[nodiscard]] auto SubKeys() const -> QList<GpgSubKey>;

  /**
   * @brief
   *
   * @return QList<GpgUID>
   */
  [[nodiscard]] auto UIDs() const -> QList<GpgUID>;

  /**
   * @brief  the Primary Key object
   *
   * @return GpgSubKey
   */
  [[nodiscard]] auto PrimaryKey() const -> GpgSubKey;

  /**
   * @brief
   *
   * @return int
   */
  [[nodiscard]] auto KeyVersion() const -> int;

 private:
  QSharedPointer<GFKeyMetadata> km_ref_ = nullptr;
};

}  // namespace GpgFrontend
