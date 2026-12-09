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

#include "core/utils/IOUtils.h"
#include "shell/rules/KeyBackupRules.h"

namespace GpgFrontend::Test {

using Shell::KeyBackup;
using Shell::NormalizeKeyBackupCode;

namespace {

constexpr auto kCode = "5541-7236-3044-3393-3075-9707-6125-3434-7582";

auto Normalized(const KeyBackup& backup, const char* typed) -> QByteArray {
  return NormalizeKeyBackupCode(backup, GFBuffer(typed)).ConvertToQByteArray();
}

}  // namespace

TEST(ShellKeyBackupRulesTest, AnOpenKeychainBackupIsRecognised) {
  auto [ok, data] =
      ReadFileGFBuffer(":/test/openkeychain/okc_ecc_backup.sec.pgp");
  ASSERT_TRUE(ok);
  const auto backup = Shell::ReadKeyBackup(data);
  ASSERT_TRUE(backup.has_value());
  EXPECT_TRUE(backup->numeric_9x4);
  EXPECT_EQ(backup->code_begins, u"55"_s);
}

TEST(ShellKeyBackupRulesTest, KeysAndOtherDataAreNoBackup) {
  auto [ok, keys] = ReadFileGFBuffer(":/test/openkeychain/okc_ecc_secret.asc");
  ASSERT_TRUE(ok);
  EXPECT_FALSE(Shell::ReadKeyBackup(keys).has_value());
  EXPECT_FALSE(Shell::ReadKeyBackup(GFBuffer(QString("hello"))).has_value());
  EXPECT_FALSE(Shell::ReadKeyBackup(GFBuffer()).has_value());
}

TEST(ShellKeyBackupRulesTest, ABackupCodeIsTypedAnyWay) {
  const KeyBackup okc{.numeric_9x4 = true};
  EXPECT_EQ(Normalized(okc, kCode), kCode);
  EXPECT_EQ(Normalized(okc, "554172363044339330759707612534347582"), kCode);
  EXPECT_EQ(Normalized(okc, " 5541 7236 3044 3393 3075 9707 6125 3434 7582\n"),
            kCode);
  EXPECT_EQ(Normalized(okc, "5541-7236 3044-339330759707-6125-3434-7582"),
            kCode);
}

TEST(ShellKeyBackupRulesTest, AnythingElseIsLeftAsTyped) {
  const KeyBackup okc{.numeric_9x4 = true};
  // Too few, too many, or not digits: no code of this form, so it is tried
  // as it is.
  EXPECT_EQ(Normalized(okc, "5541-7236"), "5541-7236");
  EXPECT_EQ(Normalized(okc, "5541723630443393307597076125343475821"),
            "5541723630443393307597076125343475821");
  EXPECT_EQ(Normalized(okc, "55417236304433933075970761253434758x"),
            "55417236304433933075970761253434758x");
  // A backup with an ordinary password is never rewritten.
  EXPECT_EQ(Normalized(KeyBackup{}, "554172363044339330759707612534347582"),
            "554172363044339330759707612534347582");
}

TEST(ShellKeyBackupRulesTest, WipingTheResultLeavesWhatWasTyped) {
  for (const bool numeric : {false, true}) {
    KeyBackup backup;
    backup.numeric_9x4 = numeric;
    const GFBuffer typed("not a backup code");
    auto code = NormalizeKeyBackupCode(backup, typed);
    code.Zeroize();
    EXPECT_EQ(typed, "not a backup code");
  }
}

TEST(ShellKeyBackupRulesTest, ThePromptSaysWhatToEnter) {
  const auto okc = Shell::KeyBackupCodePrompt(
      KeyBackup{.numeric_9x4 = true, .code_begins = u"55"_s});
  EXPECT_FALSE(okc.title.isEmpty());
  EXPECT_TRUE(okc.text.contains(u"55"_s));
  EXPECT_FALSE(Shell::KeyBackupCodePrompt(KeyBackup{}).text.isEmpty());
}

TEST(ShellKeyBackupRulesTest, EveryProblemIsSaid) {
  EXPECT_TRUE(Shell::DescribeKeyBackupProblem(Shell::KeyBackupProblem::kNone)
                  .text.isEmpty());
  for (const auto problem : {Shell::KeyBackupProblem::kWrongCode,
                             Shell::KeyBackupProblem::kNoKeys}) {
    const auto words = Shell::DescribeKeyBackupProblem(problem);
    EXPECT_FALSE(words.title.isEmpty());
    EXPECT_FALSE(words.text.isEmpty());
  }
}

}  // namespace GpgFrontend::Test
