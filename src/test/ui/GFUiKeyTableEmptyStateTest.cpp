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

#include <QItemSelectionModel>

#include "GpgFrontendTest.h"
#include "core/model/GpgKey.h"
#include "ui/widgets/KeyTable.h"
#include "ui/widgets/KeyTableEmptyState.h"

namespace GpgFrontend::Test {

namespace {

using UI::DescribeKeyTableEmptyState;
using UI::KeyTableEmptyReason;

/// @p count key pairs, each its own primary key and nothing else.
auto PlainKeys(int count) -> GpgAbstractKeyPtrList {
  GpgAbstractKeyPtrList keys;
  for (int i = 0; i < count; ++i) {
    GFKeyMetadata meta;
    meta.fpr = QString(39, QLatin1Char('A')) + QString::number(i);
    meta.key_id = meta.fpr.right(16);
    meta.key_ver = 4;
    GFSubKeyMetadata primary;
    primary.fpr = meta.fpr;
    primary.key_id = meta.key_id;
    meta.subkeys.append(primary);
    keys.append(QSharedPointer<GpgKey>::create(meta));
  }
  return keys;
}

}  // namespace

TEST(KeyTableEmptyStateTest, OnlyTheNoMatchMessageQuotesTheSearchTerm) {
  EXPECT_TRUE(
      DescribeKeyTableEmptyState(KeyTableEmptyReason::kNoSearchMatch, "alice")
          .contains("alice"));

  for (const auto reason :
       {KeyTableEmptyReason::kKeyringEmpty, KeyTableEmptyReason::kCategoryEmpty,
        KeyTableEmptyReason::kFilteredOut}) {
    EXPECT_FALSE(DescribeKeyTableEmptyState(reason, "alice").contains("alice"));
  }
}

TEST(KeyTableEmptyStateTest, EveryReasonWorthShowingHasAMessage) {
  // A missing case would paint nothing, leaving the blank table the message
  // exists to explain.
  for (const auto reason :
       {KeyTableEmptyReason::kKeyringEmpty, KeyTableEmptyReason::kNoSearchMatch,
        KeyTableEmptyReason::kCategoryEmpty,
        KeyTableEmptyReason::kFilteredOut}) {
    EXPECT_FALSE(DescribeKeyTableEmptyState(reason, "x").isEmpty());
  }
}

TEST(KeyTableEmptyStateTest, NotEmptyHasNoMessage) {
  EXPECT_TRUE(DescribeKeyTableEmptyState(KeyTableEmptyReason::kNotEmpty, "x")
                  .isEmpty());
}

// A refresh brings the selection back as one change. It selected one row at a
// time, and the key manager re-evaluated every action once per selected key.
TEST(KeyTableSelectionTest, ARefreshRestoresTheSelectionInOneChange) {
  RunOnMainThread([] {
    const auto keys = PlainKeys(6);
    UI::KeyTable table(
        nullptr,
        QSharedPointer<GpgKeyTableModel>::create(kRpgpChannelForUnitTest, keys),
        GpgKeyTableDisplayMode::kALL, GpgKeyTableColumn::kALL);
    table.selectAll();
    ASSERT_EQ(table.GetSelectedKeys().size(), keys.size());

    int changes = 0;
    QObject::connect(table.selectionModel(),
                     &QItemSelectionModel::selectionChanged,
                     [&changes]() { ++changes; });

    table.RefreshModel(QSharedPointer<GpgKeyTableModel>::create(
        kRpgpChannelForUnitTest, keys));

    EXPECT_EQ(table.GetSelectedKeys().size(), keys.size());
    // One change clears the old selection, one brings it back.
    EXPECT_LE(changes, 2);
  });
}

}  // namespace GpgFrontend::Test
