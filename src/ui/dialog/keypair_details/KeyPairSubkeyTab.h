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

#include "core/typedef/GpgTypedef.h"

namespace GpgFrontend::UI {

class CopyableLabel;

class KeyPairSubkeyTab : public QWidget {
  Q_OBJECT

 public:
  /**
   * @brief Construct a new Key Pair Subkey Tab object
   *
   * @param key
   * @param parent
   */
  KeyPairSubkeyTab(int channel, GpgKeyPtr key, QWidget* parent);

 protected:
  /**
   * @brief
   *
   * @param event
   */
  void contextMenuEvent(QContextMenuEvent* event) override;

 private slots:

  /**
   * @brief
   *
   */
  void slot_add_subkey();

  /**
   * @brief
   *
   */
  void slot_refresh_subkey_list();

  /**
   * @brief
   *
   */
  void slot_refresh_subkey_detail();

  /**
   * @brief
   *
   */
  void slot_edit_subkey();

  /**
   * @brief
   *
   */
  void slot_revoke_subkey();

  /**
   * @brief
   *
   */
  void slot_refresh_key_info();

  /**
   * @brief
   *
   */
  void slot_export_subkey();

  /**
   * @brief
   *
   */
  void slot_delete_subkey();

  /**
   * @brief
   *
   */
  void slot_modify_subkey_passphrase();

  /**
   * @brief
   *
   */
  void slot_add_adsk();

  /**
   * @brief Move the selected (sub)key onto an OpenPGP smart card.
   *
   */
  void slot_move_subkey_to_card();

 signals:

  /**
   * @brief
   *
   */
  void SignalKeyDatabaseRefresh();

 private:
  int current_gpg_context_channel_;
  OpenPGPEngine engine_;
  GpgKeyPtr key_;                           ///<
  QTableWidget* subkey_list_{};             ///<
  QList<GpgSubKey> buffered_subkeys_;       ///<

  QGroupBox* list_box_;    ///<
  QGroupBox* detail_box_;  ///<

  QMenu* subkey_opera_menu_{};  ///<

  QLabel* key_type_var_label_;
  QLabel* key_size_var_label_;  ///< Label containing the keys key size
  QLabel* expire_var_label_;    ///< Label containing the keys expiration date
  QLabel* revoke_var_label_;
  QLabel* created_var_label_;    ///< Label containing the keys creation date
  QLabel* algorithm_var_label_;  ///< Label containing the keys algorithm
  QLabel* algorithm_detail_var_label_;  ///<
  CopyableLabel* key_id_var_label_;     ///< Label containing the keys keyid
  CopyableLabel*
      fingerprint_var_label_;  ///< Label containing the keys fingerprint
  QLabel* usage_var_label_;    ///<
  QLabel* master_key_exist_var_label_;  ///<
  QLabel* card_key_label_;              ///<

  QPushButton* export_subkey_button_;    ///< always shown; for the selection
  QPushButton* subkey_actions_button_;   ///< opens the selection's menu
  QAction* add_subkey_act_;              ///<
  QGraphicsOpacityEffect* detail_fade_;  ///< on while several are selected

  QAction* edit_subkey_act_;
  QAction* delete_subkey_act_;
  QAction* revoke_subkey_act_;
  QAction* modify_subkey_passphrase_act_;
  QAction* move_to_card_act_{};

  bool add_subkey_supported_ = false;
  bool add_adsk_supported_ = false;
  bool set_expire_supported_ = false;
  bool export_subkey_supported_ = false;
  bool delete_subkey_supported_ = false;
  bool revoke_subkey_supported_ = false;
  bool modify_subkey_passphrase_supported_ = false;
  bool move_to_card_supported_ = false;

  QLabel* expire_title_label_ = nullptr;
  QLabel* shared_title_label_ = nullptr;  ///< Shown only for a shared key
  QLabel* shared_var_label_ = nullptr;    ///< The other key pairs

  /**
   * @brief The other key pairs in the key database that carry @p s_key
   * too, as a subkey or as their primary; empty when only this one does.
   */
  auto other_key_pairs(const GpgSubKey& s_key) -> GpgKeyPtrList;

  /**
   * @brief A confirmation paragraph naming the other key pairs that
   * carry @p s_key, saying @p consequence about them; empty when none do.
   */
  auto shared_key_notice(const GpgSubKey& s_key, const QString& consequence)
      -> QString;

  /**
   * @brief Create a subkey list object
   *
   */
  void create_subkey_list();

  /**
   * @brief Create a subkey opera menu object
   *
   */
  void create_subkey_opera_menu();

  /**
   * @brief Get the selected subkey object
   *
   * @return const GpgSubKey&
   */
  auto get_selected_subkey() -> const GpgSubKey&;

  /**
   * @brief The keys selected in the list, in list order.
   */
  [[nodiscard]] auto selected_subkeys() const -> QList<GpgSubKey>;

  /**
   * @brief Position of @p s_key in the key, the primary being 0; -1 when it
   * is not part of the key.
   */
  [[nodiscard]] auto subkey_index(const GpgSubKey& s_key) const -> int;

  /**
   * @brief Whether @p s_key is the key pair's primary key.
   */
  [[nodiscard]] auto is_primary(const GpgSubKey& s_key) const -> bool;

  /**
   * @brief Select the rows of the keys @p fprs; the primary key's row when
   * none of them is listed.
   */
  void select_subkeys(const QStringList& fprs);

  /**
   * @brief Enable the action buttons and menu entries the selection allows.
   */
  void update_subkey_actions();
};

}  // namespace GpgFrontend::UI
