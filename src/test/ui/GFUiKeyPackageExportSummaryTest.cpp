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
#include "ui/dialog/import_export/KeyPackageExportSummary.h"

namespace GpgFrontend::Test {

namespace {

using UI::BuildKeyPackageExportDoneNotes;
using UI::BuildKeyPackageExportDoneRows;
using UI::BuildKeyPackageKeyRows;
using UI::BuildKeyPackageReviewRows;
using UI::CanAdvanceKeyPackageExport;
using UI::CanFilterToPrivateKeys;
using UI::CanIncludePrivateKeys;
using UI::CanUseKeyPackageWithScripts;
using UI::CountKeyPackageV5Keys;
using UI::DescribeKeyPackageContentLimits;
using UI::DescribeKeyPackageContents;
using UI::DescribeKeyPackageExportProblem;
using UI::DescribeKeyPackageLeftOutKeys;
using UI::DescribeKeyPackageProtection;
using UI::DescribeKeyPackageScriptsUnavailable;
using UI::KeyPackageExportChoice;
using UI::KeyPackageExportCount;
using UI::KeyPackageExportFiles;
using UI::KeyPackageExportLayout;
using UI::KeyPackageExportProblem;
using UI::KeyPackageExportProblems;
using UI::KeyPackageExportStep;
using UI::KeyPackageIncludesGfPipe;
using UI::KeyPackageIncludesPrivate;
using UI::KeyPackageKeepsKey;
using UI::KeyPackageKeyColumns;
using UI::KeyPackageKeyEntry;
using UI::KeyPackageRemovesPassphrase;
using UI::KeyPackageWritesLegacy;

/// Three keys, two of them with a private part: every option has something to
/// change.
auto Mixed() -> KeyPackageExportChoice {
  KeyPackageExportChoice choice;
  choice.selected = 3;
  choice.with_private = 2;
  return choice;
}

/// Everything a finished wizard would hold, for moving the keys with a PIN:
/// their private keys go in, or nothing would need one.
auto Ready() -> KeyPackageExportChoice {
  auto choice = Mixed();
  choice.include_private = true;
  choice.pin_acceptable = true;
  choice.name = "KeyPackage_ab12cd34";
  choice.location = QDir::cleanPath(QDir::tempPath() + "/out");
  choice.location_writable = true;
  return choice;
}

/// The same, for git and scripts.
auto ReadyForScripts() -> KeyPackageExportChoice {
  auto choice = Ready();
  choice.pin_acceptable = false;
  choice.protection = KeyPackageProtection::kPLAIN;
  return choice;
}

auto Keys() -> QList<KeyPackageKeyEntry> {
  return {
      {"Alice", "alice@example.org", "AAAA1111", true, 4},
      {"Bob", "bob@example.org", "BBBB2222", false, 5},
      {"", "carol@example.org", "CCCC3333", true, 6},
  };
}

auto Values(const QList<UI::MetaListRow>& rows) -> QString {
  QStringList values;
  for (const auto& row : rows) values << row.value << row.detail;
  return values.join(" ");
}

auto Has(const QList<UI::MetaListRow>& rows, const QString& caption,
         const QString& needle) -> bool {
  return std::any_of(rows.cbegin(), rows.cend(), [&](const UI::MetaListRow& r) {
    return r.caption == caption && r.value.contains(needle);
  });
}

auto HasCaption(const QList<UI::MetaListRow>& rows, const QString& caption)
    -> bool {
  return std::any_of(rows.cbegin(), rows.cend(), [&](const UI::MetaListRow& r) {
    return r.caption == caption;
  });
}

}  // namespace

TEST(KeyPackageExportSummaryTest, TheFourContentCombinations) {
  // The filter narrows the set; "include private" decides what of each key is
  // written. Neither is the other's opposite.
  auto choice = Mixed();

  EXPECT_EQ(KeyPackageExportCount(choice), 3);
  EXPECT_FALSE(KeyPackageIncludesPrivate(choice));

  choice.only_with_private = true;
  EXPECT_EQ(KeyPackageExportCount(choice), 2);
  EXPECT_FALSE(KeyPackageIncludesPrivate(choice));

  choice.only_with_private = false;
  choice.include_private = true;
  EXPECT_EQ(KeyPackageExportCount(choice), 3);
  EXPECT_TRUE(KeyPackageIncludesPrivate(choice));

  choice.only_with_private = true;
  EXPECT_EQ(KeyPackageExportCount(choice), 2);
  EXPECT_TRUE(KeyPackageIncludesPrivate(choice));
}

TEST(KeyPackageExportSummaryTest, TheFilterOnlyDropsKeysWithoutAPrivatePart) {
  auto choice = Mixed();
  EXPECT_TRUE(KeyPackageKeepsKey(false, choice));
  EXPECT_TRUE(KeyPackageKeepsKey(true, choice));

  choice.only_with_private = true;
  EXPECT_FALSE(KeyPackageKeepsKey(false, choice));
  EXPECT_TRUE(KeyPackageKeepsKey(true, choice));
}

TEST(KeyPackageExportSummaryTest, PrivateKeysAreNeverClaimedWhenThereAreNone) {
  KeyPackageExportChoice choice;
  choice.selected = 2;
  choice.include_private = true;

  EXPECT_FALSE(KeyPackageIncludesPrivate(choice));
  EXPECT_FALSE(CanIncludePrivateKeys(choice));
  EXPECT_FALSE(DescribeKeyPackageContentLimits(choice).isEmpty());
}

TEST(KeyPackageExportSummaryTest,
     TheFilterIsOnlyOfferedWhereItChangesSomething) {
  auto choice = Mixed();
  EXPECT_TRUE(CanFilterToPrivateKeys(choice));

  // Would empty the set.
  choice.with_private = 0;
  EXPECT_FALSE(CanFilterToPrivateKeys(choice));

  // Would change nothing.
  choice.with_private = choice.selected;
  EXPECT_FALSE(CanFilterToPrivateKeys(choice));
  EXPECT_TRUE(CanIncludePrivateKeys(choice));
  EXPECT_TRUE(DescribeKeyPackageContentLimits(choice).isEmpty());
}

TEST(KeyPackageExportSummaryTest, AnEmptySetCannotLeaveTheFirstStep) {
  KeyPackageExportChoice choice;
  choice.selected = 1;
  choice.only_with_private = true;

  EXPECT_FALSE(CanAdvanceKeyPackageExport(KeyPackageExportStep::kKeys, choice));
  EXPECT_EQ(
      KeyPackageExportProblems(KeyPackageExportStep::kKeys, choice).front(),
      KeyPackageExportProblem::kNoKeys);
  EXPECT_TRUE(CanAdvanceKeyPackageExport(KeyPackageExportStep::kKeys, Mixed()));
}

TEST(KeyPackageExportSummaryTest, MovingTheKeysNeedsAPin) {
  auto choice = Ready();
  EXPECT_TRUE(CanAdvanceKeyPackageExport(KeyPackageExportStep::kPin, choice));

  choice.pin_acceptable = false;
  // The purpose is chosen before the PIN is asked for.
  EXPECT_TRUE(
      CanAdvanceKeyPackageExport(KeyPackageExportStep::kPurpose, choice));
  EXPECT_EQ(KeyPackageExportProblems(KeyPackageExportStep::kPin, choice),
            QList{KeyPackageExportProblem::kNoPin});

  // Git and scripts need none, and go from the purpose to saving.
  choice.protection = KeyPackageProtection::kPLAIN;
  EXPECT_TRUE(CanAdvanceKeyPackageExport(KeyPackageExportStep::kSave, choice));
}

TEST(KeyPackageExportSummaryTest, APinAddsAStepAndScriptsSkipIt) {
  using Step = KeyPackageExportStep;
  const auto pin = KeyPackageProtection::kPIN_FILE;
  const auto plain = KeyPackageProtection::kPLAIN;

  EXPECT_EQ(UI::NextKeyPackageExportStep(Step::kKeys, pin), Step::kPurpose);
  EXPECT_EQ(UI::NextKeyPackageExportStep(Step::kPurpose, pin), Step::kPin);
  EXPECT_EQ(UI::NextKeyPackageExportStep(Step::kPin, pin), Step::kSave);
  EXPECT_EQ(UI::NextKeyPackageExportStep(Step::kPurpose, plain), Step::kSave);
  EXPECT_FALSE(UI::NextKeyPackageExportStep(Step::kSave, pin).has_value());

  // Four steps with a PIN, three without; saving is always the last.
  EXPECT_EQ(UI::KeyPackageExportStepCount(pin), 4);
  EXPECT_EQ(UI::KeyPackageExportStepCount(plain), 3);
  EXPECT_EQ(UI::KeyPackageExportStepNumber(Step::kKeys, plain), 0);
  EXPECT_EQ(UI::KeyPackageExportStepNumber(Step::kPurpose, plain), 1);
  EXPECT_EQ(UI::KeyPackageExportStepNumber(Step::kPin, pin), 2);
  EXPECT_EQ(UI::KeyPackageExportStepNumber(Step::kSave, pin), 3);
  EXPECT_EQ(UI::KeyPackageExportStepNumber(Step::kSave, plain), 2);
}

TEST(KeyPackageExportSummaryTest, TheFolderIsTheSaveStepsBusiness) {
  auto choice = Ready();
  choice.location.clear();
  // Where it goes is asked for last.
  EXPECT_TRUE(CanAdvanceKeyPackageExport(KeyPackageExportStep::kPin, choice));
  EXPECT_EQ(KeyPackageExportProblems(KeyPackageExportStep::kSave, choice),
            QList{KeyPackageExportProblem::kNoLocation});

  choice = Ready();
  choice.location_writable = false;
  EXPECT_EQ(KeyPackageExportProblems(KeyPackageExportStep::kSave, choice),
            QList{KeyPackageExportProblem::kLocationNotWritable});

  EXPECT_TRUE(CanAdvanceKeyPackageExport(KeyPackageExportStep::kSave, Ready()));
}

TEST(KeyPackageExportSummaryTest, TheLastStepIsNoMoreLenientThanTheFirst) {
  auto choice = Ready();
  choice.pin_acceptable = false;
  EXPECT_FALSE(CanAdvanceKeyPackageExport(KeyPackageExportStep::kSave, choice));

  choice = Ready();
  choice.selected = 0;
  choice.with_private = 0;
  EXPECT_FALSE(CanAdvanceKeyPackageExport(KeyPackageExportStep::kSave, choice));
}

TEST(KeyPackageExportSummaryTest, ProblemsComeInTheOrderTheStepsAsk) {
  KeyPackageExportChoice choice;
  // Private keys asked for: without them no PIN would be.
  choice.with_private = 1;
  choice.include_private = true;
  EXPECT_EQ(KeyPackageExportProblems(KeyPackageExportStep::kSave, choice),
            (QList{
                KeyPackageExportProblem::kNoKeys,
                KeyPackageExportProblem::kNoPin,
                KeyPackageExportProblem::kNoLocation,
            }));

  choice.protection = KeyPackageProtection::kPLAIN;
  choice.v5_kept = 1;
  EXPECT_EQ(KeyPackageExportProblems(KeyPackageExportStep::kSave, choice),
            (QList{
                KeyPackageExportProblem::kNoKeys,
                KeyPackageExportProblem::kV5KeysNeedPin,
                KeyPackageExportProblem::kNoLocation,
            }));
}

TEST(KeyPackageExportSummaryTest, EveryFileGoesIntoOneNewFolder) {
  const auto choice = Ready();
  const QDir folder(QDir(choice.location).filePath("KeyPackage_ab12cd34"));

  const auto files = KeyPackageExportLayout(choice, "gfpipe");
  EXPECT_EQ(files.folder, folder.path());
  EXPECT_EQ(files.package, folder.filePath("KeyPackage_ab12cd34.gfpack"));
  EXPECT_EQ(files.key, folder.filePath("KeyPackage_ab12cd34.key"));
  EXPECT_TRUE(files.gfpipe.isEmpty());

  // A plain key is a .gfkey, where gfpipe and import look for it.
  auto scripts = ReadyForScripts();
  EXPECT_EQ(KeyPackageExportLayout(scripts, "gfpipe").key,
            folder.filePath("KeyPackage_ab12cd34.gfkey"));
  scripts.for_gfpipe = true;
  EXPECT_EQ(KeyPackageExportLayout(scripts, "gfpipe.exe").gfpipe,
            folder.filePath("gfpipe.exe"));
}

TEST(KeyPackageExportSummaryTest, NothingIsLaidOutWithoutANameAndAPlace) {
  auto choice = Ready();
  choice.location.clear();
  EXPECT_TRUE(KeyPackageExportLayout(choice, "gfpipe").folder.isEmpty());

  choice = Ready();
  choice.name.clear();
  const auto files = KeyPackageExportLayout(choice, "gfpipe");
  EXPECT_TRUE(files.folder.isEmpty());
  EXPECT_TRUE(files.package.isEmpty());
  EXPECT_TRUE(files.key.isEmpty());
  EXPECT_EQ(KeyPackageExportProblems(KeyPackageExportStep::kSave, choice),
            QList{KeyPackageExportProblem::kNoLocation});
}

TEST(KeyPackageExportSummaryTest, GfPipeGoesOnlyWithAPlainKey) {
  auto choice = Ready();
  choice.for_gfpipe = true;
  // A box ticked under the other choice does not count.
  EXPECT_FALSE(KeyPackageIncludesGfPipe(choice));
  EXPECT_TRUE(KeyPackageExportLayout(choice, "gfpipe").gfpipe.isEmpty());

  choice.protection = KeyPackageProtection::kPLAIN;
  EXPECT_TRUE(KeyPackageIncludesGfPipe(choice));
}

TEST(KeyPackageExportSummaryTest, TheOlderFormatIsOnlyForAPin) {
  auto choice = Ready();
  choice.legacy_format = true;
  EXPECT_TRUE(KeyPackageWritesLegacy(choice));

  choice.protection = KeyPackageProtection::kPLAIN;
  EXPECT_FALSE(KeyPackageWritesLegacy(choice));
}

TEST(KeyPackageExportSummaryTest, PassphrasesAreRemovedOnlyForScripts) {
  auto choice = ReadyForScripts();
  choice.include_private = false;
  choice.remove_passphrase = true;
  EXPECT_FALSE(KeyPackageRemovesPassphrase(choice));  // no private keys in it

  choice.include_private = true;
  EXPECT_TRUE(KeyPackageRemovesPassphrase(choice));
  bool flagged = false;
  for (const auto& row : BuildKeyPackageReviewRows(
           choice, KeyPackageExportLayout(choice, "gfpipe"))) {
    if (row.caption == "Passphrases") {
      EXPECT_EQ(row.value, "Removed from the private keys");
      flagged = row.danger;
    }
    // A private key that keeps its passphrase is not the danger; taking the
    // passphrase away is.
    if (row.caption == "Private keys") EXPECT_FALSE(row.danger);
  }
  EXPECT_TRUE(flagged);

  choice.remove_passphrase = false;
  for (const auto& row : BuildKeyPackageReviewRows(choice, {})) {
    EXPECT_FALSE(row.danger) << row.caption.toStdString();
  }

  choice.protection = KeyPackageProtection::kPIN_FILE;
  EXPECT_FALSE(KeyPackageRemovesPassphrase(choice));
  EXPECT_FALSE(
      HasCaption(BuildKeyPackageReviewRows(choice, {}), "Passphrases"));
}

TEST(KeyPackageExportSummaryTest, VersionFiveKeysKeepScriptsOut) {
  auto choice = Mixed();
  // Bob's key is version 5 and has no private part.
  choice.v5_kept = CountKeyPackageV5Keys(Keys(), choice);
  EXPECT_EQ(choice.v5_kept, 1);
  EXPECT_FALSE(CanUseKeyPackageWithScripts(choice));
  EXPECT_EQ(DescribeKeyPackageScriptsUnavailable(choice),
            "Not available: 1 key uses the version 5 format, which gfpipe "
            "cannot read.");

  choice.protection = KeyPackageProtection::kPLAIN;
  EXPECT_TRUE(KeyPackageExportProblems(KeyPackageExportStep::kPurpose, choice)
                  .contains(KeyPackageExportProblem::kV5KeysNeedPin));

  // Moving them with a PIN is still fine.
  choice.protection = KeyPackageProtection::kPIN_FILE;
  choice.pin_acceptable = true;
  EXPECT_TRUE(CanAdvanceKeyPackageExport(KeyPackageExportStep::kPin, choice));

  // The filter leaves Bob out, and scripts are open again.
  choice.only_with_private = true;
  choice.v5_kept = CountKeyPackageV5Keys(Keys(), choice);
  EXPECT_EQ(choice.v5_kept, 0);
  EXPECT_TRUE(CanUseKeyPackageWithScripts(choice));
  EXPECT_TRUE(DescribeKeyPackageScriptsUnavailable(choice).isEmpty());

  choice.v5_kept = 2;
  EXPECT_TRUE(DescribeKeyPackageScriptsUnavailable(choice).contains("2 keys"));
}

TEST(KeyPackageExportSummaryTest, EveryKeyIsListedWithWhatOfItGoesIn) {
  auto choice = Mixed();
  choice.only_with_private = true;
  choice.include_private = true;

  const auto rows = BuildKeyPackageKeyRows(Keys(), choice);
  ASSERT_EQ(rows.size(), 3);

  EXPECT_EQ(rows[0].name, "Alice");
  EXPECT_EQ(rows[0].email, "alice@example.org");
  EXPECT_EQ(rows[0].id, "AAAA1111");
  EXPECT_EQ(rows[0].exported, "Public and private");
  EXPECT_FALSE(rows[0].left_out);

  // Left out, but still listed.
  EXPECT_EQ(rows[1].name, "Bob");
  EXPECT_TRUE(rows[1].left_out);
  EXPECT_TRUE(rows[1].exported.contains("no private key"));

  // Version 6 is not marked; only version 5 decides anything.
  EXPECT_EQ(rows[2].email, "carol@example.org");
  EXPECT_EQ(rows[2].exported, "Public and private");

  choice.only_with_private = false;
  choice.include_private = false;
  const auto all = BuildKeyPackageKeyRows(Keys(), choice);
  EXPECT_EQ(all[0].exported, "Public");
  EXPECT_EQ(all[1].exported, "Public (v5)");
}

TEST(KeyPackageExportSummaryTest, TheTableHasOneHeadingPerColumn) {
  // Name, email, key ID and what is exported: enough to tell two keys with
  // the same name apart before anything is written.
  EXPECT_EQ(KeyPackageKeyColumns().size(), 4);
  // Shown before anything is written, so not "Exported".
  EXPECT_EQ(KeyPackageKeyColumns().last(), "Included");
}

TEST(KeyPackageExportSummaryTest, TheContentsLineCountsBoth) {
  EXPECT_EQ(DescribeKeyPackageContents(Mixed()),
            "3 keys selected, 2 with a private key.");

  KeyPackageExportChoice one;
  one.selected = 1;
  EXPECT_EQ(DescribeKeyPackageContents(one),
            "1 key selected, none with a private key.");

  one.with_private = 1;
  EXPECT_EQ(DescribeKeyPackageContents(one),
            "1 key selected, with its private key.");
}

TEST(KeyPackageExportSummaryTest, TheReviewNamesTheFolderAndEveryFile) {
  auto choice = Ready();
  choice.include_private = true;
  const auto files = KeyPackageExportLayout(choice, "gfpipe");
  const auto rows = BuildKeyPackageReviewRows(choice, files);

  const auto all = Values(rows);
  EXPECT_TRUE(all.contains("3 keys"));
  EXPECT_TRUE(all.contains("Included"));
  EXPECT_TRUE(Has(rows, "Protection", "A PIN"));
  EXPECT_TRUE(Has(rows, "New folder", QDir::toNativeSeparators(files.folder)));
  EXPECT_TRUE(Has(rows, "Key package", "KeyPackage_ab12cd34.gfpack"));
  EXPECT_TRUE(Has(rows, "Key file", "KeyPackage_ab12cd34.key"));
  EXPECT_FALSE(HasCaption(rows, "gfpipe"));
  EXPECT_FALSE(HasCaption(rows, "Format"));

  auto scripts = ReadyForScripts();
  scripts.for_gfpipe = true;
  const auto script_rows = BuildKeyPackageReviewRows(
      scripts, KeyPackageExportLayout(scripts, "gfpipe"));
  EXPECT_TRUE(Has(script_rows, "Key file", "KeyPackage_ab12cd34.gfkey"));
  EXPECT_TRUE(Has(script_rows, "gfpipe", "gfpipe"));
  EXPECT_TRUE(Has(script_rows, "Protection", "saved in the folder"));
}

TEST(KeyPackageExportSummaryTest, TheReviewNeverClaimsProtectionItDoesNotHave) {
  auto choice = Ready();
  choice.pin_acceptable = false;
  const auto rows = BuildKeyPackageReviewRows(choice, {});
  EXPECT_TRUE(Has(rows, "Protection", "No PIN chosen yet"));
  for (const auto& row : rows) {
    if (row.caption == "Protection") EXPECT_TRUE(row.danger);
  }
  // Nothing to name until there is a place for it.
  EXPECT_TRUE(Has(rows, "New folder", "Not chosen yet"));
  EXPECT_FALSE(HasCaption(rows, "Key package"));
}

TEST(KeyPackageExportSummaryTest, TheOlderFormatIsNamedInTheReview) {
  auto choice = Ready();
  choice.legacy_format = true;
  EXPECT_TRUE(
      Has(BuildKeyPackageReviewRows(choice, {}), "Format", "Version 2"));
}

TEST(KeyPackageExportSummaryTest, TheDoneRowsNameTheFolderAndItsFiles) {
  KeyPackageExportFiles files;
  files.folder = "/t/KeyPackage_x";
  files.package = "/t/KeyPackage_x/KeyPackage_x.gfpack";
  files.key = "/t/KeyPackage_x/KeyPackage_x.key";

  const auto pin = BuildKeyPackageExportDoneRows(files, false);
  ASSERT_EQ(pin.size(), 3);
  EXPECT_EQ(pin[0].value, QDir::toNativeSeparators("/t/KeyPackage_x"));
  EXPECT_EQ(pin[1].value, "KeyPackage_x.gfpack");
  EXPECT_EQ(pin[2].value, "KeyPackage_x.key");
  for (const auto& row : pin) EXPECT_FALSE(row.danger);

  files.key = "/t/KeyPackage_x/KeyPackage_x.gfkey";
  files.gfpipe = "/t/KeyPackage_x/gfpipe";
  const auto plain = BuildKeyPackageExportDoneRows(files, true);
  EXPECT_TRUE(Has(plain, "gfpipe", "gfpipe"));
  // The plain key is the one row that hands over the keys.
  for (const auto& row : plain) {
    EXPECT_EQ(row.danger, row.caption == "Key file")
        << row.caption.toStdString();
  }
}

TEST(KeyPackageExportSummaryTest, TheDoneNotesKeepTheCommandApart) {
  KeyPackageExportFiles files;
  files.folder = "/t/KeyPackage_x";
  files.package = "/t/KeyPackage_x/KeyPackage_x.gfpack";
  files.key = "/t/KeyPackage_x/KeyPackage_x.key";

  // A PIN: where the folder goes, no command, nothing to warn about.
  const auto pin = BuildKeyPackageExportDoneNotes(files, false);
  EXPECT_TRUE(pin.usage.contains("Tell the PIN another way"));
  EXPECT_TRUE(pin.git_command.isEmpty());
  EXPECT_TRUE(pin.caution.isEmpty());

  // A plain key without gfpipe: the key is what gets copied.
  files.key = "/t/KeyPackage_x/KeyPackage_x.gfkey";
  const auto plain = BuildKeyPackageExportDoneNotes(files, true);
  EXPECT_TRUE(plain.usage.contains("GFPIPE_KEY"));
  EXPECT_TRUE(plain.git_command.isEmpty());
  EXPECT_FALSE(plain.caution.isEmpty());

  // With gfpipe, the command is whole and on its own, never in the usage.
  files.gfpipe = "/t/KeyPackage_x/gfpipe";
  const auto scripts = BuildKeyPackageExportDoneNotes(files, true);
  EXPECT_EQ(scripts.git_command,
            QString("git config --global gpg.program \"%1\"")
                .arg(QDir::toNativeSeparators(files.gfpipe)));
  EXPECT_FALSE(scripts.usage.contains("git config"));
  EXPECT_TRUE(scripts.usage.contains("To sign with git"));
  EXPECT_FALSE(scripts.caution.isEmpty());
}

TEST(KeyPackageExportSummaryTest, PublicKeysAloneNeedNoCaution) {
  KeyPackageExportFiles files;
  files.folder = "/t/KeyPackage_x";
  files.package = "/t/KeyPackage_x/KeyPackage_x.gfpack";

  const auto shared = BuildKeyPackageExportDoneNotes(files, false);
  EXPECT_TRUE(shared.usage.contains("public keys only"));
  EXPECT_TRUE(shared.git_command.isEmpty());
  EXPECT_TRUE(shared.caution.isEmpty());

  // gfpipe only checks and encrypts with them, which git can still use.
  files.gfpipe = "/t/KeyPackage_x/gfpipe";
  const auto checking = BuildKeyPackageExportDoneNotes(files, true);
  EXPECT_TRUE(checking.usage.contains("public keys only"));
  EXPECT_TRUE(checking.usage.contains("To check signed commits"));
  EXPECT_FALSE(checking.git_command.isEmpty());
  EXPECT_TRUE(checking.caution.isEmpty());
}

TEST(KeyPackageExportSummaryTest, KeysLeftOutAreCounted) {
  EXPECT_TRUE(DescribeKeyPackageLeftOutKeys(0).isEmpty());
  EXPECT_TRUE(DescribeKeyPackageLeftOutKeys(-1).isEmpty());
  EXPECT_EQ(DescribeKeyPackageLeftOutKeys(1),
            "1 key could not be read, so it was left out of the package.");
  EXPECT_EQ(DescribeKeyPackageLeftOutKeys(3),
            "3 keys could not be read, so they were left out of the package.");
}

TEST(KeyPackageExportSummaryTest, TheMechanismNamesTheRealCipher) {
  // Version 2 seals with XChaCha20-Poly1305 behind Argon2id; an old success
  // message once claimed AES-256-GCM for it.
  auto choice = Ready();
  choice.legacy_format = true;
  const auto v2 = DescribeKeyPackageProtection(choice);
  EXPECT_TRUE(v2.contains("XChaCha20-Poly1305"));
  EXPECT_TRUE(v2.contains("Argon2id"));
  EXPECT_FALSE(v2.contains("AES"));

  // Version 3 is XChaCha20-Poly1305 too, with Argon2id only where a PIN is
  // involved.
  choice.legacy_format = false;
  const auto v3_pin = DescribeKeyPackageProtection(choice);
  EXPECT_TRUE(v3_pin.contains("XChaCha20-Poly1305"));
  EXPECT_TRUE(v3_pin.contains("Argon2id"));
  EXPECT_FALSE(v3_pin.contains("AES"));

  choice.protection = KeyPackageProtection::kPLAIN;
  const auto v3_plain = DescribeKeyPackageProtection(choice);
  EXPECT_TRUE(v3_plain.contains("XChaCha20-Poly1305"));
  EXPECT_FALSE(v3_plain.contains("Argon2id"));
}

TEST(KeyPackageExportSummaryTest, PublicKeysAloneNeedNoProtection) {
  // Either purpose: without a private key nothing is protected, and no PIN
  // or key is asked for.
  for (const auto use :
       {KeyPackageProtection::kPIN_FILE, KeyPackageProtection::kPLAIN}) {
    auto choice = Ready();
    choice.protection = use;
    choice.include_private = false;
    choice.pin_acceptable = false;
    EXPECT_EQ(UI::KeyPackageEffectiveProtection(choice),
              KeyPackageProtection::kPUBLIC_ONLY);
    EXPECT_TRUE(
        CanAdvanceKeyPackageExport(KeyPackageExportStep::kSave, choice));

    choice.include_private = true;
    EXPECT_EQ(UI::KeyPackageEffectiveProtection(choice), use);
  }

  // Asking for private keys when none has one is public keys only too.
  auto none = Ready();
  none.with_private = 0;
  EXPECT_EQ(UI::KeyPackageEffectiveProtection(none),
            KeyPackageProtection::kPUBLIC_ONLY);
}

TEST(KeyPackageExportSummaryTest, PublicKeysAloneSkipThePinStep) {
  using Step = KeyPackageExportStep;
  const auto none = KeyPackageProtection::kPUBLIC_ONLY;
  EXPECT_EQ(UI::NextKeyPackageExportStep(Step::kPurpose, none), Step::kSave);
  EXPECT_EQ(UI::KeyPackageExportStepCount(none), 3);
  EXPECT_EQ(UI::KeyPackageExportStepNumber(Step::kSave, none), 2);
}

TEST(KeyPackageExportSummaryTest, PublicKeysAloneLeaveNoKeyFile) {
  auto choice = Ready();
  choice.include_private = false;
  choice.legacy_format = true;
  // Version 2 has only the PIN, and its step is skipped.
  EXPECT_FALSE(KeyPackageWritesLegacy(choice));

  const auto files = KeyPackageExportLayout(choice, "gfpipe");
  EXPECT_FALSE(files.package.isEmpty());
  EXPECT_TRUE(files.key.isEmpty());

  const auto rows = BuildKeyPackageReviewRows(choice, files);
  EXPECT_TRUE(Has(rows, "Protection", "public keys only"));
  EXPECT_FALSE(HasCaption(rows, "Key file"));
  EXPECT_FALSE(HasCaption(rows, "Format"));
  for (const auto& row : rows) {
    EXPECT_FALSE(row.danger) << row.caption.toStdString();
  }
  EXPECT_FALSE(
      HasCaption(BuildKeyPackageExportDoneRows(files, false), "Key file"));

  // gfpipe still goes with the scripts purpose.
  choice.protection = KeyPackageProtection::kPLAIN;
  choice.for_gfpipe = true;
  const auto scripts = KeyPackageExportLayout(choice, "gfpipe");
  EXPECT_TRUE(scripts.key.isEmpty());
  EXPECT_FALSE(scripts.gfpipe.isEmpty());
}

TEST(KeyPackageExportSummaryTest, PublicKeysAloneAreSaidToBeSo) {
  auto choice = Ready();
  choice.include_private = false;
  const auto mechanism = DescribeKeyPackageProtection(choice);
  EXPECT_TRUE(mechanism.contains("anyone can open"));
  EXPECT_FALSE(mechanism.contains("Argon2id"));

  for (const auto use :
       {KeyPackageProtection::kPIN_FILE, KeyPackageProtection::kPLAIN}) {
    const auto text = UI::DescribeKeyPackageProtectionOption(use, true);
    EXPECT_TRUE(text.contains("Only public keys")) << text.toStdString();
    EXPECT_NE(text, UI::DescribeKeyPackageProtectionOption(use));
  }
}

TEST(KeyPackageExportSummaryTest, PublicKeysCanBeProtectedAnyway) {
  // Asked for, a package of public keys gets the purpose's own protection:
  // the PIN, with its step, or a key in the folder.
  auto move = Ready();
  move.include_private = false;
  move.protect_public = true;
  EXPECT_EQ(UI::KeyPackageEffectiveProtection(move),
            KeyPackageProtection::kPIN_FILE);
  EXPECT_EQ(
      UI::NextKeyPackageExportStep(KeyPackageExportStep::kPurpose,
                                   UI::KeyPackageEffectiveProtection(move)),
      KeyPackageExportStep::kPin);
  EXPECT_FALSE(KeyPackageExportLayout(move, "gfpipe").key.isEmpty());

  move.pin_acceptable = false;
  EXPECT_TRUE(KeyPackageExportProblems(KeyPackageExportStep::kPin, move)
                  .contains(KeyPackageExportProblem::kNoPin));
  move.legacy_format = true;
  EXPECT_TRUE(KeyPackageWritesLegacy(move));

  auto scripts = Ready();
  scripts.include_private = false;
  scripts.protect_public = true;
  scripts.protection = KeyPackageProtection::kPLAIN;
  scripts.for_gfpipe = true;
  EXPECT_EQ(UI::KeyPackageEffectiveProtection(scripts),
            KeyPackageProtection::kPLAIN);
  EXPECT_FALSE(KeyPackageExportLayout(scripts, "gfpipe").key.isEmpty());

  // Not asked for, it is none: the default.
  EXPECT_FALSE(KeyPackageExportChoice{}.protect_public);
  scripts.protect_public = false;
  EXPECT_EQ(UI::KeyPackageEffectiveProtection(scripts),
            KeyPackageProtection::kPUBLIC_ONLY);
}

TEST(KeyPackageExportSummaryTest, EveryProblemHasWords) {
  for (const auto problem :
       {KeyPackageExportProblem::kNoKeys,
        KeyPackageExportProblem::kV5KeysNeedPin,
        KeyPackageExportProblem::kNoPin, KeyPackageExportProblem::kNoLocation,
        KeyPackageExportProblem::kLocationNotWritable}) {
    EXPECT_FALSE(DescribeKeyPackageExportProblem(problem).isEmpty());
  }
}

}  // namespace GpgFrontend::Test
