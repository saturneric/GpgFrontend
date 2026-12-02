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

#include <qsettings.h>

#include "core/function/basic/GpgFunctionObject.h"
#include "core/model/GFBuffer.h"
#include "core/typedef/GFTypedef.h"

namespace GpgFrontend {

/**
 * @brief Singleton managing application configuration and directory paths.
 *
 * Provides access to the open profile's QSettings store and resolves all
 * application directory paths (data, logs, config, modules, secure storage)
 * through the profile's accessor (ProfileSession), creating them when absent.
 * Where those live, beside the executable or in the user's data directory, is
 * the profile's decision, not this class's.
 *
 * The application secure key itself belongs to ProfileSecureKeyManager; this
 * class only provisions the directory it lives in.
 */
class GF_CORE_EXPORT GlobalSettingStation
    : public SingletonFunctionObject<GlobalSettingStation> {
 public:
  /**
   * @brief Construct the station, initialise application directories, and
   * detect portable mode.
   *
   * @param channel singleton channel identifier
   */
  explicit GlobalSettingStation(
      int channel = SingletonFunctionObject::GetDefaultChannel()) noexcept;

  /**
   * @brief Destroy the station. It holds no key material: that belongs to
   * ProfileSecureKeyManager.
   */
  ~GlobalSettingStation() noexcept override;

  /**
   * @brief Open and return the application settings store.
   *
   * Whatever store the open profile keeps its settings in
   * (ProfileAccessor::Settings()): its own file, or the platform's native
   * store for a profile that has none.
   *
   * @return QSettings instance of the open profile
   */
  [[nodiscard]] auto GetSettings() const -> QSettings;

  /**
   * @brief Return the path to the application executable directory.
   *
   * @return absolute path to the directory containing the application binary
   */
  [[nodiscard]] auto GetAppDir() const -> QString;

  /**
   * @brief Return the path to the application's writable data directory.
   *
   * @return absolute path to the app-local data directory
   */
  [[nodiscard]] auto GetAppDataPath() const -> QString;

  /**
   * @brief Return the path to the application's log directory.
   *
   * @return absolute path to the log directory
   */
  [[nodiscard]] auto GetAppLogPath() const -> QString;

  /**
   * @brief Return the path to the application's configuration file.
   *
   * @return absolute path to config.ini
   */
  [[nodiscard]] auto GetConfigPath() const -> QString;

  /**
   * @brief Return the path to the application's configuration directory.
   *
   * @return absolute path to the configuration directory
   */
  [[nodiscard]] auto GetConfigDirPath() const -> QString;

  /**
   * @brief Return the path to the modules directory.
   *
   * @return absolute path to the modules directory
   */
  [[nodiscard]] auto GetModulesDir() const -> QString;

  /**
   * @brief Return the path to the encrypted data objects directory.
   *
   * @return absolute path to the data objects directory
   */
  [[nodiscard]] auto GetDataObjectsDir() const -> QString;

  /**
   * @brief Return the total size of all log files as a human-friendly string.
   *
   * @return formatted size string (e.g. "4.2 MB")
   */
  [[nodiscard]] auto GetLogFilesSize() const -> QString;

  /**
   * @brief Return the total size of all data object files as a human-friendly
   * string.
   *
   * @return formatted size string (e.g. "1.1 MB")
   */
  [[nodiscard]] auto GetDataObjectsFilesSize() const -> QString;

  /**
   * @brief Delete all log files from the log directory.
   */
  void ClearAllLogFiles() const;

  /**
   * @brief Delete all files from the data objects directory.
   */
  void ClearAllDataObjects() const;

  /**
   * @brief Return the bundled module directory, resolving the correct path for
   * the current platform and environment.
   *
   * Accounts for AppImage, Flatpak, Windows, macOS bundle, and standard
   * install layouts, falling back to a sibling "modules" directory.
   *
   * @return absolute path to the integrated module directory
   */
  [[nodiscard]] auto GetIntegratedModulePath() const -> QString;

  /**
   * @brief Return whether the application is running in portable mode.
   *
   * In portable mode, data is stored alongside the executable rather than
   * in the OS user-data directory.
   *
   * @return true if portable mode is active, false otherwise
   */
  [[nodiscard]] auto IsProtableMode() const -> bool;

  /**
   * @brief Whether this profile keeps its keys to itself.
   *
   * Portable mode's other half, now available to any profile. It decides
   * whether the default key database comes from the profile or from
   * `gpgconf --list-dirs homedir`, and whether database paths are recorded
   * relative to the profile.
   *
   * It deliberately says nothing about how the gpg binary is found: a
   * self-contained profile still runs a system or bundled gpg.
   *
   * @return true when the profile is self-contained
   */
  [[nodiscard]] auto IsSelfContainedProfile() const -> bool;

  /**
   * @brief Return whether the given OpenPGP engine is registered as supported.
   *
   * @param engine engine to query
   * @return true if the engine is in the supported set, false otherwise
   */
  auto IsEngineSupported(OpenPGPEngine engine) -> bool;

  /**
   * @brief Register an OpenPGP engine as supported.
   *
   * @param engine engine to add to the supported set
   */
  auto AddSupportedEngine(OpenPGPEngine engine) -> void;

  /**
   * @brief Remove an OpenPGP engine from the supported set.
   *
   * @param engine engine to remove
   */
  auto RemoveSupportedEngine(OpenPGPEngine engine) -> void;

  /**
   * @brief Return whether at least one OpenPGP engine is registered as
   * supported.
   *
   * @return true if the supported engine set is non-empty, false otherwise
   */
  auto HasSupportedEngine() -> bool;

  /**
   * @brief Return the string names of all supported OpenPGP engines.
   *
   * @return list of engine name strings
   */
  auto AllSupportedEngines() -> QStringList;

 private:
  class Impl;
  SecureUniquePtr<Impl> p_;
};

/**
 * @brief Return a reference to the GlobalSettingStation singleton instance.
 *
 * @return reference to the singleton
 */
auto GF_CORE_EXPORT GetGSS() -> GlobalSettingStation &;

/**
 * @brief Convenience wrapper that returns the application QSettings via the
 * singleton.
 *
 * @return QSettings configured for the current platform and mode
 */
auto GF_CORE_EXPORT GetSettings() -> QSettings;

}  // namespace GpgFrontend
