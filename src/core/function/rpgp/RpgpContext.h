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

namespace GpgFrontend {

/**
 * @brief The context of an rPGP channel: the engine-neutral context plus the
 * key database session rPGP keeps its keys in.
 *
 * Built by BuildOpenPGPContextRpgpImpl(). Code outside the rPGP engine has no
 * use for the session; it reaches it through RpgpKeyDatabase().
 */
class GF_CORE_EXPORT RpgpContext : public OpenPGPContext {
 public:
  /**
   * @brief Construct the context of @p channel; Initialize() opens the
   * database.
   *
   * @param args engine, database, and flag configuration
   * @param channel singleton channel identifier
   */
  explicit RpgpContext(const OpenPGPContextInitArgs& args, int channel);

  ~RpgpContext();

  /**
   * @brief The key database session of this context.
   *
   * @return the session; null when the database did not open
   */
  auto KeyDatabase() -> QSharedPointer<GFKeyDatabase>;

 protected:
  /**
   * @brief Opens the key database session, once the common part has checked
   * the folder and marked it open.
   */
  auto init(const OpenPGPContextInitArgs& args) -> bool override;

 private:
  // Released before the base context's mark that the folder is open, so the
  // folder is marked open until its database has closed.
  QSharedPointer<GFKeyDatabase> key_db_;
};

/**
 * @brief The rPGP key database session of @p ctx.
 *
 * @return the session; null when @p ctx is not an rPGP context (a context of
 * another engine, or a placeholder for a channel that was never built) or its
 * database did not open
 */
auto GF_CORE_EXPORT RpgpKeyDatabase(OpenPGPContext& ctx)
    -> QSharedPointer<GFKeyDatabase>;

}  // namespace GpgFrontend
