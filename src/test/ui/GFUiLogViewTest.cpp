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
#include "ui/dialog/LogViewDialog.h"

namespace GpgFrontend::Test {

namespace {

auto Entry(qint64 ms, const QString& text) -> GFLogEntry {
  GFLogEntry entry;
  entry.timestamp = QDateTime::fromMSecsSinceEpoch(ms);
  entry.type = QtInfoMsg;
  entry.formatted_message = text;
  return entry;
}

auto MarkOf(const GFLogEntry& entry) -> UI::LogViewMark {
  return {entry.timestamp, UI::LogViewLine(entry)};
}

}  // namespace

TEST(LogViewTest, NewEntriesAreFoundAfterTheLastOneShown) {
  const QList logs = {Entry(1, u"a"_s), Entry(2, u"b"_s), Entry(3, u"c"_s)};
  EXPECT_EQ(UI::LogEntriesAfter(logs, std::nullopt), 0);
  EXPECT_EQ(UI::LogEntriesAfter(logs, MarkOf(logs.at(1))), 2);
  EXPECT_EQ(UI::LogEntriesAfter(logs, MarkOf(logs.at(2))), 3);
}

TEST(LogViewTest, AFullRingBufferStillShowsWhatIsNew) {
  // Once full the buffer keeps its size while its entries move on: counting
  // entries saw nothing new from then on.
  const QList before = {Entry(1, u"a"_s), Entry(2, u"b"_s), Entry(3, u"c"_s)};
  const QList after = {Entry(2, u"b"_s), Entry(3, u"c"_s), Entry(4, u"d"_s)};
  ASSERT_EQ(before.size(), after.size());
  EXPECT_EQ(UI::LogEntriesAfter(after, MarkOf(before.last())), 2);
}

TEST(LogViewTest, AClearedViewStaysClearedOfOlderEntries) {
  // Clear View marks the newest entry; a refresh shows only what follows it,
  // and once the mark has left the buffer everything there is newer.
  const QList logs = {Entry(1, u"a"_s), Entry(2, u"b"_s), Entry(3, u"c"_s)};
  const auto cleared = MarkOf(logs.at(1));
  EXPECT_EQ(UI::LogEntriesAfter(logs, cleared), 2);

  const QList rotated = {Entry(5, u"e"_s), Entry(6, u"f"_s)};
  EXPECT_EQ(UI::LogEntriesAfter(rotated, cleared), 0);
}

TEST(LogViewTest, AnEntryIsKnownByItsTimeAndText) {
  const QList logs = {Entry(1, u"same"_s), Entry(2, u"same"_s)};
  EXPECT_EQ(UI::LogEntriesAfter(logs, MarkOf(logs.at(0))), 1);
  EXPECT_EQ(UI::LogEntriesAfter(logs, MarkOf(logs.at(1))), 2);
}

}  // namespace GpgFrontend::Test
