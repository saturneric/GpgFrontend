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
#include "plat/common/PipeBase64.h"
#include "plat/common/PipeSession.h"
#include "plat/common/PlatformEnv.h"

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
  EXPECT_EQ(Platform::LinuxPinentryCandidates(true),
            QStringList({"pinentry-gnome3", "pinentry-qt", "pinentry-gtk",
                         "pinentry-gtk2"}));
}

TEST(PinentryTest, CandidatesSkipGnome3WithoutSessionBus) {
  const auto candidates = Platform::LinuxPinentryCandidates(false);
  EXPECT_FALSE(candidates.contains("pinentry-gnome3"));
  ASSERT_FALSE(candidates.isEmpty());
  EXPECT_EQ(candidates.front(), "pinentry-qt");
}

#ifdef Q_OS_LINUX
TEST(PinentryTest, SessionBusFromAddressVariable) {
  const ScopedEnv address("DBUS_SESSION_BUS_ADDRESS",
                          QByteArray("unix:path=/nonexistent/bus"));
  const ScopedEnv runtime("XDG_RUNTIME_DIR", std::nullopt);
  EXPECT_TRUE(Platform::HasDBusSessionBus());
}

TEST(PinentryTest, SessionBusFromRuntimeDirSocket) {
  QTemporaryDir runtime_dir;
  ASSERT_TRUE(runtime_dir.isValid());

  const ScopedEnv address("DBUS_SESSION_BUS_ADDRESS", std::nullopt);
  const ScopedEnv runtime("XDG_RUNTIME_DIR", runtime_dir.path().toLocal8Bit());
  EXPECT_FALSE(Platform::HasDBusSessionBus());

  QFile bus(runtime_dir.filePath("bus"));
  ASSERT_TRUE(bus.open(QIODevice::WriteOnly));
  bus.close();
  EXPECT_TRUE(Platform::HasDBusSessionBus());
}

TEST(PinentryTest, NoSessionBusWithoutAddressOrRuntimeDir) {
  const ScopedEnv address("DBUS_SESSION_BUS_ADDRESS", std::nullopt);
  const ScopedEnv runtime("XDG_RUNTIME_DIR", std::nullopt);
  EXPECT_FALSE(Platform::HasDBusSessionBus());
}

TEST(PinentryTest, TheLinuxSearchFollowsTheSessionBus) {
  {
    const ScopedEnv address("DBUS_SESSION_BUS_ADDRESS", std::nullopt);
    const ScopedEnv runtime("XDG_RUNTIME_DIR", std::nullopt);
    const auto search = Platform::PinentrySearchOrder();
    EXPECT_EQ(search.names, Platform::LinuxPinentryCandidates(false));
    EXPECT_TRUE(search.directories.contains("/usr/bin"));
  }
  const ScopedEnv address("DBUS_SESSION_BUS_ADDRESS",
                          QByteArray("unix:path=/nonexistent/bus"));
  EXPECT_EQ(Platform::PinentrySearchOrder().names.front(), "pinentry-gnome3");
}
#endif

// A Flatpak ships its pinentry at a fixed path, taken as it is.
TEST(PinentryTest, APackagedPinentryIsTakenWithoutASearch) {
  {
    const ScopedEnv container("container", QByteArray("flatpak"));
    EXPECT_EQ(Platform::PinentrySearchOrder().packaged, "/app/bin/pinentry-qt");
    EXPECT_EQ(DecidePinentry(), "/app/bin/pinentry-qt");
  }
  const ScopedEnv container("container", std::nullopt);
  EXPECT_TRUE(Platform::PinentrySearchOrder().packaged.isEmpty());
}

TEST(PinentryTest, OnlyWindowsNeedsNoPinentryOfItsOwn) {
#ifdef Q_OS_WINDOWS
  EXPECT_FALSE(Platform::PinentrySearchOrder().must_be_found);
#else
  EXPECT_TRUE(Platform::PinentrySearchOrder().must_be_found);
#endif
}

// gfpipe asks with the desktop's prompt only for someone at the desktop.
TEST(PipeSessionTest, ADesktopIsAskedOnUnlessGfpipeRunsOverSsh) {
  EXPECT_TRUE(PipeGuiSession(":0", nullptr, nullptr, false));
  EXPECT_TRUE(PipeGuiSession(nullptr, "wayland-0", nullptr, false));
  EXPECT_TRUE(PipeGuiSession(":0", "wayland-0", "", false));
  EXPECT_FALSE(PipeGuiSession(nullptr, nullptr, nullptr, false));
  EXPECT_FALSE(PipeGuiSession("", "", nullptr, false));
  // ssh -X, or DISPLAY=:0 set by hand in an SSH login: the system prompt
  // would show on the desktop's seat, where nobody need be.
  EXPECT_FALSE(PipeGuiSession("localhost:10.0", nullptr,
                              "192.0.2.1 50000 192.0.2.2 22", false));
  EXPECT_FALSE(
      PipeGuiSession(":0", "wayland-0", "192.0.2.1 50000 192.0.2.2 22", false));
}

