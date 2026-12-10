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

#include "core/function/SettingCatalog.h"
#include "core/utils/RustUtils.h"

namespace GpgFrontend::Test {

namespace {

auto PolicyFiles() -> QFileInfoList {
  return QDir(QStringLiteral(GF_TEST_SOURCE_DIR) + "/resource/settings_policy")
      .entryInfoList({"*.json"}, QDir::Files);
}

}  // namespace

// Every flavor's settings policy names settings the catalog has, with values
// a setting can hold: a key it renamed would otherwise be dropped unnoticed.
TEST(SettingsPolicyTest, EveryPolicyNamesOnlyCatalogSettings) {
  const auto files = PolicyFiles();
  ASSERT_FALSE(files.isEmpty());

  for (const auto& info : files) {
    QFile file(info.absoluteFilePath());
    ASSERT_TRUE(file.open(QIODevice::ReadOnly))
        << info.fileName().toStdString();
    const auto json = file.readAll();

    const auto raw =
        QJsonDocument::fromJson(json).object().value("defaults").toObject();
    ASSERT_FALSE(raw.isEmpty()) << info.fileName().toStdString();
    EXPECT_EQ(ParseSettingsPolicy(json).size(), raw.size())
        << info.fileName().toStdString()
        << " names a setting the catalog does not have, or an unusable value";

    // A profile the engine knows, or the default would be one it cannot use.
    const auto profile =
        ParseSettingsPolicy(json).value("engine/argon2_s2k_profile");
    if (profile.isValid()) {
      EXPECT_TRUE(profile == QString(kRpgpArgon2ProfileHighMemory) ||
                  profile == QString(kRpgpArgon2ProfileLowMemory))
          << info.fileName().toStdString();
    }
  }
}

// A phone is easier to read memory from than a desktop: its secrets live in
// guarded memory (secure level 2: guard pages, locked against swap).
TEST(SettingsPolicyTest, ThePhoneGuardsItsSecretsInMemory) {
  QFile file(QStringLiteral(GF_TEST_SOURCE_DIR) +
             "/resource/settings_policy/android.json");
  ASSERT_TRUE(file.open(QIODevice::ReadOnly));
  const auto defaults = ParseSettingsPolicy(file.readAll());
  EXPECT_EQ(defaults.value(SettingItems::kSecureLevel.key).toInt(), 2);
}

TEST(SettingsPolicyTest, AnUnknownSettingOrValueIsLeftOut) {
  const auto defaults = ParseSettingsPolicy(
      R"({"defaults": {"no/such_setting": 1,
                       "engine/argon2_s2k_profile": ["low_memory"],
                       "network/fetch_missing_keys": true}})");
  EXPECT_EQ(defaults.size(), 1);
  EXPECT_EQ(defaults.value(SettingItems::kFetchMissingKeys.key),
            QVariant(true));
}

// Where the build compiled a policy in, its defaults are the catalog's.
TEST(SettingsPolicyTest, TheFlavorsPolicyGivesTheDefaults) {
  QFile compiled(QStringLiteral(":/gf/settings_policy.json"));
  if (!compiled.open(QIODevice::ReadOnly)) {
    EXPECT_FALSE(
        FlavorSettingDefault(SettingItems::kArgon2S2kProfile.key).isValid());
    EXPECT_EQ(SettingItems::kArgon2S2kProfile.Default(), "high_memory");
    GTEST_SKIP() << "this flavor has no settings policy";
  }

  const auto defaults = ParseSettingsPolicy(compiled.readAll());
  for (auto it = defaults.cbegin(); it != defaults.cend(); ++it) {
    EXPECT_EQ(FlavorSettingDefault(it.key().toLatin1().constData()), *it)
        << it.key().toStdString();
  }
  if (defaults.contains("engine/argon2_s2k_profile")) {
    EXPECT_EQ(SettingItems::kArgon2S2kProfile.Default(),
              defaults.value("engine/argon2_s2k_profile").toString());
  }
}

