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

#include <gtest/gtest.h>

#include "GpgFrontendTest.h"

namespace GpgFrontend::Test {

class RpgpCoreTest : public ::testing::Test {
 public:
  /**
   * @brief Set the Up Test Suite object
   *
   */
  static void SetUpTestSuite();

  /**
   * @brief
   *
   */
  static void TearDownTestSuite();

  /**
   * @brief Set the Up object
   *
   */
  void SetUp() override;

  /**
   * @brief
   *
   */
  void TearDown() override;

 protected:
  static bool is_rpgp_available;

  /// The engine is there but its context could not be set up: a broken
  /// setup, which fails the suite instead of skipping it.
  static bool context_failed;
};

}  // namespace GpgFrontend::Test