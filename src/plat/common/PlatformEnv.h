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

#pragma once

/// Questions about the environment this process runs in that only the
/// operating system can answer. Built into gf_core.

namespace GpgFrontend {
enum class AppKeyProtection : std::uint8_t;
}  // namespace GpgFrontend

namespace GpgFrontend::Platform {

/**
 * @brief Whether this process carries the macOS App Sandbox entitlement.
 *
 * Asked only in a sandbox-enabled macOS build; every other build answers
 * false without asking.
 */
auto GF_CORE_EXPORT IsRunningInAppSandbox() -> bool;

/**
 * @brief How the application key is protected when nothing says otherwise.
 *
 * None on the desktop, where the credential store is an opt-in the user makes
 * in the settings. The device keystore on Android, which has no such setting:
 * every device has a hardware-backed keystore, and a key file left in plain
 * text there protects nothing the keystore would not.
 *
 * Also decides whether a protection that could not be applied is written back
 * as "none": where the default is a protection, there is no setting to turn it
 * on again, so it is retried on the next start instead.
 */
auto GF_CORE_EXPORT DefaultAppKeyProtection() -> AppKeyProtection;

/**
 * @brief The directory the running .AppImage file sits in.
 *
 * The application directory of an AppImage is inside its read-only mount,
 * which vanishes when the process exits; this is the folder the user put the
 * image in. Empty when this is not an AppImage run, on a platform that has
 * none, and when $APPIMAGE does not resolve to an absolute directory.
 */
auto GF_CORE_EXPORT AppImageDirPath() -> QString;

/**
 * @brief The module namespace root that this platform's own package layout
 * puts around the application directory @p app_dir.
 *
 * An AppImage (mounted or extracted) or Flatpak on Linux, the flat portable
 * and installer payload on Windows, the bundle's Resources on macOS.
 *
 * @return the root, or empty when no package layout applies and the install
 * and relocatable layouts decide
 */
auto GF_CORE_EXPORT PackagedModuleRoot(const QString &app_dir) -> QString;

/**
 * @brief Where a helper program shipped with the application is: beside the
 * executable in @p app_dir, as name.exe on Windows, and under
 * Contents/Helpers in a macOS bundle.
 *
 * Only the path: whether something is there is the caller's to ask.
 */
auto GF_CORE_EXPORT BundledHelperPath(const QString &app_dir,
                                      const QString &name) -> QString;

/// The file name of the executable called @p name here: "gpgconf.exe" on
/// Windows for "gpgconf", the name itself elsewhere.
auto GF_CORE_EXPORT ExecutableFileName(const QString &name) -> QString;

/// Where a GnuPG installation that is not on PATH usually has its gpgconf,
/// the likeliest first. Not checked for existence.
auto GF_CORE_EXPORT GpgconfFallbackPaths() -> QStringList;

/**
 * @brief How many bytes a unix socket's path may take here, its NUL included
 * (the size of sockaddr_un::sun_path).
 *
 * -1 where sockets are not addressed through sun_path at all, as Windows
 * GnuPG's are not: there is no length to budget against.
 */
auto GF_CORE_EXPORT UnixSocketPathCapacity() -> int;

/**
 * @brief Whether a D-Bus session bus can be reached.
 *
 * $DBUS_SESSION_BUS_ADDRESS, or the $XDG_RUNTIME_DIR/bus socket GLib and
 * libdbus try without it. Always false off Linux, where pinentry does not use
 * one.
 */
auto GF_CORE_EXPORT HasDBusSessionBus() -> bool;

/**
 * @brief The Linux pinentry programs worth trying, the preferred first.
 *
 * pinentry-gnome3 only with a session bus: it asks the gcr prompter over it,
 * and without one it falls back to curses on a terminal no GUI user sees.
 */
auto GF_CORE_EXPORT LinuxPinentryCandidates(bool has_session_bus)
    -> QStringList;

/// Which pinentry programs to look for here, preferred first, and the
/// directories to search when PATH has none of them.
struct PinentrySearch {
  QStringList names;
  QStringList directories;
  /// The pinentry a package ships at a fixed path, taken as it is without a
  /// search (/app/bin/pinentry-qt in a Flatpak); empty when the search
  /// decides.
  QString packaged;
  /// Whether finding none is worth warning the user about. Not on Windows,
  /// where a GnuPG installation brings its own pinentry.
  bool must_be_found = true;
};

/// The pinentry search for this platform; see PinentrySearch.
auto GF_CORE_EXPORT PinentrySearchOrder() -> PinentrySearch;

/**
 * @brief The settings file of the installed root profile.
 *
 * config.ini in the application's configuration folder on Windows. Empty
 * elsewhere, which means Qt's native store: every existing installation's
 * settings are already there.
 */
auto GF_CORE_EXPORT InstalledSettingsFilePath() -> QString;

/**
 * @brief The bin directory of the GnuPG the Windows package ships beside the
 * application in @p app_dir, which gpgme starts its helpers from.
 *
 * Only the path: whether anything is there is the caller's to ask. Empty
 * where no package ships one.
 */
auto GF_CORE_EXPORT BundledGnuPGDir(const QString &app_dir) -> QString;

/**
 * @brief The log level asked for from outside a process that has neither a
 * command line nor an environment of its own.
 *
 * On Android, the debug.gpgfrontend.log_level system property, which adb can
 * set on any device (`adb shell setprop debug.gpgfrontend.log_level debug`).
 * Empty elsewhere, and when nothing was set.
 */
auto GF_CORE_EXPORT RequestedLogLevelProperty() -> QString;

}  // namespace GpgFrontend::Platform
