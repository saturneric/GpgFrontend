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

#include <functional>

#include "core/typedef/GpgTypedef.h"

namespace GpgFrontend::Test {

/// What an asynchronous operation reported to its callback.
struct OperationOutcome {
  GFError err;
  DataObjectPtr object;
};

/**
 * @brief Start an asynchronous operation and wait up to timeout_ms for its
 * callback.
 *
 * @p start receives the callback to hand to the operation. The result is kept
 * in shared state, never in the caller's frame, and a timeout aborts the test
 * program like RunWithin(): the abandoned operation is still running, and a
 * test that returned would leave it a frame that no longer exists.
 */
auto RunOperationWithin(const std::function<void(GFOperationCallback)>& start,
                        int timeout_ms) -> OperationOutcome;

/**
 * @brief Remove every key group on @p channel.
 *
 * Key groups persist in the open profile's durable cache, keyed by the
 * context's database. A test fixture owns no groups of its own, so whatever is
 * there either came from the last test or was left by an earlier run.
 */
void RemoveAllKeyGroups(int channel);

}  // namespace GpgFrontend::Test
