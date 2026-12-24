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

#include "core/function/openpgp/OpenPGPContext.h"
#include "core/typedef/GpgTypedef.h"
#include "ui/dialog/GeneralDialog.h"
#include "ui/function/ShowKeyDetails.h"

namespace GpgFrontend::UI {

class KeyDetailsDialog : public GeneralDialog {
  Q_OBJECT

 public:
  explicit KeyDetailsDialog(int channel, const GpgKeyPtr& key,
                            QWidget* parent = nullptr,
                            KeyDetailsPage page = KeyDetailsPage::kDEFAULT);

 private:
  QTabWidget* tab_widget_{};
  int current_gpg_context_channel_;

  /**
   * @brief Name the key database in the title, by name and id.
   *
   * Not by channel: the channel is only where this run opened the database
   * and changes with every apply, while the name and id are what the user
   * sees in the key list and the settings.
   */
  void update_title();

  /**
   * @brief Read the photo IDs of @p key off the GUI thread, and add their
   * tab right after @p after when there are any.
   *
   * @param key the key on show
   * @param after the tab the photo tab follows
   */
  void load_photo_tab(const GpgKeyPtr& key, QWidget* after);
};
}  // namespace GpgFrontend::UI
