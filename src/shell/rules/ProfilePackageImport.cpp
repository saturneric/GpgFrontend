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

#include "shell/rules/ProfilePackageImport.h"

#include <utility>

#include "core/utils/GpgUtils.h"

namespace GpgFrontend::Shell {

ProfilePackageStaging::ProfilePackageStaging(const QString& profiles_root)
    : path_(MakeProfilePackageScratchDir(profiles_root, "extract")) {}

ProfilePackageStaging::~ProfilePackageStaging() {
  if (!path_.isEmpty()) QDir(path_).removeRecursively();
}

ProfilePackageStaging::ProfilePackageStaging(
    ProfilePackageStaging&& other) noexcept
    : path_(std::exchange(other.path_, {})) {}

auto ProfilePackageStaging::operator=(ProfilePackageStaging&& other) noexcept
    -> ProfilePackageStaging& {
  if (this != &other) {
    if (!path_.isEmpty()) QDir(path_).removeRecursively();
    path_ = std::exchange(other.path_, {});
  }
  return *this;
}

auto ProfilePackageStaging::Path() const -> QString { return path_; }

auto ReadProfilePackageForImport(const QString& package_path,
                                 const QString& staging_dir,
                                 const GFBuffer& passphrase)
    -> ProfilePackageImportRead {
  ProfilePackageImportRead outcome;
  outcome.read = ReadProfilePackage(package_path, staging_dir, passphrase);

  if (outcome.read.status == ProfilePackageReadStatus::kBAD_PASSPHRASE) {
    outcome.stage = ProfilePackageImportStage::kBadPassphrase;
    return outcome;
  }
  if (!outcome.read.Ok()) {
    outcome.stage = ProfilePackageImportStage::kUnreadable;
    return outcome;
  }

  // A package written by a newer build may describe a layout this one cannot
  // read; checked before anything is adopted rather than after.
  const auto& manifest = outcome.read.manifest;
  if (IsProfilePackageTooNew(manifest)) {
    outcome.stage = ProfilePackageImportStage::kTooNew;
    return outcome;
  }

  outcome.stage = ProfilePackageImportStage::kRead;
  outcome.suggested_name = manifest.display_name.isEmpty()
                               ? manifest.profile_id
                               : manifest.display_name;
  return outcome;
}

auto AdoptImportedProfilePackage(const QString& staging_dir,
                                 const QString& profiles_root,
                                 const QString& name,
                                 const ProfilePackageManifest& manifest)
    -> ProfilePackageImported {
  ProfilePackageImported imported;
  const auto adopted =
      AdoptProfilePackage(staging_dir, profiles_root, name, manifest);
  imported.error = adopted.error;
  if (!adopted.error.isEmpty()) return imported;
  imported.id = adopted.id;

  for (const auto& database : manifest.key_databases) {
    if (!database.external) continue;
    // Keys kept outside the profile never travel, so a database naming them
    // arrives pointing at nothing. Only the first is named: the fix is the
    // same for all of them. A manifest entry records no id; the built-in
    // database is never packed as external, so the name alone tells them
    // apart here.
    imported.unavailable_database = KeyDatabaseDisplayName({}, database.name);
    break;
  }
  return imported;
}

}  // namespace GpgFrontend::Shell
