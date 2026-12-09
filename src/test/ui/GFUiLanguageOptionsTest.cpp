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

#include "GpgFrontendTest.h"
#include "shell/present/TranslationUtils.h"

namespace GpgFrontend::Test {

// The language box adds these as they come, so the order is the shell's.
TEST(LanguageOptionsTest, LanguagesComeBackSortedByNativeName) {
  const auto entries = AvailableUILanguages();
  for (int i = 1; i < entries.size(); ++i) {
    EXPECT_LE(entries[i - 1].second.localeAwareCompare(entries[i].second), 0)
        << entries[i - 1].second.toStdString() << " should not follow "
        << entries[i].second.toStdString();
  }
}

// The system default carries the empty key and is pinned to the top by each
// settings page, so it must not come from here.
TEST(LanguageOptionsTest, TheSystemDefaultIsNotAmongTheLanguages) {
  for (const auto& entry : AvailableUILanguages()) {
    EXPECT_FALSE(entry.first.isEmpty());
  }
}

}  // namespace GpgFrontend::Test
