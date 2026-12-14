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

/**
 * @brief Which row of the owner-trust list (Undefined to Ultimate) to start
 * on for a key or key group: its level, or Undefined when the members of a
 * group disagree or it has none.
 *
 * @param levels the owner-trust level of the key, or of each member
 * @return the row, 0 (Undefined) to 4 (Ultimate)
 */
auto GF_UI_EXPORT OwnerTrustPreselection(const QList<int>& levels) -> int;

class SetOwnerTrustLevel : public QWidget {
  Q_OBJECT
 public:
  /**
   * @brief Set the Owner Trust Level object
   *
   * @param parent
   */
  explicit SetOwnerTrustLevel(QWidget* parent);

  /**
   * @brief The owner-trust levels a person picks from, in level order:
   * Undefined (1) to Ultimate (5), so a row's index plus one is its level.
   */
  static auto LevelNames() -> QStringList;

  /**
   * @brief Ask for an owner trust level for @p key and set it.
   *
   * @param channel the key database the key is in
   * @param key the key to change
   * @return true when a level was set, false when cancelled or it failed
   */
  auto Exec(int channel, const GpgAbstractKeyPtr& key) -> bool;
};

}  // namespace GpgFrontend::UI