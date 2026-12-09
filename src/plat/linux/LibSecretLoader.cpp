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

#include "plat/common/LibSecretLoader.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <filesystem>
#include <type_traits>

namespace GpgFrontend::SecretAbi {

namespace {

auto Trimmed(const std::string& text) -> std::string {
  const auto space = [](unsigned char c) { return std::isspace(c) != 0; };
  const auto begin = std::find_if_not(text.begin(), text.end(), space);
  const auto end = std::find_if_not(text.rbegin(), text.rend(), space).base();
  return begin < end ? std::string(begin, end) : std::string();
}

}  // namespace

auto LibSecretCandidates(const std::string& app_dir,
                         const std::string& override_path)
    -> std::vector<std::string> {
  std::vector<std::string> candidates;
  const auto add = [&candidates](const std::string& path) {
    if (path.empty()) return;
    if (std::find(candidates.begin(), candidates.end(), path) !=
        candidates.end()) {
      return;
    }
    candidates.push_back(path);
  };

  // The escape hatch: the only way to try a fix on someone else's machine
  // without building them a new bundle first.
  add(Trimmed(override_path));

  // Keyed on $APPDIR rather than $APPIMAGE on purpose: $APPIMAGE is unset once
  // the image has been unpacked with --appimage-extract and started through
  // AppRun, which is exactly how this gets debugged. Only an absolute one: a
  // relative one would name whatever directory the process sits in.
  if (!app_dir.empty() && app_dir.front() == '/') {
    add(std::filesystem::path(app_dir + "/usr/lib/" + kLibSecretSoname)
            .lexically_normal()
            .string());
  }

  // Every ordinary install, and the fallback when a bundled copy is the one at
  // fault. Left to the loader rather than spelled out as /usr/lib/<triplet>:
  // ld.so.cache already covers those.
  add(kLibSecretSoname);

  return candidates;
}

void LibSecretApi::Resolve(
    const std::function<AnySymbol(const char*)>& resolve) {
  const auto take = [&resolve](auto& slot, const char* name) {
    slot = reinterpret_cast<std::remove_reference_t<decltype(slot)>>(
        resolve(name));
  };
  take(store, "secret_password_store_sync");
  take(lookup, "secret_password_lookup_sync");
  take(clear, "secret_password_clear_sync");
  take(free_password, "secret_password_free");
  take(wipe_password, "secret_password_wipe");
  take(free_error, "g_error_free");
  take(service_get, "secret_service_get_sync");
  take(read_alias_path, "secret_service_read_alias_dbus_path_sync");
  take(unlock_paths, "secret_service_unlock_dbus_paths_sync");
  take(free_mem, "g_free");
  take(free_strv, "g_strfreev");
  take(unref_object, "g_object_unref");
}

auto LibSecretApi::TakeError(GFGError*& error) const -> std::string {
  if (error == nullptr) return {};
  std::string message = error->message != nullptr ? error->message : "";
  if (free_error != nullptr) free_error(error);
  error = nullptr;
  return message;
}

void LibSecretApi::Release(char* password) const {
  if (password == nullptr) return;
  if (wipe_password != nullptr) {
    wipe_password(password);
    return;
  }
  free_password(password);
}

auto UnlockDefaultCollection(const LibSecretApi& lib, std::string& reason)
    -> UnlockOutcome {
  GFGError* error = nullptr;

  // The reference is ours to drop, and dropping it disconnects nothing:
  // libsecret hands back a new reference on every call, cached or freshly
  // built, and keeps its own for as long as the service name is on the bus.
  void* service = lib.service_get(kSecretServiceNone, nullptr, &error);
  reason = lib.TakeError(error);
  if (service == nullptr) return UnlockOutcome::kUnreachable;

  auto outcome = UnlockOutcome::kLocked;
  char* path =
      lib.read_alias_path(service, kDefaultCollectionAlias, nullptr, &error);
  reason = lib.TakeError(error);

  // NULL is the real case: the D-Bus type is an object path, which cannot be
  // empty, and libsecret turns the "/" that means "no such alias" into NULL
  // before returning. The empty check only keeps a hostile service from
  // reaching the unlock call with nothing to unlock.
  if (path == nullptr || *path == '\0') {
    // libsecret reports this as a bare NULL, and an empty reason is what
    // leaves whoever reads it guessing.
    if (reason.empty()) {
      reason = "the secret service reports no default collection";
    }
  } else {
    // Zero-terminated, as the paths argument is read until NULL.
    std::array<const char*, 2> paths = {path, nullptr};

    char** unlocked_paths = nullptr;
    const int count = lib.unlock_paths(service, paths.data(), nullptr,
                                       &unlocked_paths, &error);
    reason = lib.TakeError(error);

    if (count > 0) {
      outcome = UnlockOutcome::kUnlocked;
      reason.clear();
    } else if (reason.empty()) {
      reason =
          "the default keyring is still locked; the unlock prompt was "
          "dismissed or no prompter is available";
    }

    if (unlocked_paths != nullptr) lib.free_strv(unlocked_paths);
  }

  if (path != nullptr) lib.free_mem(path);
  lib.unref_object(service);
  return outcome;
}

}  // namespace GpgFrontend::SecretAbi
