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
#include "core/GFConstants.h"
#include "core/model/KeyDatabaseInfo.h"
#include "ui/dialog/settings/SettingsKeyDatabases.h"

namespace GpgFrontend::Test {

// An external database pointed at another folder is another database: its
// groups and categories are filed under the id and must not follow the entry.
TEST(KeyDatabaseRepointTest, ANewFolderGetsANewId) {
  KeyDatabaseInfo info;
  info.id = "external-db";
  info.path = "/srv/keys/a";

  EXPECT_EQ(UI::RepointedKeyDatabaseId(info, "/srv/keys/a"), info.id);
  EXPECT_EQ(UI::RepointedKeyDatabaseId(info, "/srv/keys/a/"), info.id);

  const auto other = UI::RepointedKeyDatabaseId(info, "/srv/keys/b");
  EXPECT_FALSE(other.isEmpty());
  EXPECT_NE(other, info.id);
  EXPECT_NE(other, QString::fromLatin1(kDefaultKeyDatabaseId));
}

}  // namespace GpgFrontend::Test
