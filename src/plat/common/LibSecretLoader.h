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

// What the application's credential store and gfpipe's key store share of
// libsecret beyond its ABI: where to look for it, the entry points taken from
// it, and unlocking the default collection. Plain C++ with no Qt, as
// LibSecretAbi.h is.

#include <functional>
#include <string>
#include <vector>

#include "plat/common/LibSecretAbi.h"

namespace GpgFrontend::SecretAbi {

/**
 * @brief Files to try, in order, when loading libsecret: @p override_path
 * (trimmed), an AppImage's own copy under @p app_dir when that is absolute,
 * then the loader's search path. LibSecretSearchPaths() says why.
 *
 * @return candidates, most specific first; never empty and free of duplicates
 */
auto LibSecretCandidates(const std::string& app_dir,
                         const std::string& override_path)
    -> std::vector<std::string>;

/// What a loaded library answers for a symbol's name: dlsym()'s result or
/// QLibrary::resolve()'s, null when it has none.
using AnySymbol = void (*)();

/// The libsecret and glib entry points both stores use, from one copy.
struct LibSecretApi {
  StoreSyncFn store = nullptr;
  LookupSyncFn lookup = nullptr;
  ClearSyncFn clear = nullptr;
  PasswordFreeFn free_password = nullptr;
  PasswordFreeFn wipe_password = nullptr;
  ErrorFreeFn free_error = nullptr;
  ServiceGetSyncFn service_get = nullptr;
  ReadAliasPathSyncFn read_alias_path = nullptr;
  UnlockPathsSyncFn unlock_paths = nullptr;
  MemFreeFn free_mem = nullptr;
  StrvFreeFn free_strv = nullptr;
  ObjectUnrefFn unref_object = nullptr;

  /// Takes every entry point from what @p resolve finds under its name.
  void Resolve(const std::function<AnySymbol(const char*)>& resolve);

  [[nodiscard]] auto Loaded() const -> bool {
    return store != nullptr && lookup != nullptr && clear != nullptr &&
           free_password != nullptr;
  }

  /**
   * @brief Whether the default collection can be unlocked on demand.
   *
   * Deliberately not folded into Loaded(): a libsecret too old to export these
   * still stores and reads perfectly well, and treating it as unloaded would
   * turn one missing capability into a store that is not there at all.
   */
  [[nodiscard]] auto CanUnlock() const -> bool {
    return service_get != nullptr && read_alias_path != nullptr &&
           unlock_paths != nullptr && free_mem != nullptr &&
           free_strv != nullptr && unref_object != nullptr;
  }

  /**
   * @brief Consume a GError, returning its message.
   *
   * Cleared as well as freed, because glib refuses to report into a location
   * that is not null and a caller making more than one call in a row would
   * otherwise hand the next one a dangling pointer. g_error_free comes from
   * glib, which libsecret pulls in; should it be missing, leaking one struct
   * beats freeing it wrongly.
   *
   * @param error error to consume, reset to null; may already be null
   * @return the message, or empty when there was no error or no message
   */
  [[nodiscard]] auto TakeError(GFGError*& error) const -> std::string;

  /// Release a string libsecret allocated, wiping it when possible.
  void Release(char* password) const;
};

enum class UnlockOutcome { kUnlocked, kLocked, kUnreachable };

/**
 * @brief Unlocks the default collection, asking the user if it is locked.
 *
 * A collection not opened since boot hides its items from a lookup, which
 * then finds nothing and says nothing; unlocking it by its alias does not
 * depend on what the daemon lists while it is locked. A no-op, asking nobody,
 * when it is open already. Needs CanUnlock().
 *
 * @param reason set to why it is not unlocked; empty when it is
 */
auto UnlockDefaultCollection(const LibSecretApi& lib, std::string& reason)
    -> UnlockOutcome;

}  // namespace GpgFrontend::SecretAbi
