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
#include "shell/rules/KeyPackageImportRules.h"

namespace GpgFrontend::Test {

namespace {

using Shell::BuildKeyPackageImportKeyRows;
using Shell::CanAdvanceKeyPackageImport;
using Shell::DescribeKeyPackageImportError;
using Shell::DescribeKeyPackageImportProblem;
using Shell::DescribeKeyPackageImportSelection;
using Shell::DescribeKeyPackageUnreadableKeys;
using Shell::IsKeyPackagePlainKeyText;
using Shell::KeyPackageImportAsksForKey;
using Shell::KeyPackageImportChoice;
using Shell::KeyPackageImportFile;
using Shell::KeyPackageImportKey;
using Shell::KeyPackageImportKeyColumns;
using Shell::KeyPackageImportKeyFileFor;
using Shell::KeyPackageImportProblem;
using Shell::KeyPackageImportProblems;
using Shell::KeyPackageImportStep;
using Shell::KeyPackageImportStepCount;
using Shell::KeyPackageImportStepNumber;
using Shell::KeyPackageNeedsKeyFile;
using Shell::KeyPackagePick;
using Shell::KeyPackagePickProblem;
using Shell::NextKeyPackageImportStep;
using Shell::ReadKeyPackagePlainKey;
using Shell::SortKeyPackagePicks;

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

auto Found(bool has_secret, bool present, bool present_private)
    -> KeyPackageImportKey {
  KeyPackageImportKey found;
  found.key = {"FPR", "KEYID", "Alice", "alice@example.org", has_secret};
  found.present = present;
  found.present_private = present_private;
  return found;
}

auto V2() -> KeyPackageInfo {
  KeyPackageInfo info;
  info.version = 2;
  return info;
}

auto V3(KeyPackageProtection protection) -> KeyPackageInfo {
  KeyPackageInfo info;
  info.version = 3;
  info.protection = protection;
  return info;
}

}  // namespace

TEST(ShellKeyPackageImportRulesTest, TheKeyFileIsLookedForBesideThePackage) {
  EXPECT_EQ(KeyPackageImportKeyFileFor("/a/pkg.gfpack"), "/a/pkg.key");
  EXPECT_EQ(KeyPackageImportKeyFileFor("/a/pkg.GFPACK"), "/a/pkg.key");
  // A package without the usual extension still gets a sibling to look for.
  EXPECT_EQ(KeyPackageImportKeyFileFor("/a/pkg"), "/a/pkg.key");
  EXPECT_TRUE(KeyPackageImportKeyFileFor({}).isEmpty());
}

TEST(ShellKeyPackageImportRulesTest, TheFilesStepNeedsBothFiles) {
  auto choice = Ready();
  EXPECT_TRUE(CanAdvanceKeyPackageImport(KeyPackageImportStep::kFiles, choice));

  choice.pin_entered = false;
  // The PIN is the last step's business.
  EXPECT_TRUE(CanAdvanceKeyPackageImport(KeyPackageImportStep::kFiles, choice));

  choice.key_file = {};
  EXPECT_EQ(KeyPackageImportProblems(KeyPackageImportStep::kFiles, choice),
            QList{KeyPackageImportProblem::kNoKeyFile});
}

TEST(ShellKeyPackageImportRulesTest, UnreadableFilesAreNamed) {
  auto choice = Ready();
  choice.package.readable = false;
  EXPECT_EQ(KeyPackageImportProblems(KeyPackageImportStep::kFiles, choice),
            QList{KeyPackageImportProblem::kPackageUnreadable});

  choice = Ready();
  choice.key_file.is_file = false;
  EXPECT_EQ(KeyPackageImportProblems(KeyPackageImportStep::kFiles, choice),
            QList{KeyPackageImportProblem::kKeyFileUnreadable});
}

TEST(ShellKeyPackageImportRulesTest, TheSizeLimitsAreTheOldPromptsLimits) {
  auto choice = Ready();
  choice.package.bytes = Shell::kMaxKeyPackageBytes;
  choice.key_file.bytes = Shell::kMaxKeyPackageKeyFileBytes;
  EXPECT_TRUE(CanAdvanceKeyPackageImport(KeyPackageImportStep::kFiles, choice));

  choice.package.bytes = Shell::kMaxKeyPackageBytes + 1;
  choice.key_file.bytes = Shell::kMaxKeyPackageKeyFileBytes + 1;
  const QList expected = {KeyPackageImportProblem::kPackageTooLarge,
                          KeyPackageImportProblem::kKeyFileTooLarge};
  EXPECT_EQ(KeyPackageImportProblems(KeyPackageImportStep::kFiles, choice),
            expected);

  EXPECT_EQ(Shell::kMaxKeyPackageKeyFileBytes, 1024LL * 1024);
}

TEST(ShellKeyPackageImportRulesTest, TheExportKnowsTheImportsSizeLimit) {
  // The export warns about a package this says is too large: the two sides
  // share one limit, and it is not the old 32 MiB that a large export of
  // keys with photos went past.
  EXPECT_FALSE(Shell::KeyPackageTooLargeToImport(Shell::kMaxKeyPackageBytes));
  EXPECT_TRUE(
      Shell::KeyPackageTooLargeToImport(Shell::kMaxKeyPackageBytes + 1));
  EXPECT_GT(Shell::kMaxKeyPackageBytes, 32LL * 1024 * 1024);
}

TEST(ShellKeyPackageImportRulesTest, OneFileCannotBeBothHalves) {
  auto choice = Ready();
  choice.key_file = choice.package;
  EXPECT_TRUE(KeyPackageImportProblems(KeyPackageImportStep::kFiles, choice)
                  .contains(KeyPackageImportProblem::kSameFile));
}

TEST(ShellKeyPackageImportRulesTest, TheUnlockStepNeedsThePinAndTheFiles) {
  auto choice = Ready();
  EXPECT_TRUE(
      CanAdvanceKeyPackageImport(KeyPackageImportStep::kUnlock, choice));

  choice.pin_entered = false;
  EXPECT_EQ(KeyPackageImportProblems(KeyPackageImportStep::kUnlock, choice),
            QList{KeyPackageImportProblem::kNoPin});

  choice = Ready();
  choice.package = {};
  EXPECT_FALSE(
      CanAdvanceKeyPackageImport(KeyPackageImportStep::kUnlock, choice));
}

TEST(ShellKeyPackageImportRulesTest, ProblemsComeInTheOrderTheStepsAsk) {
  const QList expected = {KeyPackageImportProblem::kNoPackage,
                          KeyPackageImportProblem::kNoKeyFile,
                          KeyPackageImportProblem::kNoPin};
  EXPECT_EQ(KeyPackageImportProblems(KeyPackageImportStep::kUnlock, {}),
            expected);
}

TEST(ShellKeyPackageImportRulesTest, AWrongPinIsAnsweredWithAnotherTry) {
  // The operator's message for a key file that does not open with the PIN.
  const auto failure =
      DescribeKeyPackageImportError(kKeyPackageKeyFileDecryptError);
  EXPECT_TRUE(failure.retry_pin);
  EXPECT_TRUE(failure.message.contains("PIN"));
}

TEST(ShellKeyPackageImportRulesTest, OtherFailuresAreNotBlamedOnThePin) {
  for (const auto* error : {kKeyPackageDecryptError, kKeyPackageReadError,
                            kKeyPackageKeyFileReadError,
                            kKeyPackageImportKeysError, "something new"}) {
    const auto failure = DescribeKeyPackageImportError(error);
    EXPECT_FALSE(failure.retry_pin) << error;
    EXPECT_FALSE(failure.message.isEmpty()) << error;
  }
}

TEST(ShellKeyPackageImportRulesTest,
     EveryStageTheOperatorReportsHasItsOwnWords) {
  // What the operator reports and what is matched here come from one list
  // (KeyPackageOperator.h): none of them may fall through to the words for an
  // unknown failure.
  const auto unknown = DescribeKeyPackageImportError("something new").message;
  for (const auto* error :
       {kKeyPackageReadError, kKeyPackageKeyFileReadError,
        kKeyPackageKeyFileDecryptError, kKeyPackageDecryptError,
        kKeyPackageDamagedError, kKeyPackageNoSelectedKeyError,
        kKeyPackageImportKeysError, Shell::kKeyPackageKeysUnreadableError,
        Shell::kKeyPackageHoldsNoKeysError}) {
    EXPECT_NE(DescribeKeyPackageImportError(error).message, unknown) << error;
  }
}

TEST(ShellKeyPackageImportRulesTest, TheKeysStepNeedsATickedKey) {
  auto choice = Ready();
  EXPECT_TRUE(CanAdvanceKeyPackageImport(KeyPackageImportStep::kKeys, choice));

  choice.keys_selected = 0;
  EXPECT_EQ(KeyPackageImportProblems(KeyPackageImportStep::kKeys, choice),
            QList{KeyPackageImportProblem::kNoKeysSelected});
  // Ticking is the last step's business.
  EXPECT_TRUE(
      CanAdvanceKeyPackageImport(KeyPackageImportStep::kUnlock, choice));
}

TEST(ShellKeyPackageImportRulesTest, EachKeySaysWhatImportingItBrings) {
  const auto rows = BuildKeyPackageImportKeyRows({
      Found(true, false, false),   // new, private key included
      Found(false, false, false),  // new, public only
      Found(true, true, false),    // brings the private key
      Found(true, true, true),     // already here in full
      Found(false, true, true),    // public only, already here
  });
  ASSERT_EQ(rows.size(), 5);

  EXPECT_EQ(rows[0].status, "New, with private key");
  EXPECT_EQ(rows[1].status, "New");
  EXPECT_EQ(rows[2].status, "Adds the private key");
  EXPECT_EQ(rows[3].status, "Already here");
  EXPECT_EQ(rows[4].status, "Already here");

  EXPECT_FALSE(rows[0].already_present);
  EXPECT_FALSE(rows[2].already_present);
  EXPECT_TRUE(rows[3].already_present);
  EXPECT_TRUE(rows[4].already_present);

  EXPECT_EQ(rows[0].name, "Alice");
  EXPECT_EQ(rows[0].email, "alice@example.org");
  EXPECT_EQ(rows[0].id, "KEYID");
}

TEST(ShellKeyPackageImportRulesTest, TheTableHasOneHeadingPerColumn) {
  EXPECT_EQ(KeyPackageImportKeyColumns().size(), 4);
}

TEST(ShellKeyPackageImportRulesTest, TheSelectionLineCountsTicks) {
  EXPECT_EQ(DescribeKeyPackageImportSelection(2, 3), "2 of 3 keys ticked.");
  EXPECT_FALSE(DescribeKeyPackageImportSelection(1, 1).contains("(s)"));
  EXPECT_NE(DescribeKeyPackageImportSelection(1, 1),
            DescribeKeyPackageImportSelection(0, 1));
}

TEST(ShellKeyPackageImportRulesTest, AnEmptySelectionInThePackageIsNamed) {
  const auto failure =
      DescribeKeyPackageImportError("No Selected Key Found in the Key Package");
  EXPECT_FALSE(failure.retry_pin);
  EXPECT_NE(failure.message,
            DescribeKeyPackageImportError("something new").message);
}

TEST(ShellKeyPackageImportRulesTest, EveryProblemHasWords) {
  for (const auto problem :
       {KeyPackageImportProblem::kNoPackage,
        KeyPackageImportProblem::kPackageUnreadable,
        KeyPackageImportProblem::kPackageTooLarge,
        KeyPackageImportProblem::kPackageTooNew,
        KeyPackageImportProblem::kPackageDamaged,
        KeyPackageImportProblem::kNoKeyFile,
        KeyPackageImportProblem::kKeyFileUnreadable,
        KeyPackageImportProblem::kKeyFileTooLarge,
        KeyPackageImportProblem::kSameFile, KeyPackageImportProblem::kNoPin,
        KeyPackageImportProblem::kNoKeysSelected}) {
    EXPECT_FALSE(DescribeKeyPackageImportProblem(problem).isEmpty());
  }
}

TEST(ShellKeyPackageImportRulesTest, AVersion3PackageWithoutAKeyFileNeedsNone) {
  // A plain-key package: no key file, but its key must be typed.
  auto choice = Ready();
  choice.key_file = {};
  choice.needs_key_file = false;
  EXPECT_TRUE(CanAdvanceKeyPackageImport(KeyPackageImportStep::kFiles, choice));

  choice.pin_entered = false;
  EXPECT_TRUE(KeyPackageImportProblems(KeyPackageImportStep::kUnlock, choice)
                  .contains(KeyPackageImportProblem::kNoPin));
}

TEST(ShellKeyPackageImportRulesTest, APublicOnlyPackageNeedsNoKeyAndNoPin) {
  const auto info = V3(KeyPackageProtection::kPUBLIC_ONLY);
  EXPECT_FALSE(KeyPackageNeedsKeyFile(info));
  EXPECT_FALSE(info.NeedsKey());

  auto choice = Ready();
  choice.key_file = {};
  choice.needs_key_file = false;
  choice.needs_unlock = false;
  choice.pin_entered = false;
  EXPECT_TRUE(CanAdvanceKeyPackageImport(KeyPackageImportStep::kFiles, choice));
  EXPECT_TRUE(
      CanAdvanceKeyPackageImport(KeyPackageImportStep::kUnlock, choice));
  EXPECT_TRUE(CanAdvanceKeyPackageImport(KeyPackageImportStep::kKeys, choice));
}

TEST(ShellKeyPackageImportRulesTest, APublicOnlyPackageSkipsTheUnlockStep) {
  EXPECT_EQ(KeyPackageImportStepCount(true), 3);
  EXPECT_EQ(KeyPackageImportStepCount(false), 2);

  EXPECT_EQ(NextKeyPackageImportStep(KeyPackageImportStep::kFiles, true),
            KeyPackageImportStep::kUnlock);
  EXPECT_EQ(NextKeyPackageImportStep(KeyPackageImportStep::kFiles, false),
            KeyPackageImportStep::kKeys);
  EXPECT_EQ(NextKeyPackageImportStep(KeyPackageImportStep::kUnlock, true),
            KeyPackageImportStep::kKeys);
  EXPECT_EQ(NextKeyPackageImportStep(KeyPackageImportStep::kKeys, false),
            std::nullopt);

  EXPECT_EQ(KeyPackageImportStepNumber(KeyPackageImportStep::kKeys, true), 2);
  EXPECT_EQ(KeyPackageImportStepNumber(KeyPackageImportStep::kKeys, false), 1);
  EXPECT_EQ(KeyPackageImportStepNumber(KeyPackageImportStep::kFiles, false), 0);
}

TEST(ShellKeyPackageImportRulesTest, APlainKeyBesideThePackageIsNotAskedFor) {
  // A PIN is always asked for, a key file beside the package or not.
  EXPECT_TRUE(
      KeyPackageImportAsksForKey(V3(KeyPackageProtection::kPIN_FILE), true));
  EXPECT_TRUE(
      KeyPackageImportAsksForKey(V3(KeyPackageProtection::kPIN_FILE), false));

  // A plain key found beside the package opens it from the first step.
  EXPECT_FALSE(
      KeyPackageImportAsksForKey(V3(KeyPackageProtection::kPLAIN), true));
  EXPECT_TRUE(
      KeyPackageImportAsksForKey(V3(KeyPackageProtection::kPLAIN), false));

  // Public keys alone need nothing.
  EXPECT_FALSE(KeyPackageImportAsksForKey(
      V3(KeyPackageProtection::kPUBLIC_ONLY), false));

  // Version 2 has only the PIN.
  KeyPackageInfo v2;
  v2.version = 2;
  EXPECT_TRUE(KeyPackageImportAsksForKey(v2, true));
}

TEST(ShellKeyPackageImportRulesTest, KeysThatCouldNotBeReadAreCounted) {
  EXPECT_TRUE(DescribeKeyPackageUnreadableKeys(3, 3).isEmpty());
  // Version 2 does not say how many it holds.
  EXPECT_TRUE(DescribeKeyPackageUnreadableKeys(0, 2).isEmpty());
  EXPECT_EQ(DescribeKeyPackageUnreadableKeys(3, 2),
            "1 key in this package could not be read, so it is not listed.");
  EXPECT_EQ(
      DescribeKeyPackageUnreadableKeys(5, 2),
      "3 keys in this package could not be read, so they are not listed.");
}

TEST(ShellKeyPackageImportRulesTest, APackageFromANewerVersionStopsAtTheFiles) {
  auto choice = Ready();
  choice.package_too_new = true;
  // Its key file cannot be judged: only the version is reported.
  choice.key_file = {};
  EXPECT_EQ(KeyPackageImportProblems(KeyPackageImportStep::kFiles, choice),
            QList{KeyPackageImportProblem::kPackageTooNew});
  EXPECT_EQ(KeyPackageImportProblems(KeyPackageImportStep::kKeys, choice),
            QList{KeyPackageImportProblem::kPackageTooNew});
}

TEST(ShellKeyPackageImportRulesTest, ADamagedPackageStopsAtTheFiles) {
  auto choice = Ready();
  choice.package_damaged = true;
  // No PIN can open it, so the wizard does not ask for one.
  EXPECT_EQ(KeyPackageImportProblems(KeyPackageImportStep::kFiles, choice),
            QList{KeyPackageImportProblem::kPackageDamaged});
  EXPECT_FALSE(
      CanAdvanceKeyPackageImport(KeyPackageImportStep::kUnlock, choice));
}

TEST(ShellKeyPackageImportRulesTest, TheOperatorsNewFailuresHaveTheirOwnWords) {
  const auto generic = DescribeKeyPackageImportError({}).message;

  const auto damaged =
      DescribeKeyPackageImportError(u"The Key Package Is Damaged"_s);
  EXPECT_NE(damaged.message, generic);
  EXPECT_FALSE(damaged.retry_pin);

  // An empty package is not "none of the ticked keys": nothing was ticked.
  const auto empty = DescribeKeyPackageImportError(
      QString::fromLatin1(Shell::kKeyPackageHoldsNoKeysError));
  EXPECT_NE(empty.message, generic);
  EXPECT_NE(empty.message, DescribeKeyPackageImportError(
                               u"No Selected Key Found in the Key Package"_s)
                               .message);
  EXPECT_FALSE(empty.retry_pin);

  // Keys that are there but cannot be read are not an empty package.
  const auto unreadable = DescribeKeyPackageImportError(
      QString::fromLatin1(Shell::kKeyPackageKeysUnreadableError));
  EXPECT_NE(unreadable.message, generic);
  EXPECT_NE(unreadable.message, empty.message);
  EXPECT_FALSE(unreadable.retry_pin);
}

TEST(ShellKeyPackageImportRulesTest, APlainPackagesKeyIsLookedForBesideIt) {
  EXPECT_EQ(Shell::KeyPackageImportPlainKeyFileFor("/a/pkg.gfpack"),
            "/a/pkg.gfkey");
  EXPECT_EQ(Shell::KeyPackageImportPlainKeyFileFor("/a/pkg.GFPACK"),
            "/a/pkg.gfkey");
  EXPECT_TRUE(Shell::KeyPackageImportPlainKeyFileFor({}).isEmpty());
}

TEST(ShellKeyPackageImportRulesTest, PicksAreToldApartByName) {
  // A version 2 key file is the same container as a version 2 package: its
  // name, not its header, says which it is.
  const QList<KeyPackagePick> picks = {{"pkg.key", V2()}, {"pkg.gfpack", V2()}};
  const auto sorted = SortKeyPackagePicks(picks);
  EXPECT_EQ(sorted.problem, KeyPackagePickProblem::kNone);
  EXPECT_EQ(sorted.package, 1);
  EXPECT_EQ(sorted.key_file, 0);
  EXPECT_EQ(sorted.plain_key, -1);
}

TEST(ShellKeyPackageImportRulesTest, APlainPackageTakesItsPlainKey) {
  const QList<KeyPackagePick> picks = {
      {"pkg.gfpack", V3(KeyPackageProtection::kPLAIN)}, {"pkg.gfkey", {}}};
  const auto sorted = SortKeyPackagePicks(picks);
  EXPECT_EQ(sorted.package, 0);
  EXPECT_EQ(sorted.key_file, -1);
  EXPECT_EQ(sorted.plain_key, 1);
}

TEST(ShellKeyPackageImportRulesTest, APublicOnlyPackageTakesNoOtherFile) {
  // Picked alone, it is complete; a stray file picked with it is not taken
  // for a key.
  const QList<KeyPackagePick> picks = {
      {"team.gfpack", V3(KeyPackageProtection::kPUBLIC_ONLY)},
      {"notes.txt", {}}};
  const auto sorted = SortKeyPackagePicks(picks);
  EXPECT_EQ(sorted.problem, KeyPackagePickProblem::kNone);
  EXPECT_EQ(sorted.package, 0);
  EXPECT_EQ(sorted.key_file, -1);
  EXPECT_EQ(sorted.plain_key, -1);
}

TEST(ShellKeyPackageImportRulesTest, ARenamedFileIsToldByItsHeader) {
  // A package under another name, and the one other file as its key file.
  const QList<KeyPackagePick> picks = {
      {"secret", {}}, {"backup.bin", V3(KeyPackageProtection::kPIN_FILE)}};
  const auto sorted = SortKeyPackagePicks(picks);
  EXPECT_EQ(sorted.package, 1);
  EXPECT_EQ(sorted.key_file, 0);
}

TEST(ShellKeyPackageImportRulesTest, APackageAloneWaitsForItsKeyFile) {
  const auto sorted = SortKeyPackagePicks(
      {{"pkg.gfpack", V3(KeyPackageProtection::kPIN_FILE)}});
  EXPECT_EQ(sorted.problem, KeyPackagePickProblem::kNone);
  EXPECT_EQ(sorted.package, 0);
  EXPECT_EQ(sorted.key_file, -1);
}

TEST(ShellKeyPackageImportRulesTest, AKeyFileAloneGoesWithTheChosenPackage) {
  EXPECT_EQ(SortKeyPackagePicks({{"pkg.key", V2()}}).problem,
            KeyPackagePickProblem::kNoPackage);

  const auto sorted = SortKeyPackagePicks({{"pkg.key", V2()}}, V2());
  EXPECT_EQ(sorted.problem, KeyPackagePickProblem::kNone);
  EXPECT_EQ(sorted.package, -1);
  EXPECT_EQ(sorted.key_file, 0);
}

TEST(ShellKeyPackageImportRulesTest, PicksThatCannotBeToldApartAreRefused) {
  EXPECT_EQ(
      SortKeyPackagePicks({{"a.gfpack", V2()}, {"b.gfpack", V2()}}).problem,
      KeyPackagePickProblem::kSeveralPackages);
  EXPECT_EQ(
      SortKeyPackagePicks({{"a.gfpack", V2()}, {"a.key", {}}, {"b.key", {}}})
          .problem,
      KeyPackagePickProblem::kSeveralKeyFiles);
  EXPECT_EQ(SortKeyPackagePicks({{"a.gfpack", V2()}, {"one", {}}, {"two", {}}})
                .problem,
            KeyPackagePickProblem::kSeveralKeyFiles);
  // A key file named so wins over a file left over.
  const auto named = SortKeyPackagePicks(
      {{"a.gfpack", V2()}, {"notes.txt", {}}, {"a.key", {}}});
  EXPECT_EQ(named.problem, KeyPackagePickProblem::kNone);
  EXPECT_EQ(named.key_file, 2);
}

TEST(ShellKeyPackageImportRulesTest, APackageThatCannotBeReadNeedsNoKey) {
  KeyPackageInfo too_new;
  too_new.version = 9;
  too_new.too_new = true;
  const auto sorted =
      SortKeyPackagePicks({{"pkg.gfpack", too_new}, {"pkg.key", {}}});
  EXPECT_EQ(sorted.problem, KeyPackagePickProblem::kNone);
  EXPECT_EQ(sorted.package, 0);
  EXPECT_EQ(sorted.key_file, -1);
}

TEST(ShellKeyPackageImportRulesTest, APlainKeyIsReadWithoutItsWhiteSpace) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const auto path = dir.filePath("pkg.gfkey");
  QFile file(path);
  ASSERT_TRUE(file.open(QIODevice::WriteOnly));
  file.write("  gfkp3:abc\r\n");
  file.close();
  EXPECT_EQ(ReadKeyPackagePlainKey(path).ConvertToQString(), "gfkp3:abc");

