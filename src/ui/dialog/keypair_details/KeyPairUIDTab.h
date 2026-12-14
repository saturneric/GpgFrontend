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

class KeyPairUIDTab : public QWidget {
  Q_OBJECT

 public:
  /**
   * @brief Construct the user ID tab of a key's details.
   *
   * @param channel the key database the key is in
   * @param key the key shown
   * @param parent parent widget
   */
  KeyPairUIDTab(int channel, GpgKeyPtr key, QWidget* parent);

 signals:

  /**
   * @brief
   *
   */
  void SignalUpdateUIDInfo();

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
  void slot_refresh_uid_list();

  /**
   * @brief
   *
   */
  void slot_refresh_sig_list();

  /**
   * @brief
   *
   */
  void slot_add_sign_single();

  /**
   * @brief
   *
   */
  void slot_add_uid();

  /**
   * @brief
   *
   */
  void slot_del_uid();

  /**
   * @brief
   *
   */
  void slot_rev_uid();

  /**
   * @brief
   *
   */
  void slot_set_primary_uid();

  /**
   * @brief
   *
   */
  void slot_del_sign();

  /**
   * @brief Copy the selected certifications' signer fingerprints, one per
   * line (the key ID where the fingerprint is not known).
   */
  void slot_copy_signer_fingerprints();

  /**
   * @brief Ask the key server module to look up each selected certification's
   * signer whose key is not here.
   */
  void slot_import_signers();

  /**
   * @brief
   *
   */
  void slot_refresh_key();

 private:
  int current_gpg_context_channel_;
  GpgKeyPtr m_key_;
  QTableWidget* uid_list_{};                         ///<
  QTableWidget* sig_list_{};                         ///<
  QMenu* uid_popup_menu_{};                          ///<
  QMenu* sign_popup_menu_{};                         ///<
  QList<GpgUID> buffered_uids_;                      ///<
  QList<GpgKeySignature> buffered_signatures_;       ///<
  KeyCertifications certifications_;                 ///< of m_key_, by user ID

  QAction* set_primary_uid_act_;
  QAction* sign_uid_act_;
  QAction* rev_uid_act_;
  QAction* del_uid_act_;
  QAction* import_signers_act_{};  ///< null when no module can look keys up

  /**
   * @brief Create a uid list object
   *
   */
  void create_uid_list();

  /**
   * @brief Create a sign list object
   *
   */
  void create_sign_list();

  /**
   * @brief Create a uid popup menu object
   *
   */
  void create_uid_popup_menu();

  /**
   * @brief Create a sign popup menu object
   *
   */
  void create_sign_popup_menu();

  /**
   * @brief Get the sign selected object
   *
   * @return SignIdArgsListPtr
   */
  auto get_sign_selected() -> SignIdArgsList;

  /**
   * @brief The certifications selected in the signature list.
   */
  [[nodiscard]] auto selected_signatures() const -> QList<GpgKeySignature>;

  /**
   * @brief Whether @p sig is the key's own signature on its user ID, which
   * binds it rather than certifies it.
   */
  [[nodiscard]] auto is_self_signature(const GpgKeySignature& sig) const
      -> bool;

  /**
   * @brief Get the sign selected object
   *
   * @return SignIdArgsListPtr
   */
  auto get_selected_uid() -> const GpgUID&;
};

}  // namespace GpgFrontend::UI
