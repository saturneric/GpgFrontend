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

#include <QFile>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTimeZone>
#include <algorithm>

#include "MobileTest.h"
#include "core/function/GlobalSettingStation.h"
#include "core/function/SettingCatalog.h"
#include "core/utils/BuildInfoUtils.h"
#include "files/FileOperations.h"
#include "files/ShareRetentionStore.h"
#include "model/AboutInfo.h"
#include "model/KeyDatabasesController.h"
#include "model/ProfileStatus.h"
#include "model/SettingsModel.h"
#include "shell/present/ProjectLinks.h"

namespace GpgFrontend::Test::Mobile {

using GpgFrontend::Mobile::SettingsModel;
using GpgFrontend::Mobile::SharedFileStore;

namespace {

auto Keys(const SettingsModel& model) -> QStringList {
  QStringList keys;
  for (int row = 0; row < model.rowCount(); ++row) {
    keys << model.data(model.index(row), SettingsModel::kKeyRole).toString();
  }
  return keys;
}

}  // namespace

// The languages there is a catalog for, the system's own first; one chosen
// is kept and applies at once, and the system's again when asked for.
TEST(SettingsModelTest, TheLanguageIsChosenAndAppliedAtOnce) {
  RunOnMainThread([]() {
    SettingsModel model;
    const auto languages = model.Languages();
    ASSERT_GT(languages.size(), 1);
    EXPECT_TRUE(languages.first().toMap().value("code").toString().isEmpty());
    QStringList codes;
    for (const auto& l : languages) codes << l.toMap().value("code").toString();
    ASSERT_TRUE(codes.contains("de_DE"));

    const auto before = SettingsModel::Language();
    int heard = 0;
    QObject::connect(&model, &SettingsModel::SignalLanguageChanged,
                     [&heard]() { ++heard; });
    // What the models translate themselves is said again, not only the
    // pages' own words: the settings' titles, the built-in database's name.
    int rows_again = 0;
    QObject::connect(&model, &QAbstractItemModel::dataChanged,
                     [&rows_again]() { ++rows_again; });
    GpgFrontend::Mobile::KeyDatabasesController databases(nullptr);
    int databases_again = 0;
    QObject::connect(
        &databases, &GpgFrontend::Mobile::KeyDatabasesController::SignalChanged,
        [&databases_again]() { ++databases_again; });
    model.SetLanguage("de_DE");
    EXPECT_GT(rows_again, 0);
    EXPECT_GT(databases_again, 0);
    EXPECT_EQ(SettingItems::kLanguage.Read(GetSettings()), "de_DE");
    EXPECT_EQ(SettingsModel::Language(), "de_DE");
    EXPECT_EQ(QLocale().name(), "de_DE");
    EXPECT_EQ(heard, 1);
    // Translated now, without a restart.
    EXPECT_EQ(model.Languages().first().toMap().value("name").toString(),
              QCoreApplication::translate("GpgFrontend::Mobile::SettingsModel",
                                          "System default"));
    model.SetLanguage("de_DE");
    EXPECT_EQ(heard, 1);

    model.SetLanguage(before);
    EXPECT_EQ(SettingsModel::Language(), before);
    EXPECT_EQ(heard, 2);
  });
}

TEST(SettingsModelTest, AValueIsReadAndWrittenThroughTheCatalog) {
  RunOnMainThread([]() {
    SettingsModel model;
    const auto row = static_cast<int>(
        Keys(model).indexOf(SettingItems::kExpiringSoonDays.Key()));
    ASSERT_GE(row, 0);
    const auto index = model.index(row);
    EXPECT_EQ(model.data(index, SettingsModel::kTypeRole), "int");
    EXPECT_EQ(model.data(index, SettingsModel::kValueRole),
              SettingItems::kExpiringSoonDays.Read(GetSettings()));

    ASSERT_TRUE(model.setValue(row, 45));
    EXPECT_EQ(SettingItems::kExpiringSoonDays.Read(GetSettings()), 45);
    EXPECT_EQ(model.data(index, SettingsModel::kValueRole), 45);

    // Not a number: refused, nothing written -- a word too, which would
    // otherwise convert to 0.
    EXPECT_FALSE(model.setValue(row, QVariant::fromValue(QStringList{"x"})));
    EXPECT_FALSE(model.setValue(row, QStringLiteral("abc")));
    EXPECT_EQ(SettingItems::kExpiringSoonDays.Read(GetSettings()), 45);

    ASSERT_TRUE(model.setValue(row, SettingItems::kExpiringSoonDays.Default()));
  });
}

// The operations besides the four are offered once turned on, as on the
// desktop's toolbar; every page's model hears of it.
TEST(SettingsModelTest, ExtraOperationsAreOffOnlyUntilTurnedOn) {
  RunOnMainThread([]() {
    SettingsModel settings_page;
    SettingsModel text_page;
    int heard = 0;
    QObject::connect(&text_page, &SettingsModel::SignalOperationsChanged,
                     [&heard]() { ++heard; });
    EXPECT_TRUE(SettingsModel::ExtraOperations().isEmpty());

    const auto keys = Keys(settings_page);
    const auto row = [&keys](const SettingMeta& meta) {
      return static_cast<int>(keys.indexOf(QString::fromLatin1(meta.key)));
    };
    for (const auto* meta :
         {static_cast<const SettingMeta*>(&SettingItems::kShowEncryptSign),
          static_cast<const SettingMeta*>(&SettingItems::kShowDecryptVerify),
          static_cast<const SettingMeta*>(
              &SettingItems::kShowSymmetricEncrypt)}) {
      const auto at = row(*meta);
      ASSERT_GE(at, 0) << meta->key;
      const auto index = settings_page.index(at);
      EXPECT_EQ(settings_page.data(index, SettingsModel::kTypeRole), "bool");
      EXPECT_EQ(settings_page.data(index, SettingsModel::kSectionRole),
                "operations");
      EXPECT_EQ(settings_page.data(index, SettingsModel::kValueRole), false);
    }

    ASSERT_TRUE(
        settings_page.setValue(row(SettingItems::kShowEncryptSign), true));
    ASSERT_TRUE(
        settings_page.setValue(row(SettingItems::kShowSymmetricEncrypt), true));
    EXPECT_EQ(heard, 2);
    EXPECT_EQ(text_page.ExtraOperations(),
              (QStringList{"encrypt_sign", "symmetric"}));

    settings_page.setValue(row(SettingItems::kShowEncryptSign), false);
    settings_page.setValue(row(SettingItems::kShowSymmetricEncrypt), false);
    EXPECT_TRUE(SettingsModel::ExtraOperations().isEmpty());
  });
}

// The Text page keeps out of screenshots unless turned off here, and every
// page hears of the change.
TEST(SettingsModelTest, TheTextPageIsProtectedUntilTurnedOff) {
  RunOnMainThread([]() {
    SettingsModel settings_page;
    SettingsModel text_page;
    int heard = 0;
    QObject::connect(&text_page, &SettingsModel::SignalPrivacyChanged,
                     [&heard]() { ++heard; });
    EXPECT_TRUE(SettingsModel::ProtectTextScreen());

    const auto row = static_cast<int>(
        Keys(settings_page).indexOf(SettingItems::kProtectTextScreen.Key()));
    ASSERT_GE(row, 0);
    const auto index = settings_page.index(row);
    EXPECT_EQ(settings_page.data(index, SettingsModel::kTypeRole), "bool");
    EXPECT_EQ(settings_page.data(index, SettingsModel::kSectionRole),
              "passphrases");
    EXPECT_EQ(settings_page.data(index, SettingsModel::kValueRole), true);

    ASSERT_TRUE(settings_page.setValue(row, false));
    EXPECT_EQ(heard, 1);
    EXPECT_FALSE(text_page.ProtectTextScreen());

    ASSERT_TRUE(settings_page.setValue(row, true));
    EXPECT_EQ(heard, 2);
    EXPECT_TRUE(SettingsModel::ProtectTextScreen());
  });
}

// The Files page's files outlive the application unless turned off, and
// Settings shows it with what it stores.
TEST(SettingsModelTest, FilesAreKeptUntilTurnedOff) {
  RunOnMainThread([]() {
    SettingsModel model;
    const auto row =
        static_cast<int>(Keys(model).indexOf(SettingItems::kKeepFiles.Key()));
    ASSERT_GE(row, 0);
    const auto index = model.index(row);
    EXPECT_EQ(model.data(index, SettingsModel::kTypeRole), "bool");
    EXPECT_EQ(model.data(index, SettingsModel::kSectionRole), "storage");
    EXPECT_EQ(model.data(index, SettingsModel::kValueRole), true);
    ASSERT_TRUE(model.setValue(row, false));
    EXPECT_FALSE(SettingItems::kKeepFiles.Read(GetSettings()));
    ASSERT_TRUE(model.setValue(row, true));
  });
}

// Decrypted text goes after five minutes away unless chosen otherwise:
// never, at once, or after another of the times offered.
TEST(SettingsModelTest, DecryptedTextIsClearedAfterAChosenTimeAway) {
  RunOnMainThread([]() {
    SettingsModel model;
    const auto row = static_cast<int>(
        Keys(model).indexOf(SettingItems::kClearTextInBackground.Key()));
    ASSERT_GE(row, 0);
    const auto index = model.index(row);
    EXPECT_EQ(model.data(index, SettingsModel::kSectionRole), "passphrases");
    EXPECT_EQ(model.data(index, SettingsModel::kUnitRole), "background");
    EXPECT_EQ(model.data(index, SettingsModel::kValueRole), 300);
    EXPECT_FALSE(model.setValue(row, 42));
    ASSERT_TRUE(model.setValue(row, -1));
    EXPECT_EQ(SettingItems::kClearTextInBackground.Read(GetSettings()), -1);
    ASSERT_TRUE(model.setValue(row, 300));
  });
}

// A folder is packed into a ZIP unless TAR is chosen; nothing else is taken.
TEST(SettingsModelTest, AFolderArchiveIsZipOrTar) {
  RunOnMainThread([]() {
    SettingsModel model;
    const auto row = static_cast<int>(
        Keys(model).indexOf(SettingItems::kFolderArchiveFormat.Key()));
    ASSERT_GE(row, 0);
    const auto index = model.index(row);
    EXPECT_EQ(model.data(index, SettingsModel::kTypeRole), "string");
    EXPECT_EQ(model.data(index, SettingsModel::kSectionRole), "operations");
    EXPECT_EQ(model.data(index, SettingsModel::kChoicesRole),
              QVariant(QVariantList{"zip", "tar"}));
    EXPECT_EQ(model.data(index, SettingsModel::kValueRole), "zip");

    EXPECT_FALSE(model.setValue(row, QStringLiteral("rar")));
    ASSERT_TRUE(model.setValue(row, QStringLiteral("tar")));
    EXPECT_EQ(SettingItems::kFolderArchiveFormat.Read(GetSettings()), "tar");
    ASSERT_TRUE(model.setValue(row, QStringLiteral("zip")));
  });
}

// What the Encrypt and Decrypt buttons do, as the desktop's toolbar
// defaults: chosen among what is turned on, and never one turned off.
TEST(SettingsModelTest, AButtonDoesWhatIsChosenAmongWhatIsOffered) {
  RunOnMainThread([]() {
    SettingsModel model;
    const auto keys = Keys(model);
    const auto row = [&keys](const SettingMeta& meta) {
      return static_cast<int>(keys.indexOf(QString::fromLatin1(meta.key)));
    };
    const auto encrypt_row = row(SettingItems::kDefaultEncryptOperation);
    const auto decrypt_row = row(SettingItems::kDefaultDecryptOperation);
    ASSERT_GE(encrypt_row, 0);
    ASSERT_GE(decrypt_row, 0);
    const auto choices = [&model](int at) {
      return model.data(model.index(at), SettingsModel::kChoicesRole)
          .toStringList();
    };

    // Nothing else turned on: nothing to choose, the plain ones.
    EXPECT_EQ(choices(encrypt_row), QStringList{"encrypt"});
    EXPECT_EQ(SettingsModel::DefaultEncrypt(), "encrypt");
    EXPECT_EQ(SettingsModel::DefaultDecrypt(), "decrypt");
    EXPECT_FALSE(model.setValue(encrypt_row, "encrypt_sign"));

    // Turned on, offered and chosen.
    ASSERT_TRUE(model.setValue(row(SettingItems::kShowEncryptSign), true));
    ASSERT_TRUE(model.setValue(row(SettingItems::kShowDecryptVerify), true));
    EXPECT_EQ(choices(encrypt_row), (QStringList{"encrypt", "encrypt_sign"}));
    EXPECT_EQ(choices(decrypt_row), (QStringList{"decrypt", "decrypt_verify"}));
    ASSERT_TRUE(model.setValue(encrypt_row, "encrypt_sign"));
    ASSERT_TRUE(model.setValue(decrypt_row, "decrypt_verify"));
    EXPECT_EQ(SettingsModel::DefaultEncrypt(), "encrypt_sign");
    EXPECT_EQ(SettingsModel::DefaultDecrypt(), "decrypt_verify");
    EXPECT_EQ(model.data(model.index(encrypt_row), SettingsModel::kValueRole),
              "encrypt_sign");
    // Not one of them: refused.
    EXPECT_FALSE(model.setValue(encrypt_row, "sign"));

    // Turned off again: the button does the plain one.
    model.setValue(row(SettingItems::kShowEncryptSign), false);
    model.setValue(row(SettingItems::kShowDecryptVerify), false);
    EXPECT_EQ(SettingsModel::DefaultEncrypt(), "encrypt");
    EXPECT_EQ(SettingsModel::DefaultDecrypt(), "decrypt");
    EXPECT_EQ(model.data(model.index(encrypt_row), SettingsModel::kValueRole),
              "encrypt");
    model.setValue(encrypt_row, "encrypt");
    model.setValue(decrypt_row, "decrypt");
  });
}

// The About pages: what the desktop's About dialog tells of the build, the
// engine and the translators.
TEST(SettingsModelTest, AboutTellsTheBuildTheEngineAndTheTranslators) {
  RunOnMainThread([]() {
    GpgFrontend::Mobile::AboutInfo about;
    QMap<QString, QString> build;
    for (const auto& row : about.build()) {
      build.insert(row.toMap().value("label").toString(),
                   row.toMap().value("value").toString());
    }
    EXPECT_EQ(build.value("GpgFrontend"), GetProjectVersion());
    EXPECT_FALSE(build.value("Qt").isEmpty());
    // The desktop's captions, without their colon.
    EXPECT_TRUE(build.contains("Git Commit"));
    // The commit shown short, as git abbreviates it, and kept whole.
    for (const auto& row : about.build()) {
      if (row.toMap().value("label") != "Git Commit") continue;
      EXPECT_EQ(row.toMap().value("full"), GetProjectBuildGitCommitHash());
      EXPECT_EQ(row.toMap().value("value").toString().size(),
                std::min<qsizetype>(12, GetProjectBuildGitCommitHash().size()));
    }
    // Built at: short, in UTC, the zone said.
    EXPECT_EQ(build.value("Built at"),
              GpgFrontend::Mobile::AboutInfo::BuildTimeUtc(
                  GetProjectBuildTimestamp()));
    EXPECT_TRUE(build.value("Built at").endsWith(" UTC"));
    EXPECT_EQ(GpgFrontend::Mobile::AboutInfo::BuildTimeUtc(
                  QDateTime(QDate(2026, 11, 4), QTime(19, 7, 36),
                            QTimeZone::fromSecondsAheadOfUtc(3600))),
              "2026-11-04 18:07:36 UTC");
    // The Rust compiler whole: version, commit and date.
    for (const auto& row : about.engine()) {
      if (row.toMap().value("label") != "Rust compiler") continue;
      EXPECT_TRUE(row.toMap().value("value").toString().contains("("));
    }
    // Nothing without a value: a phone links no GnuPG library.
    for (const auto& value : build) EXPECT_FALSE(value.isEmpty());
#if !GF_ENGINE_GNUPG
    EXPECT_FALSE(build.contains("GPGME"));
#endif

    const auto engine = about.engine();
    ASSERT_FALSE(engine.isEmpty());
    EXPECT_EQ(engine.first().toMap().value("label"), "Engine version");
    EXPECT_FALSE(engine.first().toMap().value("value").toString().isEmpty());
    EXPECT_FALSE(about.engineDependencies().isEmpty());

    EXPECT_FALSE(about.translators().isEmpty());

    // Where the project lives: the desktop's addresses, every one there.
    const auto links = about.links();
    EXPECT_EQ(links.size(), 10);
    for (const auto& value : links) EXPECT_FALSE(value.toString().isEmpty());
    EXPECT_EQ(links.value("issues").toString(),
              GpgFrontend::Shell::kProjectIssuesUrl.toString());
    EXPECT_TRUE(links.value("source").toString().endsWith(
        links.value("sourceShown").toString()));

    // How the Android package was built, only there.
#ifdef Q_OS_ANDROID
    EXPECT_FALSE(about.androidBuild().isEmpty());
#else
    EXPECT_TRUE(about.androidBuild().isEmpty());
#endif
  });
}

// The profile status: what the desktop's About > Status tab tells, the
// secure level, the credential store and the engine among it.
TEST(SettingsModelTest, StatusTellsTheProfileAsTheDesktopDoes) {
  RunOnMainThread([]() {
    GpgFrontend::Mobile::ProfileStatus status;
    QStringList titles;
    QMap<QString, QVariantMap> rows;
    for (const auto& section : status.sections()) {
      titles << section.toMap().value("title").toString();
      for (const auto& row : section.toMap().value("rows").toList()) {
        rows.insert(row.toMap().value("label").toString(), row.toMap());
      }
    }

    // Every section the desktop shows, with something in it.
    EXPECT_TRUE(titles.contains("At a Glance"));
    EXPECT_TRUE(titles.contains("Profile"));
    EXPECT_TRUE(titles.contains("OpenPGP Engines"));

    // The desktop's captions, without their colon.
    EXPECT_TRUE(rows.contains("Secure Level"));
    EXPECT_TRUE(rows.contains("Application Key Protection"));
    EXPECT_FALSE(rows.value("Profile ID").value("value").toString().isEmpty());
    EXPECT_TRUE(rows.value("Profile ID").value("mono").toBool());
    // Either named or said to be missing, with why.
    EXPECT_TRUE(rows.contains("System Credential Store"));

    // The phone's one engine; nothing of GnuPG's, and no running mode.
    EXPECT_EQ(rows.value("rPGP").value("value"), "Available");
#if !GF_ENGINE_GNUPG
    EXPECT_FALSE(rows.contains("GnuPG Offline Mode"));
    EXPECT_FALSE(rows.contains("Pinentry Program Path"));
#endif
#ifdef Q_OS_ANDROID
    EXPECT_FALSE(rows.contains("Running Mode"));
#endif

    // Copied as the desktop copies it.
    const auto text = status.text();
    EXPECT_TRUE(text.contains("[At a Glance]"));
    EXPECT_TRUE(text.contains("Secure Level: "));
  });
}

TEST(SettingsModelTest, TheLongestCacheTimeIsNeverTheShorter) {
  RunOnMainThread([]() {
    SettingsModel model;
    const auto keys = Keys(model);
    const auto ttl =
        static_cast<int>(keys.indexOf(SettingItems::kPasswordCacheTtl.Key()));
    const auto max_ttl = static_cast<int>(
        keys.indexOf(SettingItems::kPasswordCacheMaxTtl.Key()));
    ASSERT_GE(ttl, 0);
    ASSERT_GE(max_ttl, 0);

    ASSERT_TRUE(model.setValue(max_ttl, 600));
    ASSERT_TRUE(model.setValue(ttl, 3600));
    // As the engine has it, and the page shows it.
    EXPECT_EQ(SettingItems::kPasswordCacheMaxTtl.Read(GetSettings()), 3600);
    EXPECT_EQ(model.data(model.index(max_ttl), SettingsModel::kValueRole),
              3600);

    // Only one of its choices: no other number comes in from the page.
    EXPECT_FALSE(model.setValue(ttl, 12345));
    model.setValue(ttl, SettingItems::kPasswordCacheTtl.Default());
    model.setValue(max_ttl, SettingItems::kPasswordCacheMaxTtl.Default());
  });
}

TEST(SettingsModelTest, ATimeSaysItsUnitAndOffersItsDefault) {
  RunOnMainThread([]() {
    SettingsModel model;
    const auto keys = Keys(model);

    const auto ttl = model.index(
        static_cast<int>(keys.indexOf(SettingItems::kPasswordCacheTtl.Key())));
    ASSERT_TRUE(ttl.isValid());
    EXPECT_EQ(model.data(ttl, SettingsModel::kUnitRole), "seconds");
    EXPECT_EQ(model.data(ttl, SettingsModel::kSectionRole), "passphrases");
    // A cache time is one of the offered spans, nothing else.
    EXPECT_EQ(model.data(ttl, SettingsModel::kCustomRole), false);
    const auto days = model.index(
        static_cast<int>(keys.indexOf(SettingItems::kExpiringSoonDays.Key())));
    ASSERT_TRUE(days.isValid());
    EXPECT_EQ(model.data(days, SettingsModel::kUnitRole), "days");
    EXPECT_EQ(model.data(days, SettingsModel::kSectionRole), "keys");
    EXPECT_EQ(model.data(days, SettingsModel::kCustomRole), true);

    // A fresh profile's value is one of the choices, never a custom one.
    for (const auto& offer : SettingsModel::Offered()) {
      if (offer.choices.isEmpty()) continue;
      const auto fallback = std::visit(
          [](const auto* setting) {
            return QVariant::fromValue(setting->Default()).toLongLong();
          },
          offer.item);
      EXPECT_TRUE(std::any_of(offer.choices.cbegin(), offer.choices.cend(),
                              [fallback](const QVariant& c) {
                                return c.toLongLong() == fallback;
                              }));
    }
  });
}

// How the Text page's editor shows text: four rows of their own section,
// only the values offered, heard by every page's model at once.
TEST(SettingsModelTest, TheEditorTakesOnlyWhatIsOffered) {
  RunOnMainThread([]() {
    SettingsModel settings_page;
    SettingsModel text_page;
    int heard = 0;
    QObject::connect(&text_page, &SettingsModel::SignalEditorChanged,
                     [&heard]() { ++heard; });
    const auto keys = Keys(settings_page);
    const auto row = [&keys](const SettingMeta& meta) {
      return static_cast<int>(keys.indexOf(QString::fromLatin1(meta.key)));
    };

    const auto defaults = SettingsModel::Editor();
    EXPECT_EQ(defaults.value("font").toString(), "system");
    EXPECT_EQ(defaults.value("size").toInt(), 16);
    EXPECT_EQ(defaults.value("direction").toString(), "auto");
    EXPECT_EQ(defaults.value("alignment").toString(), "auto");

    for (const auto* meta :
         {static_cast<const SettingMeta*>(&SettingItems::kEditorFont),
          static_cast<const SettingMeta*>(&SettingItems::kEditorFontSize),
          static_cast<const SettingMeta*>(&SettingItems::kEditorDirection),
          static_cast<const SettingMeta*>(&SettingItems::kEditorAlignment)}) {
      const auto at = row(*meta);
      ASSERT_GE(at, 0) << meta->key;
      const auto index = settings_page.index(at);
      EXPECT_EQ(settings_page.data(index, SettingsModel::kSectionRole),
                "editor");
      EXPECT_EQ(settings_page.data(index, SettingsModel::kCustomRole), false);
    }
    EXPECT_EQ(
        settings_page
            .data(settings_page.index(row(SettingItems::kEditorDirection)),
                  SettingsModel::kChoicesRole)
            .toStringList(),
        (QStringList{"auto", "ltr", "rtl"}));

    // Nothing that is not offered: no unknown face, no size out of reach.
    EXPECT_FALSE(settings_page.setValue(row(SettingItems::kEditorFont),
                                        QStringLiteral("comic")));
    EXPECT_FALSE(settings_page.setValue(row(SettingItems::kEditorFontSize), 3));
    EXPECT_FALSE(
        settings_page.setValue(row(SettingItems::kEditorFontSize), 200));
    EXPECT_FALSE(settings_page.setValue(row(SettingItems::kEditorAlignment),
                                        QStringLiteral("centre")));
    EXPECT_EQ(heard, 0);

    ASSERT_TRUE(settings_page.setValue(row(SettingItems::kEditorFont),
                                       QStringLiteral("serif")));
    ASSERT_TRUE(settings_page.setValue(row(SettingItems::kEditorFontSize), 20));
    ASSERT_TRUE(settings_page.setValue(row(SettingItems::kEditorDirection),
                                       QStringLiteral("rtl")));
    EXPECT_EQ(heard, 3);
    const auto now = text_page.Editor();
    EXPECT_EQ(now.value("font").toString(), "serif");
    EXPECT_EQ(now.value("size").toInt(), 20);
    EXPECT_EQ(now.value("direction").toString(), "rtl");

    // Kept: a model made later reads them back.
    EXPECT_EQ(SettingsModel().Editor().value("size").toInt(), 20);

    settings_page.setValue(row(SettingItems::kEditorFont),
                           QStringLiteral("system"));
    settings_page.setValue(row(SettingItems::kEditorFontSize), 16);
    settings_page.setValue(row(SettingItems::kEditorDirection),
                           QStringLiteral("auto"));
  });
}

TEST(SettingsModelTest, ClearingSharedFilesEmptiesTheStoreAndItsSize) {
  RunOnMainThread([]() {
    auto* store = SharedFileStore();
    ASSERT_NE(store, nullptr);
    const auto staged =
        QStandardPaths::writableLocation(QStandardPaths::CacheLocation) +
        "/settings-test-staged.txt";
    QFile file(staged);
    ASSERT_TRUE(file.open(QIODevice::WriteOnly));
    file.write("shared");
    file.close();
    ASSERT_TRUE(store
                    ->Retain(staged, "shared.txt", true,
                             QDateTime::currentDateTimeUtc())
                    .has_value());

    SettingsModel model;
    EXPECT_GE(model.SharedFileCount(), 1);
    // What the page says the files take is what the store holds.
    qint64 held = 0;
    for (const auto& entry : store->Entries()) held += entry.size;
    EXPECT_GE(held, 6);
    EXPECT_EQ(model.SharedFileSize(), held);
    // The page asks for them again as it is shown: said to whoever binds.
    QSignalSpy told(&model, &SettingsModel::SignalSharedFilesChanged);
    model.refreshSharedFiles();
    EXPECT_EQ(told.count(), 1);
    model.clearSharedFiles();
    EXPECT_EQ(model.SharedFileCount(), 0);
    EXPECT_EQ(model.SharedFileSize(), 0);
    EXPECT_TRUE(store->Entries().isEmpty());
  });
}

}  // namespace GpgFrontend::Test::Mobile
