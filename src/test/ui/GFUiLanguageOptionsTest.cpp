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

#include <QTranslator>
#include <array>

#include "GpgFrontendTest.h"
#include "core/utils/BuildInfoUtils.h"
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

// A count is said with tr()'s plural form and spelled out by the English
// catalog, which sits beneath every language: a source missing there shows
// "1 file(s)" in English and in every language without the entry.
TEST(LanguageOptionsTest, TheEnglishCatalogSpellsOutCounts) {
  QTranslator english;
  ASSERT_TRUE(english.load(QLocale(u"en_US"_s), GetProjectName(), u"."_s,
                           u":/i18n"_s, u".qm"_s));

  struct Count {
    const char* context;
    const char* source;
    const char* one;
    const char* three;
  };
  const std::array<Count, 15> counts{{
      {"GpgFrontend::UI::KeySetExpireDateDialog", "%n year(s)", "1 year",
       "3 years"},
      {"GpgFrontend::UI::KeySetExpireDateDialog", "%n month(s)", "1 month",
       "3 months"},
      {"GpgFrontend::UI::KeySetExpireDateDialog", "%n day(s)", "1 day",
       "3 days"},
      {"GpgFrontend::UI::KeyGroupMetadataRules", "%n key(s)", "1 key",
       "3 keys"},
      {"GpgFrontend::UI::KeyGroupMetadataRules", "%n nested group(s)",
       "1 nested group", "3 nested groups"},
      {"GpgFrontend::UI::KeyGroupMetadataRules",
       "%n member(s) are no longer in your keyring.", "1 member is",
       "3 members are"},
      {"GpgFrontend::UI::KeyGroupMetadataRules",
       "%n checked key(s) will be added to this group.", "1 checked key will",
       "3 checked keys will"},
      {"GpgFrontend::UI::FileTreeView", "Move %n item(s) to \"%1\"?",
       "Move 1 item to", "Move 3 items to"},
      {"GpgFrontend::UI::FileTreeView", "Copy %n item(s) to \"%1\"?",
       "Copy 1 item to", "Copy 3 items to"},
      {"GpgFrontend::UI::FileTreeView", "... and %n more.", "... and 1 more.",
       "... and 3 more."},
      {"GpgFrontend::UI::FileTreeView", "%n path(s) copied to clipboard.",
       "1 path copied", "3 paths copied"},
      {"GpgFrontend::UI::FilePage", "%n selected", "1 selected", "3 selected"},
      {"GpgFrontend::UI::QuitDialog",
       "%n file(s) contain unsaved information.<br/>Save the changes before "
       "closing?",
       "1 file contains", "3 files contain"},
      {"GpgFrontend::UI::LogViewDialog", "%n entries", "1 entry", "3 entries"},
      {"GpgFrontend::UI::KeyGenerationTab",
       "Add back %n missing built-in profile(s)? Your own profiles stay as "
       "they are.",
       "Add back 1 missing built-in profile?",
       "Add back 3 missing built-in profiles?"},
  }};

  for (const auto& count : counts) {
    const auto one = english.translate(count.context, count.source, nullptr, 1)
                         .replace(u"%n"_s, u"1"_s);
    const auto three =
        english.translate(count.context, count.source, nullptr, 3)
            .replace(u"%n"_s, u"3"_s);
    EXPECT_TRUE(one.startsWith(QString::fromUtf8(count.one)))
        << count.source << " -> " << one.toStdString();
    EXPECT_TRUE(three.startsWith(QString::fromUtf8(count.three)))
        << count.source << " -> " << three.toStdString();
  }
}

}  // namespace GpgFrontend::Test
