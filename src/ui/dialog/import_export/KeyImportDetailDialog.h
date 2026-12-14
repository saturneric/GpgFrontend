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

#include "core/function/openpgp/KeyImportExportOperation.h"
#include "ui/dialog/GeneralDialog.h"
#include "ui/function/UIStyle.h"

namespace GpgFrontend {
class GpgImportInformation;
}

namespace GpgFrontend::UI {

/**
 * @brief What a key import did: the counts, and one row per key, those that
 * failed included. Shows itself; with nothing considered it only says so.
 */
class KeyImportDetailDialog : public GeneralDialog {
  Q_OBJECT

 public:
  /**
   * @brief Construct a new Key Import Detail Dialog object
   *
   * @param result
   * @param automatic
   * @param parent
   */
  explicit KeyImportDetailDialog(int channel,
                                 QSharedPointer<GpgImportInformation> result,
                                 QWidget* parent = nullptr);

 protected:
  /**
   * @brief
   *
   * @param event
   */
  void showEvent(QShowEvent* event) override;

 private:
  /**
   * @brief The badge, headline and one-line summary of the import.
   *
   * @return the layout to put at the top
   */
  auto create_header() -> QLayout*;

  /**
   * @brief The import's counts, side by side, the zeros left out.
   *
   * @return the row
   */
  auto create_counts_row() -> QWidget*;

  /**
   * @brief One row per key, failed ones included.
   */
  void create_keys_table();

  /**
   * @brief Size the columns to what they say, but never let a long name or
   * email push the rest out of sight. Every divider stays draggable.
   */
  void fit_columns();

  /**
   * @brief The fingerprint of the key in @p row; empty if there is none.
   */
  [[nodiscard]] auto fingerprint_of_row(int row) const -> QString;

  /**
   * @brief Open the details of the key in @p row, if it is in the database.
   */
  void show_key_details(int row);

  /**
   * @brief The menu for the key in @p row: details and copying.
   */
  void show_row_menu(const QPoint& pos);

  /**
   * @brief Create a button box object
   *
   */
  void create_button_box();

  /**
   * @brief Get the status string object
   *
   * @param keyStatus
   * @return QString
   */
  static auto get_status_string(int) -> QString;

  /**
   * @brief Get the text tone associated with a key status
   *
   * @param keyStatus
   * @return TextTone
   */
  static auto get_status_tone(int) -> TextTone;

  QTableWidget* keys_table_{};      ///<
  QDialogButtonBox* button_box_{};  ///<

  int current_gpg_context_channel_;
  QSharedPointer<GpgImportInformation> m_result_;  ///<
};
}  // namespace GpgFrontend::UI
