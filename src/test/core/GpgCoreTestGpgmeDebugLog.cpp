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
  InitGlobalPathEnv();
  EXPECT_FALSE(qEnvironmentVariableIsSet("GPGME_DEBUG"));
}

}  // namespace GpgFrontend::Test
