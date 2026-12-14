/**
 * Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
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

#include "core/function/openpgp/helper/Async.h"
#include "core/model/GpgEncryptResult.h"
#include "core/utils/GpgUtils.h"

namespace GpgFrontend {

/**
 * @brief Refuses encrypting to @p keys when any of them is disabled, or is a
 * key group with a member that is disabled or missing.
 *
 * Every engine is handed the keys converted to its recipients, and the
 * conversion leaves those out without a word: the data would go out without
 * them. Refused instead, naming them.
 *
 * @param channel the channel the keys belong to
 * @param keys the recipients asked for
 * @param fill puts the result naming them into the data object, in the shape
 *        the operation fills it
 */
inline auto UsableRecipientsGuard(
    int channel, GpgAbstractKeyPtrList keys,
    std::function<void(const DataObjectPtr&, const GpgEncryptResult&)> fill)
    -> OpGuard {
  return [channel, keys = std::move(keys),
          fill = std::move(fill)](const DataObjectPtr& data_object) -> GFError {
    const auto unusable = UnusableRecipientsResult(channel, keys);
    if (unusable.invalid_recipients.isEmpty()) return {};
    fill(data_object, GpgEncryptResult(unusable));
    return GFError::Application(GFErrorCode::kUNUSABLE_PUBLIC_KEY);
  };
}

}  // namespace GpgFrontend
