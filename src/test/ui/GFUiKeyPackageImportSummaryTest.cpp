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
#include "ui/dialog/import_export/KeyPackageImportSummary.h"

namespace GpgFrontend::Test {

namespace {

using UI::BuildKeyPackageImportReviewRows;
using UI::KeyPackageImportChoice;
using UI::KeyPackageImportFile;

auto Good(const QString& path, qint64 bytes) -> KeyPackageImportFile {
  return {path, true, true, bytes};
}

/// Both files present and small, the PIN typed.
auto Ready() -> KeyPackageImportChoice {
  KeyPackageImportChoice choice;
  choice.package = Good("/a/pkg.gfpack", 900);
  choice.key_file = Good("/b/pkg.key", 300);
  choice.pin_entered = true;
  choice.keys_selected = 1;
  return choice;
}

}  // namespace

TEST(KeyPackageImportSummaryTest, TheReviewNamesBothFiles) {
  const auto rows = BuildKeyPackageImportReviewRows(Ready());
  ASSERT_EQ(rows.size(), 2);
  EXPECT_EQ(rows[0].value, QDir::toNativeSeparators("/a/pkg.gfpack"));
  EXPECT_EQ(rows[1].value, QDir::toNativeSeparators("/b/pkg.key"));
  EXPECT_TRUE(rows[0].path);

  const auto empty = BuildKeyPackageImportReviewRows({});
  EXPECT_TRUE(empty[0].dimmed);
  EXPECT_FALSE(empty[0].path);
}

TEST(KeyPackageImportSummaryTest, APlainPackagesReviewNamesOnlyThePackage) {
  auto choice = Ready();
  choice.key_file = {};
  choice.needs_key_file = false;
  EXPECT_EQ(BuildKeyPackageImportReviewRows(choice).size(), 1);
}

}  // namespace GpgFrontend::Test
