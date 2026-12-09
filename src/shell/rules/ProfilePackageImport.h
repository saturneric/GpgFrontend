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

#include "GFShellExport.h"
#include "core/profile/ProfilePackage.h"

namespace GpgFrontend::Shell {

/**
 * @brief The folder a profile package is unpacked into while it is
 * imported, removed with this object whatever happened: the tree holds the
 * profile's application key unprotected.
 *
 * Only named here: ReadProfilePackageForImport() makes it. Move-only, so
 * exactly one holder removes it.
 */
class GF_SHELL_EXPORT ProfilePackageStaging {
 public:
  /**
   * @brief Name a fresh folder under @p profiles_root
   * (MakeProfilePackageScratchDir()).
   */
  explicit ProfilePackageStaging(const QString& profiles_root);
  ~ProfilePackageStaging();

  ProfilePackageStaging(ProfilePackageStaging&& other) noexcept;
  auto operator=(ProfilePackageStaging&& other) noexcept
      -> ProfilePackageStaging&;
  ProfilePackageStaging(const ProfilePackageStaging&) = delete;
  auto operator=(const ProfilePackageStaging&)
      -> ProfilePackageStaging& = delete;

  /// The folder; empty when none could be named.
  [[nodiscard]] auto Path() const -> QString;

 private:
  QString path_;
};

/**
 * @brief How far reading a profile package for import got.
 */
enum class ProfilePackageImportStage {
  kRead,           ///< unpacked: to be named and adopted
  kBadPassphrase,  ///< the passphrase does not open it; another may
  kUnreadable,     ///< ProfilePackageReadResult::status and detail say why
  kTooNew,         ///< written by a build whose layout this one cannot read
};

/**
 * @brief A profile package read for import.
 */
struct ProfilePackageImportRead {
  ProfilePackageImportStage stage = ProfilePackageImportStage::kUnreadable;
  ProfilePackageReadResult read;
  /// What the package calls the profile, its old id when it has no name:
  /// the name offered for it here.
  QString suggested_name;
};

/**
 * @brief Unpack a profile package into @p staging_dir and say whether it can
 * be adopted here: a package from a newer build is refused before anything
 * is adopted, not after.
 *
 * Blocking, and not on the I/O task runner (ReadProfilePackage()).
 *
 * @param package_path the package
 * @param staging_dir ProfilePackageStaging::Path()
 * @param passphrase its passphrase; ignored for an unprotected package
 */
auto GF_SHELL_EXPORT ReadProfilePackageForImport(const QString& package_path,
                                                 const QString& staging_dir,
                                                 const GFBuffer& passphrase)
    -> ProfilePackageImportRead;

/**
 * @brief A profile package adopted as a new profile, or why it was not.
 */
struct ProfilePackageImported {
  QString id;     ///< the new profile's; empty on failure
  QString error;  ///< translated; empty on success
  /// The first key database that pointed at keys kept outside the profile,
  /// by its display name: those keys do not travel, so it arrives pointing
  /// at nothing. Empty when there is none.
  QString unavailable_database;
};

/**
 * @brief Adopt a package read by ReadProfilePackageForImport() as a new
 * profile called @p name (AdoptProfilePackage()).
 *
 * @param staging_dir where it was read into
 * @param profiles_root where profiles live
 * @param name what the new profile is called
 * @param manifest ProfilePackageImportRead::read's manifest
 */
auto GF_SHELL_EXPORT AdoptImportedProfilePackage(
    const QString& staging_dir, const QString& profiles_root,
    const QString& name, const ProfilePackageManifest& manifest)
    -> ProfilePackageImported;

}  // namespace GpgFrontend::Shell
