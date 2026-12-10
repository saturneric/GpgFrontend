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

#include <QByteArray>
#include <QLocale>
#include <QString>
#include <array>

#include "GFModuleConvert.h"
#include "GFModuleWipe.h"
#include "GFSDK.hpp"

/**
 * @file ModuleRuntimeHelpersTest.cpp
 * @brief The small helpers modules share instead of each writing their own.
 *
 * None of them needs a context, so no host table is installed here.
 */

namespace {

using namespace Qt::StringLiterals;

// --- formatting --------------------------------------------------------------

// Each argument used to go in with its own arg() call, which scans the text
// substituted so far too: a value holding %2 got the next argument spliced
// into it.
TEST(ModuleHelpersTest, ASubstitutedValueIsNotSubstitutedInto) {
  EXPECT_EQ(FormatString(u"reply: %1, size: %2"_s, u"search?q=a%2Fb"_s, 7),
            u"reply: search?q=a%2Fb, size: 7"_s);
  EXPECT_EQ(FormatString(u"%1 %2 %3"_s, std::string("%3"), "%2", 1.5),
            u"%3 %2 1.5"_s);
  EXPECT_EQ(FormatString(u"only %1"_s, 42), u"only 42"_s);
  EXPECT_EQ(FormatString(u"none"_s), u"none"_s);
}

// --- key IDs -----------------------------------------------------------------

TEST(ModuleHelpersTest, AV4FingerprintEndsWithItsKeyId) {
  EXPECT_EQ(gf::sdk::KeyIdOfFingerprint(
                u"9F8E7D6C5B4A39281716151413121110AABBCCDD"_s),
            u"13121110AABBCCDD"_s);
}

TEST(ModuleHelpersTest, AV6FingerprintStartsWithItsKeyId) {
  // RFC 9580 5.5.4.3: a v6 key ID is the high 64 bits of the fingerprint.
  const auto fingerprint =
      u"CB186C4F0609A697E4D52DFA6C722B0C1F1E27C18A56708F6525EC27BAD9ACC9"_s;
  EXPECT_EQ(gf::sdk::KeyIdOfFingerprint(fingerprint), u"CB186C4F0609A697"_s);
}

TEST(ModuleHelpersTest, WhitespaceInAFingerprintIsIgnored) {
  EXPECT_EQ(gf::sdk::KeyIdOfFingerprint(
                u"9F8E 7D6C 5B4A 3928 1716  1514 1312 1110 AABB CCDD"_s),
            u"13121110AABBCCDD"_s);
}

TEST(ModuleHelpersTest, AKeyIdComesBackAsItIs) {
  EXPECT_EQ(gf::sdk::KeyIdOfFingerprint(u"13121110AABBCCDD"_s),
            u"13121110AABBCCDD"_s);
  EXPECT_TRUE(gf::sdk::KeyIdOfFingerprint(QString()).isEmpty());
}

// --- sizes -------------------------------------------------------------------

TEST(ModuleHelpersTest, HumanSizeWritesSizesAsTheHostDoes) {
  for (const qint64 bytes : {0LL, 1LL, 1023LL, 1536LL, 10LL * 1024 * 1024}) {
    EXPECT_EQ(gf::sdk::HumanSize(bytes),
              QLocale().formattedDataSize(bytes, 1,
                                          QLocale::DataSizeTraditionalFormat))
        << bytes;
  }
}

// --- wiping ------------------------------------------------------------------

TEST(ModuleHelpersTest, TheLastReferenceIsOverwritten) {
  QByteArray bytes("secret-bytes");
  bytes.detach();

  EXPECT_TRUE(gf::sdk::WipeIfDetached(bytes));
  EXPECT_TRUE(bytes.isEmpty());

  // Nothing to overwrite, and nothing to crash on.
  QByteArray empty;
  EXPECT_FALSE(gf::sdk::WipeIfDetached(empty));
}

TEST(ModuleHelpersTest, ASharedBufferIsOnlyReleased) {
  QByteArray bytes("secret-bytes");
  bytes.detach();
  const QByteArray other = bytes;  // the same storage, referenced twice

  EXPECT_FALSE(gf::sdk::WipeIfDetached(bytes));
  EXPECT_TRUE(bytes.isEmpty());
  EXPECT_EQ(other, QByteArray("secret-bytes"))
      << "wiping one holder erased bytes the other still needed";
}

TEST(ModuleHelpersTest, TextIsWipedTheSameWay) {
  QString text = u"secret-text"_s;
  text.detach();
  EXPECT_TRUE(gf::sdk::WipeIfDetached(text));
  EXPECT_TRUE(text.isEmpty());

  QString shared = u"secret-text"_s;
  shared.detach();
  const QString other = shared;
  EXPECT_FALSE(gf::sdk::WipeIfDetached(shared));
  EXPECT_EQ(other, u"secret-text"_s);
}

TEST(ModuleHelpersTest, SecureZeroClearsEveryByte) {
  std::array<char, 8> buffer{'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h'};
  gf::sdk::SecureZero(buffer.data(), buffer.size());
  for (const auto c : buffer) EXPECT_EQ(c, 0);

  // Nothing to do, and nothing to crash on.
  gf::sdk::SecureZero(nullptr, 4);
  gf::sdk::SecureZero(buffer.data(), 0);
}

}  // namespace