// A tmux or screen shell keeps the desktop's DISPLAY even when it was
// reattached over SSH, so the terminal is asked instead.
TEST(PipeSessionTest, AMultiplexedShellIsAskedOnItsTerminal) {
  EXPECT_TRUE(PipeInMultiplexer("/tmp/tmux-1000/default,1234,0", nullptr));
  EXPECT_TRUE(PipeInMultiplexer(nullptr, "1234.pts-0.host"));
  EXPECT_FALSE(PipeInMultiplexer(nullptr, nullptr));
  EXPECT_FALSE(PipeInMultiplexer("", ""));
  EXPECT_FALSE(PipeGuiSession(":0", "wayland-0", nullptr, true));
}

namespace {

auto PipeEncode(std::string_view bytes) -> std::string {
  return PipeToBase64(reinterpret_cast<const uint8_t*>(bytes.data()),
                      bytes.size());
}

}  // namespace

// gfpipe keeps a passphrase in the key store as base64: any byte goes in and
// comes back, whatever its length, padded or not.
TEST(PipeBase64Test, EveryByteRoundTrips) {
  EXPECT_EQ(PipeEncode(""), "");
  EXPECT_EQ(PipeEncode("f"), "Zg==");
  EXPECT_EQ(PipeEncode("fo"), "Zm8=");
  EXPECT_EQ(PipeEncode("foo"), "Zm9v");
  EXPECT_EQ(PipeEncode("foobar"), "Zm9vYmFy");

  std::string all;
  for (int c = 0; c < 256; ++c) all.push_back(static_cast<char>(c));
  for (std::size_t length = 0; length <= all.size(); ++length) {
    const auto bytes = all.substr(0, length);
    std::string decoded;
    EXPECT_TRUE(PipeFromBase64(PipeEncode(bytes), decoded)) << length;
    EXPECT_EQ(decoded, bytes) << length;
  }

  // Unpadded, as another writer may have stored it.
  std::string decoded;
  EXPECT_TRUE(PipeFromBase64("Zm8", decoded));
  EXPECT_EQ(decoded, "fo");
}

// What is not base64 is not read as a passphrase.
TEST(PipeBase64Test, ACharacterOutsideTheAlphabetIsRefused) {
  for (const auto* text : {"Zm9v!", "Zm 9v", "Zm9v\n", "-_8="}) {
    std::string decoded;
    EXPECT_FALSE(PipeFromBase64(text, decoded)) << text;
  }
}

// A lone character at the end holds six bits, too few for a byte: the entry
// was cut short. It used to decode to what came before it and be read back
// as a passphrase, an empty one for an entry of one character.
TEST(PipeBase64Test, ATruncatedEntryIsRefused) {
  for (const auto* text : {"Q", "Q=", "Q===", "Zm9vY", "Zm9vY==="}) {
    std::string decoded;
    EXPECT_FALSE(PipeFromBase64(text, decoded)) << text;
  }
  // Two or three characters past a group are a whole byte or two.
  std::string decoded;
  EXPECT_TRUE(PipeFromBase64("Zm9vYg", decoded));
  EXPECT_EQ(decoded, "foob");
}

TEST(PlatformEnvTest, InstallLayoutAnswersArePerPlatform) {
#ifdef Q_OS_WINDOWS
  EXPECT_EQ(Platform::BundledGnuPGDir("C:/gf/bin"), "C:/gf/bin/../gnupg/bin");
  EXPECT_TRUE(Platform::InstalledSettingsFilePath().endsWith("/config.ini"));
#else
  EXPECT_TRUE(Platform::BundledGnuPGDir("/opt/gf/bin").isEmpty());
  EXPECT_TRUE(Platform::InstalledSettingsFilePath().isEmpty());
#endif
#ifndef Q_OS_ANDROID
  EXPECT_TRUE(Platform::RequestedLogLevelProperty().isEmpty());
#endif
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

TEST(GpgConfOutputTest, ExecutablesAreNamedAsThePlatformNamesThem) {
#ifdef Q_OS_WINDOWS
  EXPECT_EQ(Platform::ExecutableFileName("gpgconf"), "gpgconf.exe");
#else
  EXPECT_EQ(Platform::ExecutableFileName("gpgconf"), "gpgconf");
#endif
  for (const auto& path : Platform::GpgconfFallbackPaths()) {
    EXPECT_TRUE(QFileInfo(path).fileName().startsWith("gpgconf"))
        << path.toStdString();
  }
#ifdef Q_OS_MACOS
  EXPECT_TRUE(Platform::BundledHelperPath("/A.app/Contents/MacOS", "gfpipe")
                  .endsWith("Contents/Helpers/gfpipe"));
#else
  EXPECT_EQ(QFileInfo(Platform::BundledHelperPath("/opt/gf/bin", "gfpipe"))
                .fileName(),
            Platform::ExecutableFileName("gfpipe"));
#endif
}

}  // namespace GpgFrontend::Test
