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

#include <QTemporaryDir>

#include "MobileTest.h"
#include "openpgpapi/ApiApps.h"
#include "openpgpapi/ApiKeys.h"

namespace GpgFrontend::Test::Mobile {

using GpgFrontend::Mobile::AddressOf;
using GpgFrontend::Mobile::ApiAppStatus;
using GpgFrontend::Mobile::KeyIdOfFingerprint;

namespace {

constexpr auto kCaller = "com.example.mail";

}  // namespace

TEST(OpenPgpApiKeysTest, AddressesAndKeyIds) {
  EXPECT_EQ(AddressOf("Alice <Alice@Example.org>"), "alice@example.org");
  EXPECT_EQ(AddressOf(" bob@example.org "), "bob@example.org");
  EXPECT_EQ(AddressOf("No Address"), QString());

  const auto v4 = QStringLiteral("3B20B337A988D2C9917D0F33BDB8BB6BDDFA8497");
  EXPECT_EQ(KeyIdOfFingerprint(v4), "BDB8BB6BDDFA8497");
  const auto v6 = QStringLiteral(
      "CB186C4F0609A697E4D52DFA6C722B0C1F1E27C18A56708F6525EC27BAD9ACC9");
  EXPECT_EQ(KeyIdOfFingerprint(v6), "CB186C4F0609A697");
  EXPECT_EQ(KeyIdOfFingerprint("bdb8bb6bddfa8497"), "BDB8BB6BDDFA8497");
  EXPECT_EQ(KeyIdOfFingerprint("not hex"), QString());
  // The API's longs are signed: a high bit set is a negative id.
  EXPECT_LT(GpgFrontend::Mobile::ApiKeyIdOf("BDB8BB6BDDFA8497"), 0);
}

TEST(OpenPgpApiAppsTest, AllowedByPackageAndCertificate) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  QSettings settings(dir.filePath("settings.ini"), QSettings::IniFormat);
  using GpgFrontend::Mobile::AllowApiApp;
  using GpgFrontend::Mobile::CheckApiApp;
  using GpgFrontend::Mobile::ForgetApiApp;
  using GpgFrontend::Mobile::ReadApiApps;

  EXPECT_EQ(CheckApiApp(settings, kCaller, "ab12"), ApiAppStatus::kUNKNOWN);
  const auto now = QDateTime::currentDateTimeUtc();
  AllowApiApp(settings, kCaller, "ab12", "Mail", now);
  EXPECT_EQ(CheckApiApp(settings, kCaller, "AB12"), ApiAppStatus::kALLOWED);
  EXPECT_EQ(CheckApiApp(settings, kCaller, "CD34"), ApiAppStatus::kREPLACED);

  // Allowed again as the new one: in place of the old.
  AllowApiApp(settings, kCaller, "CD34", "Mail", now);
  ASSERT_EQ(ReadApiApps(settings).size(), 1);
  EXPECT_EQ(CheckApiApp(settings, kCaller, "CD34"), ApiAppStatus::kALLOWED);

  ForgetApiApp(settings, kCaller);
  EXPECT_TRUE(ReadApiApps(settings).isEmpty());
  EXPECT_EQ(CheckApiApp(settings, kCaller, "CD34"), ApiAppStatus::kUNKNOWN);
}

}  // namespace GpgFrontend::Test::Mobile
