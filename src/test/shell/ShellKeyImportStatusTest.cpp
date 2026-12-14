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

#include "core/model/GpgImportInformation.h"
#include "shell/present/KeyImportStatus.h"

namespace GpgFrontend::Test {

using Shell::DescribeKeyImportStatus;
using Shell::KeyImportChange;
using Shell::KeyImportChangeOf;
using Shell::KeyImportCount;
using Shell::KeyImportCounts;
using Shell::KeyImportCountTone;
using Shell::KeyImportOutcome;
using Shell::KeyImportOutcomeOf;
using Shell::SecretPartsAddedOf;

TEST(ShellKeyImportStatusTest, EveryChangeToAKeyIsSaid) {
  // A user ID and a signature together: both, not only the larger bit.
  EXPECT_EQ(DescribeKeyImportStatus(2 | 4),
            u"Public, New UID, New Signature"_s);
  EXPECT_EQ(DescribeKeyImportStatus(16 | 2 | 8),
            u"Private, New UID, New Subkey"_s);
  EXPECT_EQ(KeyImportChangeOf(2 | 4), KeyImportChange::kUpdated);
}

TEST(ShellKeyImportStatusTest, ANewKeyIsNewWhateverElseCameWithIt) {
  EXPECT_EQ(DescribeKeyImportStatus(1), u"Public, New Key"_s);
  EXPECT_EQ(DescribeKeyImportStatus(16 | 1 | 2), u"Private, New Key"_s);
  EXPECT_EQ(KeyImportChangeOf(17), KeyImportChange::kNewKey);
}

TEST(ShellKeyImportStatusTest, NothingNewIsUnchanged) {
  EXPECT_EQ(DescribeKeyImportStatus(0), u"Public, Unchanged"_s);
  EXPECT_EQ(DescribeKeyImportStatus(16), u"Private, Unchanged"_s);
  EXPECT_EQ(KeyImportChangeOf(16), KeyImportChange::kUnchanged);
}

TEST(ShellKeyImportStatusTest, ARevocationAloneIsAChange) {
  // Importing only a revocation certificate for a key already there: the key
  // is counted unchanged, yet it is now revoked.
  GpgImportInformation info;
  info.considered = 1;
  info.unchanged = 1;
  info.new_revocations = 1;
  EXPECT_EQ(KeyImportOutcomeOf(info), KeyImportOutcome::kChanged);

  info.new_revocations = 0;
  EXPECT_EQ(KeyImportOutcomeOf(info), KeyImportOutcome::kNothingNew);
}

TEST(ShellKeyImportStatusTest, AnImportSaysItsWorstFirst) {
  GpgImportInformation info;
  info.considered = 3;
  info.imported = 1;
  info.new_signatures = 2;
  EXPECT_EQ(KeyImportOutcomeOf(info), KeyImportOutcome::kChanged);

  info.check_limit_reached = 1;
  EXPECT_EQ(KeyImportOutcomeOf(info), KeyImportOutcome::kCheckLimitReached);

  info.not_imported = 1;
  EXPECT_EQ(KeyImportOutcomeOf(info), KeyImportOutcome::kSomeNotImported);
}

namespace {

auto LabelsOf(const QList<KeyImportCount>& counts) -> QStringList {
  QStringList labels;
  for (const auto& count : counts) labels << count.label;
  return labels;
}

}  // namespace

TEST(ShellKeyImportStatusTest, ACountIsShownOnlyWhenThereIsOne) {
  // Nothing at all: how many were considered is still said.
  const auto empty = KeyImportCounts(GpgImportInformation{});
  ASSERT_EQ(empty.size(), 1);
  EXPECT_EQ(empty.front().label, u"Considered"_s);
  EXPECT_EQ(empty.front().value, 0);

  GpgImportInformation info;
  info.considered = 2;
  info.imported = 1;
  info.unchanged = 1;
  EXPECT_EQ(LabelsOf(KeyImportCounts(info)),
            (QStringList{u"Considered"_s, u"Imported"_s, u"Unchanged"_s}));
}

TEST(ShellKeyImportStatusTest, AnUpdateSaysWhatTheKeyGained) {
  // Only new signatures on a key already there: the report said nothing but
  // "1 Considered" before.
  GpgImportInformation info;
  info.considered = 1;
  info.unchanged = 1;
  info.new_signatures = 3;
  const auto counts = KeyImportCounts(info);
  ASSERT_EQ(counts.size(), 3);
  EXPECT_EQ(counts[2].label, u"New Signatures"_s);
  EXPECT_EQ(counts[2].value, 3);
  EXPECT_EQ(counts[2].tone, KeyImportCountTone::kInfo);
}

TEST(ShellKeyImportStatusTest, CountsKeepTheirOrderAndTone) {
  GpgImportInformation info;
  info.considered = 1;
  info.imported = 2;
  info.unchanged = 3;
  info.not_imported = 4;
  info.new_user_ids = 5;
  info.new_sub_keys = 6;
  info.new_signatures = 7;
  info.new_revocations = 8;
  info.secret_read = 9;
  info.secret_imported = 10;
  info.secret_unchanged = 11;
  info.check_limit_reached = 12;

  const auto counts = KeyImportCounts(info);
  EXPECT_EQ(LabelsOf(counts),
            (QStringList{u"Considered"_s, u"Imported"_s, u"Unchanged"_s,
                         u"Not Imported"_s, u"New User IDs"_s, u"New Subkeys"_s,
                         u"New Signatures"_s, u"New Revocations"_s,
                         u"Private Keys Read"_s, u"Private Keys Imported"_s,
                         u"Private Keys Unchanged"_s,
                         u"Signature Check Limit Reached"_s}));
  for (qsizetype i = 0; i < counts.size(); ++i) {
    EXPECT_EQ(counts[i].value, i + 1) << counts[i].label.toStdString();
  }
  EXPECT_EQ(counts[1].tone, KeyImportCountTone::kGood);
  EXPECT_EQ(counts[3].tone, KeyImportCountTone::kBad);
  EXPECT_EQ(counts.back().tone, KeyImportCountTone::kBad);
}

// A secret part counts as added to a key already here only when the key
// itself was not new: a new key brings its secret part with it.
TEST(ShellKeyImportStatusTest, ASecretPartIsAddedOnlyToAKeyAlreadyHere) {
  GpgImportInformation info;
  info.secret_imported = 3;
  GpgImportInformation::GpgImportedKey fresh;
  fresh.fpr = "A";
  fresh.import_status = 1 | 16;
  GpgImportInformation::GpgImportedKey restored;
  restored.fpr = "B";
  restored.import_status = 16;
  info.imported_keys = {fresh, restored, restored};
  EXPECT_EQ(SecretPartsAddedOf(info), 2);

  info.secret_imported = 0;
  EXPECT_EQ(SecretPartsAddedOf(info), 0);
}

}  // namespace GpgFrontend::Test