  EXPECT_TRUE(ReadKeyPackagePlainKey(dir.filePath("missing")).Empty());

  // Nothing larger than a key file is read.
  ASSERT_TRUE(file.open(QIODevice::WriteOnly));
  file.write(QByteArray(Shell::kMaxKeyPackageKeyFileBytes + 1, 'a'));
  file.close();
  EXPECT_TRUE(ReadKeyPackagePlainKey(path).Empty());
}

TEST(ShellKeyPackageImportRulesTest, APlainKeysShapeIsCheckedBeforeOpening) {
  const auto digits = QString(64, 'a');
  EXPECT_TRUE(IsKeyPackagePlainKeyText("gfkp3:" + digits));
  EXPECT_TRUE(IsKeyPackagePlainKeyText(" gfkp3:" + digits.toUpper() + "\n"));
  // The bare digits are accepted too, as the engine accepts them.
  EXPECT_TRUE(IsKeyPackagePlainKeyText(digits));

  EXPECT_FALSE(IsKeyPackagePlainKeyText("gfkp3:abcd"));
  EXPECT_FALSE(IsKeyPackagePlainKeyText("gfkp3:" + QString(64, 'g')));
  EXPECT_FALSE(IsKeyPackagePlainKeyText("gfkp3:" + digits + "a"));
  EXPECT_FALSE(IsKeyPackagePlainKeyText({}));
}

}  // namespace GpgFrontend::Test