// A value of the wrong type is no value: read as T it would be 0 or false.
TEST(SettingItemTest, AValueThatIsNotTheTypeIsNotParsed) {
  EXPECT_EQ(IntSetting::Parse(QVariant(u"12"_s)), 12);
  EXPECT_EQ(IntSetting::Parse(QVariant(3.0)), 3);
  EXPECT_EQ(IntSetting::Parse(QVariant(u"verbose"_s)), std::nullopt);
  EXPECT_EQ(IntSetting::Parse(QVariant(u"99999999999"_s)), std::nullopt);
  EXPECT_EQ(IntSetting::Parse(QVariant()), std::nullopt);

  EXPECT_EQ(BoolSetting::Parse(QVariant(true)), true);
  EXPECT_EQ(BoolSetting::Parse(QVariant(u"TRUE"_s)), true);
  EXPECT_EQ(BoolSetting::Parse(QVariant(u"0"_s)), false);
  EXPECT_EQ(BoolSetting::Parse(QVariant(u"maybe"_s)), std::nullopt);

  EXPECT_EQ(StringSetting::Parse(QVariant(7)), u"7"_s);
}

TEST(SettingItemTest, AMistypedStoredValueReadsAsTheDefault) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  QSettings settings(dir.filePath("config.ini"), QSettings::IniFormat);

  settings.setValue(SettingItems::kLogLevel.key, u"verbose"_s);
  EXPECT_EQ(SettingItems::kLogLevel.Read(settings),
            SettingItems::kLogLevel.Default());

  constexpr BoolSetting kProbe{{.key = "test/probe_flag"}, true};
  settings.setValue(kProbe.key, u"maybe"_s);
  EXPECT_TRUE(kProbe.Read(settings));
  settings.setValue(kProbe.key, false);
  settings.sync();
  EXPECT_FALSE(
      kProbe.Read(QSettings(dir.filePath("config.ini"), QSettings::IniFormat)))
      << "a boolean an INI store kept as text";
}

// The startup resolution of the secure level and the log level: a value that
// is not a number counts as absent, and a number is kept in range.
TEST(SettingItemTest, ALayeredIntSkipsWhatIsNotANumber) {
  const auto& level = SettingItems::kLogLevel;

  EXPECT_EQ(
      ResolveLayeredIntSetting(level, QVariant(u"high"_s), QVariant(2), -1, 4),
      2);
  EXPECT_EQ(ResolveLayeredIntSetting(level, QVariant(), QVariant(u"verbose"_s),
                                     -1, 4),
            level.Default());
  EXPECT_EQ(ResolveLayeredIntSetting(level, QVariant(9), QVariant(1), -1, 4),
            4);
  EXPECT_EQ(ResolveLayeredIntSetting(level, QVariant(), QVariant(), -1, 4),
            level.Default());
}

// A ring buffer capacity pinned in profile.json or edited into config.ini was
// only checked for > 0: two billion entries were allocated at every start,
// which ended in an abort before any dialog could say why.
TEST(SettingItemTest, TheLogRingBufferCapacityStaysInItsBounds) {
  const auto& capacity = SettingItems::kLogRingBufferCapacity;
  const auto resolve = [&capacity](const QVariant& pinned,
                                   const QVariant& stored) {
    return ResolveLayeredIntSetting(capacity, pinned, stored,
                                    SettingItems::kMinLogRingBufferCapacity,
                                    SettingItems::kMaxLogRingBufferCapacity);
  };

  EXPECT_EQ(resolve(QVariant(2000000000), QVariant()),
            SettingItems::kMaxLogRingBufferCapacity);
  EXPECT_EQ(resolve(QVariant(), QVariant(u"2000000000"_s)),
            SettingItems::kMaxLogRingBufferCapacity);
  EXPECT_EQ(resolve(QVariant(), QVariant(1)),
            SettingItems::kMinLogRingBufferCapacity);
  EXPECT_EQ(resolve(QVariant(), QVariant(4096)), 4096);
  EXPECT_EQ(resolve(QVariant(), QVariant()), capacity.Default());
  EXPECT_GE(capacity.Default(), SettingItems::kMinLogRingBufferCapacity);
  EXPECT_LE(capacity.Default(), SettingItems::kMaxLogRingBufferCapacity);
}

}  // namespace GpgFrontend::Test
