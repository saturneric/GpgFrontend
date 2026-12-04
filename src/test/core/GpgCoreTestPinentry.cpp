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

#include "core/utils/GpgUtils.h"

namespace GpgFrontend::Test {

namespace {

// Sets or clears one environment variable and puts the old value back.
class ScopedEnv {
 public:
  ScopedEnv(const char* name, const std::optional<QByteArray>& value)
      : name_(name),
        had_(qEnvironmentVariableIsSet(name)),
        old_(qgetenv(name)) {
    if (value) {
      qputenv(name, *value);
    } else {
      qunsetenv(name);
    }
  }

  ~ScopedEnv() {
    if (had_) {
      qputenv(name_, old_);
    } else {
      qunsetenv(name_);
    }
  }

  ScopedEnv(const ScopedEnv&) = delete;
  auto operator=(const ScopedEnv&) -> ScopedEnv& = delete;

 private:
  const char* name_;
  bool had_;
  QByteArray old_;
};

}  // namespace

TEST(PinentryTest, CandidatesPreferGnome3WithSessionBus) {
  EXPECT_EQ(LinuxPinentryCandidates(true),
            QStringList({"pinentry-gnome3", "pinentry-qt", "pinentry-gtk",
                         "pinentry-gtk2"}));
}

TEST(PinentryTest, CandidatesSkipGnome3WithoutSessionBus) {
  const auto candidates = LinuxPinentryCandidates(false);
  EXPECT_FALSE(candidates.contains("pinentry-gnome3"));
  ASSERT_FALSE(candidates.isEmpty());
  EXPECT_EQ(candidates.front(), "pinentry-qt");
}

#ifdef Q_OS_LINUX
TEST(PinentryTest, SessionBusFromAddressVariable) {
  const ScopedEnv address("DBUS_SESSION_BUS_ADDRESS",
                          QByteArray("unix:path=/nonexistent/bus"));
  const ScopedEnv runtime("XDG_RUNTIME_DIR", std::nullopt);
  EXPECT_TRUE(HasDBusSessionBus());
}

TEST(PinentryTest, SessionBusFromRuntimeDirSocket) {
  QTemporaryDir runtime_dir;
  ASSERT_TRUE(runtime_dir.isValid());

  const ScopedEnv address("DBUS_SESSION_BUS_ADDRESS", std::nullopt);
  const ScopedEnv runtime("XDG_RUNTIME_DIR", runtime_dir.path().toLocal8Bit());
  EXPECT_FALSE(HasDBusSessionBus());

  QFile bus(runtime_dir.filePath("bus"));
  ASSERT_TRUE(bus.open(QIODevice::WriteOnly));
  bus.close();
  EXPECT_TRUE(HasDBusSessionBus());
}

TEST(PinentryTest, NoSessionBusWithoutAddressOrRuntimeDir) {
  const ScopedEnv address("DBUS_SESSION_BUS_ADDRESS", std::nullopt);
  const ScopedEnv runtime("XDG_RUNTIME_DIR", std::nullopt);
  EXPECT_FALSE(HasDBusSessionBus());
}
// gpgconf escapes these on every platform, not only a Windows drive colon.
TEST(GpgConfOutputTest, EveryEscapedFieldIsDecoded) {
  EXPECT_EQ(DecodeGpgConfField("C%3a\\GnuPG\\bin\\gpg.exe"),
            "C:\\GnuPG\\bin\\gpg.exe");
  EXPECT_EQ(DecodeGpgConfField("/opt/a%3ab/gpg"), "/opt/a:b/gpg");
  EXPECT_EQ(DecodeGpgConfField("50%25%2c more"), "50%, more");
  EXPECT_EQ(DecodeGpgConfField("/home/j%c3%bcrgen/gpg"),
            u"/home/j\u00fcrgen/gpg"_s);
  EXPECT_EQ(DecodeGpgConfField("/usr/bin/gpg"), "/usr/bin/gpg");
}

#endif

}  // namespace GpgFrontend::Test
