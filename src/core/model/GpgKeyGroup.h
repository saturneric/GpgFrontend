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
#include "core/struct/cache_object/KeyGroupCO.h"

namespace GpgFrontend {

class KeyGroupRepository;

/**
 * @brief
 *
 */
class GF_CORE_EXPORT GpgKeyGroup : public GpgAbstractKey {
 public:
  /**
   * @brief Construct a new Gpg Key object
   *
   */
  GpgKeyGroup();

  /**
   * @brief Construct a new Gpg Key object
   *
   * @param key
   */
  GpgKeyGroup(QString name, QString email, QString comment,
              QStringList key_ids);

  /**
   * @brief Construct a new Gpg Key Group object
   *
   * @param kg_co
   */
  explicit GpgKeyGroup(const KeyGroupCO& kg_co);

  /**
   * @brief Construct a new Gpg Key object
   *
   * @param k
   */
  GpgKeyGroup(const GpgKeyGroup&);

  /**
   * @brief Destroy the Gpg Key objects
   *
   */
  virtual ~GpgKeyGroup() override;

  /**
   * @brief
   *
   * @param k
   * @return GpgKey&
   */
  auto operator=(const GpgKeyGroup&) -> GpgKeyGroup&;

  [[nodiscard]] auto KeyType() const -> GpgAbstractKeyType override;

  /**
   * @brief Whether this is a group at all: false for a default-constructed
   * one, which has no ID.
   */
  [[nodiscard]] auto IsGood() const -> bool override;

  [[nodiscard]] auto ID() const -> QString override;

  [[nodiscard]] auto Name() const -> QString override;

  [[nodiscard]] auto Email() const -> QString override;

  [[nodiscard]] auto Comment() const -> QString override;

  [[nodiscard]] auto Fingerprint() const -> QString override;

  [[nodiscard]] auto PublicKeyAlgo() const -> QString override;

  [[nodiscard]] auto Algo() const -> QString override;

  [[nodiscard]] auto ExpirationTime() const -> QDateTime override;

  /**
   * @brief Create a time object
   *
   * @return QDateTime
   */
  [[nodiscard]] auto CreationTime() const -> QDateTime override;

  [[nodiscard]] auto IsHasEncrCap() const -> bool override;

  [[nodiscard]] auto IsHasSignCap() const -> bool override;

  [[nodiscard]] auto IsHasCertCap() const -> bool override;

  [[nodiscard]] auto IsHasAuthCap() const -> bool override;

  [[nodiscard]] auto IsPrivateKey() const -> bool override;

  [[nodiscard]] auto IsExpired() const -> bool override;

  [[nodiscard]] auto IsRevoked() const -> bool override;

  [[nodiscard]] auto IsDisabled() const -> bool override;

  /**
   * @brief
   *
   * @return KeyGroupCO
   */
  [[nodiscard]] auto ToCacheObject() const -> KeyGroupCO;

  /**
   * @brief The IDs of the keys and groups this group holds.
   *
   * @return QStringList
   */
  [[nodiscard]] auto KeyIds() const -> QStringList;

  /**
   * @brief Set the Key Ids object
   *
   */
  void SetKeyIds(QStringList);

  /**
   * @brief Set the display name of this key group.
   *
   * Plain setter: validation and persistence belong to KeyGroupRepository.
   *
   * @param name new display name
   */
  void SetName(QString name);

  /**
   * @brief Set the email address of this key group.
   *
   * @param email new email address, may be empty
   */
  void SetEmail(QString email);

  /**
   * @brief Set the comment of this key group.
   *
   * @param comment new comment, may be empty
   */
  void SetComment(QString comment);

  /**
   * @brief Set whether this group can be used.
   *
   * Plain setter: KeyGroupRepository works the answer out (every member still
   * there and able to encrypt) and stamps it on the groups it hands out. A
   * group no repository has checked reads as disabled.
   *
   * @param disabled true when the group cannot be used
   */
  void SetDisabled(bool disabled);

 private:
  QString id_;
  QString name_;
  QString email_;
  QString comment_;
  QStringList key_ids_;
  QDateTime creation_time_;

  /// Stamped by KeyGroupRepository when it checks the groups; a group handed
  /// out keeps the answer of that check, so reading it reaches no engine.
  bool disabled_ = true;
};

}  // namespace GpgFrontend
