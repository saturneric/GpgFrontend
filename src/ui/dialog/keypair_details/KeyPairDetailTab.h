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

#include "core/model/GpgKey.h"
#include "core/typedef/GpgTypedef.h"
#include "ui/function/UIStyle.h"

namespace GpgFrontend::UI {

class CopyableLabel;

class KeyPairDetailTab : public QWidget {
  Q_OBJECT

 private slots:
  /**
   * @brief
   *
   */
  void slot_refresh_key_info();

  /**
   * @brief
   *
   */
  void slot_refresh_key();

  /**
   * @brief Show the user's nickname for the key, or no row without one.
   */
  void slot_refresh_nickname();

  /**
   * @brief Show @p info under the fingerprint, in @p tone with @p icon; an
   * empty @p info hides the line.
   */
  void slot_refresh_notice(const QString& icon, const QString& info,
                           TextTone tone);

 private:
  int current_gpg_context_channel_;
  GpgKeyPtr key_;  ///<

  QGroupBox* owner_box_;        ///< Groupbox containing owner information
  QGroupBox* key_box_;          ///< Groupbox containing key information
  QGroupBox* fingerprint_box_;  ///< Groupbox containing fingerprint information

  QLabel* name_var_label_;      ///< Label containing the keys name
  QLabel* email_var_label_;     ///< Label containing the keys email
  QLabel* comment_var_label_;   ///< Label containing the keys comment
  QLabel* nickname_title_label_;  ///< Shown only with a nickname
  QLabel* nickname_var_label_;    ///< The user's own name for the key
  QLabel* key_size_var_label_;  ///< Label containing the keys key size
  QLabel* expire_var_label_;    ///< Label containing the keys expiration date
  QLabel* created_var_label_;   ///< Label containing the keys creation date
  QLabel* last_update_var_label_;  ///<
  QLabel* algorithm_var_label_;    ///< Label containing the keys algorithm
  QLabel*
      algorithm_detail_var_label_;   ///< containing the keys algorithm detail
  CopyableLabel* key_id_var_label_;  ///< Label containing the keys keyid
  CopyableLabel*
      fingerprint_var_label_;  ///< Label containing the keys fingerprint
  QLabel* usage_var_label_;
  QLabel* primary_key_exist_var_label_;
  QLabel* owner_trust_var_label_;
  QLabel* key_version_var_label_;  ///< Label containing the OpenPGP key format
                                   ///< version (e.g. v4, v6)

  QWidget* notice_frame_;  ///< the notice line under the fingerprint
  QLabel* icon_label_;     ///<
  QLabel* exp_label_;      ///<

  bool expire_supported_ = true;
  bool owner_trust_supported_ = true;
  int key_version_ = 0;  ///< OpenPGP key format version of the primary key;
                         ///< 0 when it could not be determined
  bool key_version_supported_ = true;  ///< Whether the key format version could
                                       ///< be determined for this key

  QLabel* owner_trust_title_label_ = nullptr;
  QLabel* expire_title_label_ = nullptr;
  QLabel* key_version_title_label_ = nullptr;

 public:
  /**
   * @brief Construct the overview tab of a key's details.
   *
   * @param channel the key database the key is in
   * @param key the key shown
   * @param parent parent widget
   */
  explicit KeyPairDetailTab(int channel, GpgKeyPtr key,
                            QWidget* parent = nullptr);
};

}  // namespace GpgFrontend::UI
