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

#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QTemporaryDir>

#include "GpgFrontendTest.h"
#include "SdkTestContext.h"
#include "core/function/GlobalSettingStation.h"
#include "core/module/ModuleSettingsPolicy.h"
#include "sdk/GFSDK.hpp"
#include "sdk/GFSDKHostCommands.hpp"

/**
 * @file GpgCoreTestModuleSettingsPolicy.cpp
 * @brief Which settings a module reaches, now that it names keys instead of
 *        holding the application's QSettings object.
 */

namespace GpgFrontend::Test {

using Module::HostSettingAccess;
using Module::ModuleSettingScope;

TEST(ModuleSettingsPolicyTest, ModulesKeepTheGroupTheirDataWasIn) {
  EXPECT_EQ(Module::ModuleSettingsGroup("com.bktus.gpgfrontend.module.email"),
            "email");
  // Instant messaging's settings were the Host's, under "im/", before it
  // became a module; the module reads them where they are.
  EXPECT_EQ(Module::ModuleSettingsGroup("com.bktus.gpgfrontend.module.im"),
            "im");
  EXPECT_EQ(Module::ModuleSettingsGroup(
                "com.bktus.gpgfrontend.module.key_server_sync"),
            "key_server_sync");
  EXPECT_EQ(Module::ModuleSettingsGroup("com.example.new"),
            "modules/com.example.new");
}

TEST(ModuleSettingsPolicyTest, AKeyCannotLeaveTheModulesGroup) {
  EXPECT_TRUE(Module::IsValidModuleSettingKey("servers/default"));
  EXPECT_TRUE(Module::IsValidModuleSettingKey("update_checking_api"));
  for (const auto* bad : {"", "/abs", "trailing/", "a//b", "a/../b", "..",
                          "a/./b", "sp ace", "back\\slash"}) {
    EXPECT_FALSE(Module::IsValidModuleSettingKey(bad)) << bad;
  }
  EXPECT_TRUE(Module::ResolveModuleSettingKey("com.example.m",
                                              ModuleSettingScope::kMODULE,
                                              "../email/x", false)
                  .isEmpty());
  EXPECT_EQ(Module::ResolveModuleSettingKey(
                "com.example.m", ModuleSettingScope::kMODULE, "a/b", true),
            "modules/com.example.m/a/b");
}

TEST(ModuleSettingsPolicyTest, OnlyAllowlistedHostSettingsAreShared) {
  EXPECT_EQ(Module::HostSettingAccessFor("network/prohibit_update_check"),
            HostSettingAccess::kREAD_WRITE);
  EXPECT_EQ(Module::HostSettingAccessFor("network/proxy/password"),
            HostSettingAccess::kNONE);
  EXPECT_EQ(Module::ResolveModuleSettingKey(
                "com.example.m", ModuleSettingScope::kHOST,
                "network/prohibit_update_check", false),
            "network/prohibit_update_check");
  EXPECT_TRUE(Module::ResolveModuleSettingKey(
                  "com.example.m", ModuleSettingScope::kHOST,
                  "general/confirm_import_keys", false)
                  .isEmpty());
}

// Any module may read whether update checks are prohibited; only the
// update-check module may change it, so no other module can turn the network
// access back on.
TEST(ModuleSettingsPolicyTest, OnlyTheUpdateModuleWritesTheUpdateSwitch) {
  constexpr auto kKey = "network/prohibit_update_check";
  constexpr auto kUpdater = "com.bktus.gpgfrontend.module.version_checking";
  EXPECT_EQ(Module::HostSettingAccessFor(kUpdater, kKey),
            HostSettingAccess::kREAD_WRITE);
  EXPECT_EQ(Module::HostSettingAccessFor("com.example.m", kKey),
            HostSettingAccess::kREAD);
  EXPECT_EQ(Module::ResolveModuleSettingKey(kUpdater, ModuleSettingScope::kHOST,
                                            kKey, true),
            kKey);
  EXPECT_TRUE(Module::ResolveModuleSettingKey(
                  "com.example.m", ModuleSettingScope::kHOST, kKey, true)
                  .isEmpty());
  EXPECT_EQ(Module::ResolveModuleSettingKey(
                "com.example.m", ModuleSettingScope::kHOST, kKey, false),
            kKey);
  EXPECT_EQ(Module::HostSettingAccessFor("com.example.m", "network/proxy/host"),
            HostSettingAccess::kNONE);
}

// The whole path, through a real minted context: what one module writes the
// other cannot see, and a Host key off the list is refused both ways.
TEST(ModuleSettingsPolicyTest, SettingsRoundTripAndStayPrivate) {
  SdkTestContext a("com.example.settings.a");
  SdkTestContext b("com.example.settings.b");

  ASSERT_TRUE(gf::sdk::SetSetting(a(), GF_SETTING_MODULE, "colour", "blue"));
  EXPECT_EQ(gf::sdk::Setting(a(), GF_SETTING_MODULE, "colour").toString(),
            "blue");
  EXPECT_FALSE(gf::sdk::Setting(b(), GF_SETTING_MODULE, "colour").isValid())
      << "another module's group is invisible";

  ASSERT_TRUE(gf::sdk::SetSetting(a(), GF_SETTING_MODULE, "list",
                                  QStringList{"x", "y"}));
  EXPECT_EQ(gf::sdk::Setting(a(), GF_SETTING_MODULE, "list").toStringList(),
            (QStringList{"x", "y"}));

  EXPECT_FALSE(
      gf::sdk::SetSetting(a(), GF_SETTING_HOST, "general/anything", 1));
  EXPECT_FALSE(
      gf::sdk::Setting(a(), GF_SETTING_HOST, "general/anything").isValid());

  EXPECT_TRUE(gf::sdk::RemoveSetting(a(), GF_SETTING_MODULE, "colour"));
  EXPECT_TRUE(gf::sdk::RemoveSetting(a(), GF_SETTING_MODULE, "list"));
  EXPECT_FALSE(gf::sdk::Setting(a(), GF_SETTING_MODULE, "colour").isValid());

  // Without the storage capability, nothing.
  SdkTestContext none("com.example.settings.none", GF_HOST_CAP_UI);
  EXPECT_FALSE(gf::sdk::SetSetting(none(), GF_SETTING_MODULE, "k", 1));
}

// What a restarted process reads. The settings file keeps a boolean or a
// number only as text unless it is stored typed. A value written before
// module settings were stored typed still reads as it always did.
TEST(ModuleSettingsPolicyTest, SettingsKeepTheirTypesAcrossARestart) {
  constexpr auto kModule = "com.example.settings.typed";
  SdkTestContext a(kModule);
  const auto full = [&](const QString& key) {
    return Module::ResolveModuleSettingKey(kModule, ModuleSettingScope::kMODULE,
                                           key, true);
  };

  const QVariantMap nested{
      {"on", true}, {"n", 3}, {"inner", QVariantMap{{"s", "x"}}}};
  ASSERT_TRUE(gf::sdk::SetSetting(a(), GF_SETTING_MODULE, "flag", false));
  ASSERT_TRUE(gf::sdk::SetSetting(a(), GF_SETTING_MODULE, "count", 5));
  ASSERT_TRUE(gf::sdk::SetSetting(a(), GF_SETTING_MODULE, "name", "blue"));
  ASSERT_TRUE(gf::sdk::SetSetting(a(), GF_SETTING_MODULE, "map", nested));

  // This process still holds the values it wrote. Read them back from a copy
  // of the file, as the next start would, and put those in their place.
  {
    auto settings = GetSettings();
    settings.sync();
    if (!QFileInfo(settings.fileName()).isFile()) {
      GTEST_SKIP() << "the settings are not kept in a file here";
    }
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    const auto copy = dir.filePath("reread.ini");
    ASSERT_TRUE(QFile::copy(settings.fileName(), copy));
    QSettings reread(copy, QSettings::IniFormat);
    for (const auto* key : {"flag", "count", "name", "map"}) {
      ASSERT_TRUE(reread.contains(full(key))) << key;
      settings.setValue(full(key), reread.value(full(key)));
    }
    // A boolean the Host stored plain, as the next start read it: text.
    settings.setValue(full("old_flag"), QStringLiteral("false"));
  }

  const auto flag = gf::sdk::Setting(a(), GF_SETTING_MODULE, "flag");
  EXPECT_EQ(flag.typeId(), QMetaType::Bool);
  EXPECT_FALSE(flag.toBool());

  const auto count = gf::sdk::Setting(a(), GF_SETTING_MODULE, "count");
  EXPECT_EQ(count.typeId(), QMetaType::LongLong);
  EXPECT_EQ(count.toLongLong(), 5);

  const auto name = gf::sdk::Setting(a(), GF_SETTING_MODULE, "name");
  EXPECT_EQ(name.typeId(), QMetaType::QString);
  EXPECT_EQ(name.toString(), "blue");

  const auto map = gf::sdk::Setting(a(), GF_SETTING_MODULE, "map").toMap();
  EXPECT_EQ(map.value("on").typeId(), QMetaType::Bool);
  EXPECT_TRUE(map.value("on").toBool());
  EXPECT_EQ(map.value("n").toLongLong(), 3);
  EXPECT_EQ(map.value("inner").toMap().value("s").toString(), "x");

  const auto old = gf::sdk::Setting(a(), GF_SETTING_MODULE, "old_flag");
  EXPECT_EQ(old.typeId(), QMetaType::QString);
  EXPECT_EQ(old.toString(), "false");

  for (const auto* key : {"flag", "count", "name", "map", "old_flag"}) {
    EXPECT_TRUE(gf::sdk::RemoveSetting(a(), GF_SETTING_MODULE, key)) << key;
  }
}

// The Host's commands are types, and everything about them is derived: a
// wrong field here would be a wrong schema everywhere.
TEST(ModuleSettingsPolicyTest, HostCommandDescriptorsAreWellFormed) {
  const std::array<QCborMap, 21> all = {
      gf::cmd::Describe<gf::cmd::host::DocumentNew>(),
      gf::cmd::Describe<gf::cmd::host::DocumentOpen>(),
      gf::cmd::Describe<gf::cmd::host::DocumentSave>(),
      gf::cmd::Describe<gf::cmd::host::DocumentSaveAs>(),
      gf::cmd::Describe<gf::cmd::host::DocumentClose>(),
      gf::cmd::Describe<gf::cmd::host::DocumentFocus>(),
      gf::cmd::Describe<gf::cmd::host::CryptoEncrypt>(),
      gf::cmd::Describe<gf::cmd::host::CryptoDecrypt>(),
      gf::cmd::Describe<gf::cmd::host::CryptoSign>(),
      gf::cmd::Describe<gf::cmd::host::CryptoVerify>(),
      gf::cmd::Describe<gf::cmd::host::CryptoEncryptSign>(),
      gf::cmd::Describe<gf::cmd::host::CryptoDecryptVerify>(),
      gf::cmd::Describe<gf::cmd::host::KeysImport>(),
      gf::cmd::Describe<gf::cmd::host::KeysOpenManager>(),
      gf::cmd::Describe<gf::cmd::host::KeysChecked>(),
      gf::cmd::Describe<gf::cmd::host::KeysSetChecked>(),
      gf::cmd::Describe<gf::cmd::host::KeysPick>(),
      gf::cmd::Describe<gf::cmd::host::KeysShowDetails>(),
      gf::cmd::Describe<gf::cmd::host::ViewOpen>(),
      gf::cmd::Describe<gf::cmd::host::AppOpenSettings>(),
      gf::cmd::Describe<gf::cmd::host::AppMessage>(),
  };
  QStringList ids;
  for (const auto& d : all) {
    const auto id = d.value(u"id"_s).toString();
    EXPECT_TRUE(id.startsWith("org.gpgfrontend.")) << id.toStdString();
    EXPECT_FALSE(ids.contains(id)) << id.toStdString();
    ids.append(id);
    EXPECT_EQ(d.value(u"args"_s).toMap().value("type").toString(), "object");
    EXPECT_NE(d.value(u"flags"_s).toInteger() & gf::cmd::kNeedsGuiThread, 0)
        << id.toStdString() << ": every Host command touches the UI";
  }

  // The secret-bearing fields are Blobs, so their bytes never enter CBOR.
  const auto open_fields = gf::cmd::Describe<gf::cmd::host::DocumentOpen>()
                               .value("args")
                               .toMap()
                               .value("fields")
                               .toArray();
  bool content_is_blob = false;
  for (const auto& f : open_fields) {
    if (f.toMap().value("name").toString() == "content") {
      content_is_blob =
          f.toMap().value("schema").toMap().value("type").toString() == "blob";
    }
  }
  EXPECT_TRUE(content_is_blob);
}

}  // namespace GpgFrontend::Test
