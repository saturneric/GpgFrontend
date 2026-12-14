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

#include "GFCoreTest.h"
#include "boot/Initialize.h"
#include "core/function/GlobalSettingStation.h"
#include "core/function/SettingCatalog.h"

namespace GpgFrontend::Test {

// The GnuPG settings' GPGME debug log goes beside the application's own log in
// the profile, not into the working directory the program was started from.
TEST_F(GFCoreTest, TheGpgmeDebugLogIsWrittenToTheLogDirectory) {
  const auto had_debug = qEnvironmentVariableIsSet("GPGME_DEBUG");
  const auto old_debug = qgetenv("GPGME_DEBUG");
  const bool old_setting =
      SettingItems::kEnableGpgmeDebugLog.Read(GetSettings());
  const auto put_back = qScopeGuard([&]() {
    auto s = GetSettings();
    SettingItems::kEnableGpgmeDebugLog.Write(s, old_setting);
    if (had_debug) {
      qputenv("GPGME_DEBUG", old_debug);
    } else {
      qunsetenv("GPGME_DEBUG");
    }
    qunsetenv(kEnvGpgmeDebugFromSetting);
  });

  {
    auto s = GetSettings();
    SettingItems::kEnableGpgmeDebugLog.Write(s, true);
  }
  qunsetenv("GPGME_DEBUG");
  InitGlobalPathEnv();

  const auto log_dir = GlobalSettingStation::GetInstance().GetAppLogPath();
  ASSERT_FALSE(log_dir.isEmpty());
  const auto expected = QByteArray::number(9) +
                        QString(QDir::listSeparator()).toLatin1() +
                        QFile::encodeName(QDir(log_dir).filePath("gpgme.log"));
  EXPECT_EQ(qgetenv("GPGME_DEBUG"), expected);
  EXPECT_FALSE(
      qgetenv("GPGME_DEBUG")
          .contains(QFile::encodeName(QDir::currentPath() + "/gpgme.log")));
}

// Off, nothing is asked of GPGME.
TEST_F(GFCoreTest, TheGpgmeDebugLogIsOffUnlessAskedFor) {
  const auto had_debug = qEnvironmentVariableIsSet("GPGME_DEBUG");
  const auto old_debug = qgetenv("GPGME_DEBUG");
  const bool old_setting =
      SettingItems::kEnableGpgmeDebugLog.Read(GetSettings());
  const auto put_back = qScopeGuard([&]() {
    auto s = GetSettings();
    SettingItems::kEnableGpgmeDebugLog.Write(s, old_setting);
    if (had_debug) qputenv("GPGME_DEBUG", old_debug);
  });

  {
    auto s = GetSettings();
    SettingItems::kEnableGpgmeDebugLog.Write(s, false);
  }
  qunsetenv("GPGME_DEBUG");
  qunsetenv(kEnvGpgmeDebugFromSetting);
  InitGlobalPathEnv();
  EXPECT_FALSE(qEnvironmentVariableIsSet("GPGME_DEBUG"));
}

// A deep restart hands this process's environment on. The debug log switched
// off before it stayed on in the successor, which found GPGME_DEBUG still set.
TEST_F(GFCoreTest, TheGpgmeDebugLogSwitchedOffIsOffAfterARestart) {
  const auto had_debug = qEnvironmentVariableIsSet("GPGME_DEBUG");
  const auto old_debug = qgetenv("GPGME_DEBUG");
  const bool old_setting =
      SettingItems::kEnableGpgmeDebugLog.Read(GetSettings());
  const auto put_back = qScopeGuard([&]() {
    auto s = GetSettings();
    SettingItems::kEnableGpgmeDebugLog.Write(s, old_setting);
    if (had_debug) {
      qputenv("GPGME_DEBUG", old_debug);
    } else {
      qunsetenv("GPGME_DEBUG");
    }
    qunsetenv(kEnvGpgmeDebugFromSetting);
  });
  const auto set_log = [](bool on) {
    auto s = GetSettings();
    SettingItems::kEnableGpgmeDebugLog.Write(s, on);
  };

  qunsetenv("GPGME_DEBUG");
  qunsetenv(kEnvGpgmeDebugFromSetting);
  set_log(true);
  InitGlobalPathEnv();
  ASSERT_TRUE(qEnvironmentVariableIsSet("GPGME_DEBUG"));

  // What the successor inherits, with the setting now off.
  set_log(false);
  InitGlobalPathEnv();
  EXPECT_FALSE(qEnvironmentVariableIsSet("GPGME_DEBUG"));
  EXPECT_FALSE(qEnvironmentVariableIsSet(kEnvGpgmeDebugFromSetting));

  // One the user set is theirs, and stays.
  qputenv("GPGME_DEBUG", "3");
  InitGlobalPathEnv();
  EXPECT_EQ(qgetenv("GPGME_DEBUG"), QByteArray("3"));
}

// The custom GnuPG directory went in front of PATH once per deep restart, and
// stayed there after the setting was switched off.
TEST_F(GFCoreTest, TheCustomGnuPGDirectoryIsInPathOnceAndOnlyWhileAskedFor) {
  const auto old_path = qgetenv("PATH");
  const bool old_use =
      SettingItems::kUseCustomGnuPGInstallPath.Read(GetSettings());
  const auto old_dir =
      SettingItems::kCustomGnuPGInstallPath.Read(GetSettings());
  const auto put_back = qScopeGuard([&]() {
    auto s = GetSettings();
    SettingItems::kUseCustomGnuPGInstallPath.Write(s, old_use);
    SettingItems::kCustomGnuPGInstallPath.Write(s, old_dir);
    qputenv("PATH", old_path);
    qunsetenv(kEnvPathPrepended);
  });

  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  const auto entry = QDir::toNativeSeparators(QDir(dir.path()).absolutePath());
  const auto set_custom = [&dir](bool on) {
    auto s = GetSettings();
    SettingItems::kUseCustomGnuPGInstallPath.Write(s, on);
    SettingItems::kCustomGnuPGInstallPath.Write(s, dir.path());
  };

  qunsetenv(kEnvPathPrepended);
  set_custom(true);
  InitGlobalPathEnv();
  const auto prepended =
      entry + QDir::listSeparator() + QString::fromLocal8Bit(old_path);
  EXPECT_EQ(qEnvironmentVariable("PATH"), prepended);

  // A deep restart with the setting still on: once, not twice.
  InitGlobalPathEnv();
  EXPECT_EQ(qEnvironmentVariable("PATH"), prepended);

  // And with it switched off: gone.
  set_custom(false);
  InitGlobalPathEnv();
  EXPECT_EQ(qgetenv("PATH"), old_path);
  EXPECT_FALSE(qEnvironmentVariableIsSet(kEnvPathPrepended));
}

}  // namespace GpgFrontend::Test
