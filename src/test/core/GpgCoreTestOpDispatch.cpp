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

#include <gtest/gtest.h>

#include <tuple>

#include "core/function/openpgp/helper/Op.h"
#include "core/utils/GpgUtils.h"

namespace GpgFrontend::Test {

// An operation no engine may run used to return a default-constructed result,
// and a default GpgError, alone or first in a tuple, reads as success.
TEST(OpDispatchTest, AnUnsupportedOperationNeverReadsAsSuccess) {
  EXPECT_EQ(CheckGpgError(NotSupportedResult<GpgError>()),
            GPG_ERR_NOT_SUPPORTED);

  const auto [err, buffer] = NotSupportedResult<std::tuple<GpgError, int>>();
  EXPECT_EQ(CheckGpgError(err), GPG_ERR_NOT_SUPPORTED);
  EXPECT_EQ(buffer, 0);

  EXPECT_FALSE(NotSupportedResult<bool>());
}

// An operation that answers through a callback (the folder operations) used
// to return nothing when refused, and its caller waited for an answer forever.
TEST(OpDispatchTest, AnUnsupportedOperationAnswersItsCallback) {
  int calls = 0;
  GpgError seen = GPG_ERR_NO_ERROR;
  const GpgOperationCallback cb = [&](GpgError err, const DataObjectPtr&) {
    ++calls;
    seen = err;
  };
  AnswerCallbacksNotSupported(QString("in"), true, cb, 3);
  EXPECT_EQ(calls, 1);
  EXPECT_EQ(seen, GPG_ERR_NOT_SUPPORTED);

  // No callback, or an empty one: nothing to answer.
  AnswerCallbacksNotSupported(QString("in"), GpgOperationCallback{});
  EXPECT_EQ(calls, 1);
}

}  // namespace GpgFrontend::Test
