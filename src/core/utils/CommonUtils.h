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

#include "core/model/GFBuffer.h"

namespace GpgFrontend {

/**
 * @brief Format a fingerprint string with spaces every five characters.
 *
 * @param fingerprint raw fingerprint string (hex, no spaces)
 * @return formatted fingerprint with spaces for readability
 */
auto GF_CORE_EXPORT BeautifyFingerprint(QString fingerprint) -> QString;

/**
 * @brief Compare two software version strings.
 *
 * Strips a leading 'v' prefix if present, then compares dot-separated
 * numeric components: each one by the number it starts with ("1-beta" reads
 * 1), and a missing one as 0 ("2.3" equals "2.3.0").
 *
 * @param a first version string
 * @param b second version string
 * @return 1 if a > b, -1 if a < b, 0 if equal
 */
auto GF_CORE_EXPORT GFCompareSoftwareVersion(const QString& a, const QString& b)
    -> int;

/**
 * @brief Duplicate a QString as a heap-allocated C string via SMAMalloc.
 *
 * The caller is responsible for freeing the returned pointer with SMAFree.
 *
 * @param s string to duplicate
 * @return null-terminated C string copy; nullptr for an empty string (callers
 * across the SDK read nullptr as "no value") or when allocation fails
 */
auto GF_CORE_EXPORT GFStrDup(const QString& s) -> char*;

/**
 * @brief Duplicate a GFBuffer as a null-terminated copy in secure memory
 * (SMASecMalloc).
 *
 * The caller is responsible for freeing the returned pointer with SMASecFree.
 * No length travels with it: a reader taking it as a C string stops at the
 * first NUL, so binary content is cut short there.
 *
 * @param s buffer to duplicate
 * @return heap-allocated copy of the buffer contents plus a terminating NUL;
 * nullptr for an empty buffer or when allocation fails
 */
auto GF_CORE_EXPORT GFBufferDup(const GFBuffer& s) -> char*;

/**
 * @brief Convert a C string to a QString.
 *
 * @param s null-terminated C string; may be nullptr (returns empty string)
 * @return resulting QString
 */
auto GF_CORE_EXPORT GFUnStrDup(const char* s) -> QString;

/**
 * @brief Return whether the application is running inside a Flatpak sandbox.
 * @return true if the "container" environment variable is "flatpak"
 */
auto GF_CORE_EXPORT IsFlatpakENV() -> bool;

/**
 * @brief Return whether the application is running as an AppImage.
 * @return true if the APPIMAGE environment variable is set
 */
auto GF_CORE_EXPORT IsAppImageENV() -> bool;

/**
 * @brief The program that starts this installation again: the .AppImage file
 * inside an AppImage, @p argv0 everywhere else.
 *
 * Inside an AppImage argv[0] names the image's temporary mount, which goes
 * away with this process: a successor started from it would find nothing
 * there. The file is also what an update replaces. Falls back to @p argv0
 * when $APPIMAGE names no existing file.
 */
auto GF_CORE_EXPORT RelaunchProgram(const QString& argv0) -> QString;

/**
 * @brief Return whether the application is running inside an app-level sandbox
 * (e.g. macOS sandbox).
 * @return true if a platform-level app sandbox is detected
 */
auto GF_CORE_EXPORT IsRunningInAppSandbox() -> bool;

/**
 * @brief Return whether the application is running inside any sandbox
 * environment.
 *
 * Flatpak, or the platform's app sandbox (the macOS App Store one). An
 * AppImage is not a sandbox and does not count.
 *
 * @return true if any sandbox is detected
 */
auto GF_CORE_EXPORT IsRunningInSandBox() -> bool;

/**
 * @brief Parse a hex-encoded version tuple string into a comparable integer.
 *
 * @param s hex-encoded version string
 * @return integer representation of the version tuple
 */
auto GF_CORE_EXPORT ParseHexEncodedVersionTuple(const QString& s) -> int;

/**
 * @brief Return whether the given string looks like a valid email address.
 *
 * @param s string to test
 * @return true if the string matches a basic email address pattern
 */
auto GF_CORE_EXPORT IsEmailAddress(const QString& s) -> bool;

/**
 * @brief Return whether armored OpenPGP data carries text a signature over it
 * does not cover.
 *
 * gpg skips whatever comes before or after the armor it verifies, so a
 * verdict on such input says nothing about that text, while the editor shows
 * it right next to the verdict. True when there is anything but whitespace
 * outside a single signed or message block, or more than one block. Data with
 * no armor at all is not judged here and gives false.
 *
 * @param data what is about to be verified
 */
auto GF_CORE_EXPORT HasTextOutsideSignedArmor(const QByteArray& data) -> bool;

/**
 * @brief HasTextOutsideSignedArmor() for a file, read a line at a time.
 *
 * @param path the file about to be verified; false when it cannot be read,
 *        which the verification itself then reports
 */
auto GF_CORE_EXPORT HasTextOutsideSignedArmorInFile(const QString& path)
    -> bool;

/**
 * @brief Return whether version string @p a is strictly greater than @p b.
 *
 * @param a first version string
 * @param b second version string
 * @return true if a > b, false if a <= b or @p a is empty
 */
auto GF_CORE_EXPORT GFSoftwareVersionGreaterThan(const QString& a,
                                                 const QString& b) -> bool;

/**
 * @brief Runtime value that pins CurrentDateTime(), in seconds since the
 * epoch. Only the screenshot mode publishes it, so its renders do not depend
 * on when they were made.
 */
constexpr auto kFixedClockRTKey = "env.state.screenshot_clock";

/**
 * @brief The current date and time for anything shown to the user.
 *
 * Exactly QDateTime::currentDateTime() unless kFixedClockRTKey is set in the
 * "core" namespace.
 *
 * @return the local date and time
 */
auto GF_CORE_EXPORT CurrentDateTime() -> QDateTime;

/**
 * @brief An expiry time stored as seconds since the epoch, as the key models
 * hand it out.
 *
 * OpenPGP and the engines store "never expires" as 0. Read as a date that is
 * 1970, which every caller then had to tell apart again; it is an invalid
 * QDateTime instead.
 *
 * @param secs seconds since the epoch; 0 or less for never
 * @return the time, or an invalid QDateTime for never
 */
auto GF_CORE_EXPORT ExpiryFromSecs(qint64 secs) -> QDateTime;

/**
 * @brief Ensure that the Sodium library is initialised; the one place the
 * core calls sodium_init() for its own use.
 *
 * Thread-safe; the first call decides, later calls only report it.
 *
 * @return true if Sodium is initialised (now or before), false if
 * initialisation failed
 */
auto GF_CORE_EXPORT EnsureSodiumInit() -> bool;

/**
 * @brief Get the secure level of the application from the "GFSecureLevel"
 * property of the QApplication instance.
 *
 * @return int secure level, or 0 if the property is not set or qApp is null
 */
auto GF_CORE_EXPORT SecureLevelFromApp() -> int;

/**
 * @brief Resolve a startup setting across its three layers.
 *
 * Precedence is the pinned deployment override, then the user's stored value,
 * built-in default. An invalid QVariant means "this layer has no value", which
 * is exactly what QSettings::value() returns for a missing key — so a layer
 * that is merely absent falls through instead of overriding with an empty
 * value.
 *
 * @param env_value pinned deployment value, or an invalid QVariant if unset
 * @param user_value value from the user settings, or invalid if unset
 * @param fallback built-in default, used when neither layer has a value
 * @return the winning value
 */
auto GF_CORE_EXPORT ResolveLayeredValue(const QVariant& env_value,
                                        const QVariant& user_value,
                                        const QVariant& fallback) -> QVariant;

/**
 * @brief The directory holding the application binary, AppImage-aware.
 *
 * For an AppImage this is the directory the .AppImage file sits in, not the
 * read-only mount the binary actually runs from.
 *
 * @return absolute path
 */
auto GF_CORE_EXPORT ResolveApplicationDirPath() -> QString;

/**
 * @brief The data root a portable build uses.
 *
 * The deployment root, so that everything the build owns -- profiles/ included
 * -- lives beside the application rather than in the OS user-data location.
 * For a bin/ layout (Windows, a Linux install tree) that is the directory
 * above the binary; for an AppImage, which is a single file with no bin/
 * level, it is the directory the .AppImage sits in.
 *
 * @return absolute path
 */
auto GF_CORE_EXPORT ResolvePortableDataPath() -> QString;

}  // namespace GpgFrontend
