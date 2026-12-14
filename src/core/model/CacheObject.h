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

namespace GpgFrontend {

class GF_CORE_EXPORT CacheObject : public QJsonDocument {
 public:
  /**
   * @brief Construct a new Cache Object object
   *
   * @param cache_name
   */
  explicit CacheObject(QString cache_name);

  /**
   * @brief Destroy the Cache Object object
   *
   */
  ~CacheObject();

  // Written back in the destructor, so a copy would write too and the last
  // one destroyed would win.
  CacheObject(const CacheObject&) = delete;
  auto operator=(const CacheObject&) -> CacheObject& = delete;

 private:
  QString cache_name_;      ///<
  QJsonDocument original_;  ///< as loaded; written back only if it changed
};

}  // namespace GpgFrontend