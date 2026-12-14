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

#include "core/function/rpgp/RpgpContext.h"

#include "core/function/GFKeyDatabase.h"

namespace GpgFrontend {

RpgpContext::RpgpContext(const OpenPGPContextInitArgs& args, int channel)
    : OpenPGPContext(args, channel) {}

RpgpContext::~RpgpContext() = default;

auto RpgpContext::KeyDatabase() -> QSharedPointer<GFKeyDatabase> {
  return key_db_;
}

auto RpgpContext::init(const OpenPGPContextInitArgs& args) -> bool {
  // Right after the common checks, as nothing else runs in between: a
  // deletion that takes the folder meanwhile refuses the open, and the
  // shorter that window, the less often an open loses the folder to one.
  // Published only once Init() has started its owner thread, so no other
  // thread sees the database half set up. Shared with any other context on
  // the same directory, which has already initialised it.
  key_db_ = AcquireKeyDatabaseSession(KeyDBPath());
  if (key_db_ == nullptr) {
    LOG_E() << "cannot open the key database, channel:" << GetChannel()
            << ", key db name:" << KeyDBName()
            << ", key db path:" << KeyDBPath();
    return false;
  }
  return OpenPGPContext::init(args);
}

auto RpgpKeyDatabase(OpenPGPContext& ctx) -> QSharedPointer<GFKeyDatabase> {
  auto* rpgp = dynamic_cast<RpgpContext*>(&ctx);
  return rpgp != nullptr ? rpgp->KeyDatabase() : nullptr;
}

}  // namespace GpgFrontend
