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

#include "plat/common/PlatformEnv.h"

#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>

#ifndef Q_OS_WINDOWS
#include <sys/un.h>
#endif

#ifdef Q_OS_ANDROID
#include <sys/system_properties.h>

#include <array>
#endif

#include "core/profile/ProfileSecureKeyManager.h"
#include "core/utils/CommonUtils.h"

namespace GpgFrontend::Platform {

auto DefaultAppKeyProtection() -> AppKeyProtection {
#ifdef Q_OS_ANDROID
  return AppKeyProtection::kKEYCHAIN;
#else
  return AppKeyProtection::kNONE;
#endif
}

auto AppImageDirPath() -> QString {
#ifdef Q_OS_LINUX
  if (!IsAppImageENV()) return {};

  const auto dir = QFileInfo(qEnvironmentVariable("APPIMAGE")).canonicalPath();

  // canonicalPath() answers "." -- not an empty string -- when $APPIMAGE names
  // a file that is not there. Taken at face value that is a relative data
  // root, so the profile would follow the process's working directory.
  return QDir::isAbsolutePath(dir) ? dir : QString{};
#else
  return {};
#endif
}

auto PackagedModuleRoot(const QString &app_dir) -> QString {
#if defined(Q_OS_LINUX)
  // AppImage, whether mounted or extracted. Under `gpgfrontend/` rather
  // than directly under `usr/lib`, matching the install layout: the
  // namespace root holds directories that a deployment tool walking
  // `usr/lib` would otherwise scan.
  //
  // $APPIMAGE is set only when the .AppImage FILE is executed. AppRun sets
  // $APPDIR in both cases -- including after `--appimage-extract`, which is
  // how the image is run on a system without FUSE, and a workflow AppImage
  // documents. Keying on $APPIMAGE alone sent an extracted run looking for
  // modules beside the binary, where there are none, and the application
  // started perfectly well with no modules and nothing to say about it.
  //
  // The extracted case is existence-checked rather than trusted: $APPDIR is
  // a convention and a stray one must not redirect module discovery. When
  // $APPIMAGE is set the answer is returned regardless, so a broken image
  // still reports the path it meant to use.
  Q_UNUSED(app_dir)
  const auto appdir = qEnvironmentVariable("APPDIR");
  if (!appdir.isEmpty()) {
    const auto candidate = appdir + "/usr/lib/gpgfrontend/modules";
    if (IsAppImageENV() || QFileInfo(candidate).isDir()) return candidate;
  }
  if (IsFlatpakENV()) return u"/app/lib/gpgfrontend/modules"_s;
  return {};
#elif defined(Q_OS_WINDOWS)
  // The portable and installer payloads are flat: gpgfrontend.exe in bin/
  // with the namespaces beside it. Checked rather than returned
  // unconditionally, so a Windows `cmake --install` -- which produces
  // <prefix>/bin and <prefix>/lib/gpgfrontend/modules like every other
  // platform -- falls through to the relocatable answer instead of being
  // told the modules are somewhere they are not.
  const auto payload = app_dir + "/../modules";
  return QFileInfo(payload).isDir() ? payload : QString{};
#elif defined(Q_OS_MACOS) && !defined(GF_BUILD_DEBUG)
  // Contents/MacOS/.. -> Contents. `PlugIns` held loose libraries, which is
  // what this layout stopped shipping; a descriptor is a resource and its
  // native is a framework.
  return app_dir + "/../Resources/modules";
#else
  Q_UNUSED(app_dir)
  return {};
#endif
}

auto BundledHelperPath(const QString &app_dir, const QString &name) -> QString {
  const QDir dir(app_dir);
#if defined(Q_OS_MACOS)
  // Contents/MacOS/GpgFrontend -> Contents/Helpers/<name>
  return dir.filePath(u"../Helpers/"_s + name);
#else
  // bin/, $APPDIR/usr/bin and /app/bin: beside the application.
  return dir.filePath(ExecutableFileName(name));
#endif
}

auto ExecutableFileName(const QString &name) -> QString {
#ifdef Q_OS_WINDOWS
  return name + u".exe"_s;
#else
  return name;
#endif
}

auto GpgconfFallbackPaths() -> QStringList {
#if defined(Q_OS_MACOS)
  return {u"/usr/local/bin/gpgconf"_s, u"/opt/homebrew/bin/gpgconf"_s};
#elif defined(Q_OS_WINDOWS)
  return {u"C:/Program Files (x86)/gnupg/bin/gpgconf.exe"_s};
#else
  return {u"/usr/local/bin/gpgconf"_s, u"/usr/bin/gpgconf"_s};
#endif
}

auto UnixSocketPathCapacity() -> int {
#if defined(Q_OS_WINDOWS)
  return -1;
#else
  return static_cast<int>(sizeof(sockaddr_un::sun_path));
#endif
}

auto HasDBusSessionBus() -> bool {
#ifdef Q_OS_LINUX
  if (!qEnvironmentVariable("DBUS_SESSION_BUS_ADDRESS").isEmpty()) return true;

  // With the variable unset, GLib and libdbus both try this socket.
  const auto runtime_dir = qEnvironmentVariable("XDG_RUNTIME_DIR");
  return !runtime_dir.isEmpty() &&
         QFileInfo::exists(QDir(runtime_dir).filePath("bus"));
#else
  return false;
#endif
}

auto LinuxPinentryCandidates(bool has_session_bus) -> QStringList {
  QStringList candidates = {u"pinentry-qt"_s, u"pinentry-gtk"_s,
                            u"pinentry-gtk2"_s};
  if (has_session_bus) candidates.prepend(u"pinentry-gnome3"_s);
  return candidates;
}

auto PinentrySearchOrder() -> PinentrySearch {
  PinentrySearch search;
#if defined(Q_OS_LINUX)
  search.names = LinuxPinentryCandidates(HasDBusSessionBus());
  search.directories = {u"/bin"_s, u"/usr/bin"_s, u"/usr/local/bin"_s};
#elif defined(Q_OS_MACOS)
  search.names = {u"pinentry-mac"_s, u"pinentry-qt"_s};
  search.directories = {u"/opt/homebrew/bin"_s, u"/usr/local/bin"_s};
#else
  search.names = {u"pinentry-qt"_s};
#endif
#ifdef Q_OS_WINDOWS
  search.must_be_found = false;
#endif
  if (IsFlatpakENV()) search.packaged = u"/app/bin/pinentry-qt"_s;
  return search;
}

auto InstalledSettingsFilePath() -> QString {
#ifdef Q_OS_WINDOWS
  return QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation) +
         "/config.ini";
#else
  return {};
#endif
}

auto BundledGnuPGDir(const QString &app_dir) -> QString {
#ifdef Q_OS_WINDOWS
  return app_dir + "/../gnupg/bin";
#else
  Q_UNUSED(app_dir)
  return {};
#endif
}

auto RequestedLogLevelProperty() -> QString {
#ifdef Q_OS_ANDROID
  std::array<char, PROP_VALUE_MAX> value{};
  if (__system_property_get("debug.gpgfrontend.log_level", value.data()) > 0) {
    return QString::fromLatin1(value.data());
  }
#endif
  return {};
}

}  // namespace GpgFrontend::Platform

#ifndef APPLE_SANDBOX

namespace GpgFrontend::Platform {

auto IsRunningInAppSandbox() -> bool { return false; }

}  // namespace GpgFrontend::Platform

#endif  // APPLE_SANDBOX
