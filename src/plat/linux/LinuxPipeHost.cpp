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

// gfpipe's key store and system prompt on Linux and FreeBSD: the Secret
// Service through libsecret, and GNOME's system prompter through gcr. Both
// libraries are opened at runtime, so gfpipe still starts where neither is
// installed; it then asks with pinentry or on the terminal.

#if defined(__linux__) || defined(__FreeBSD__)

#include <dlfcn.h>

#include <array>
#include <cstdlib>
#include <string>
#include <vector>

#include "plat/common/LibSecretAbi.h"
#include "plat/common/PipeHost.h"

namespace GpgFrontend {

namespace {

using Rust::GfrPipeAsk;
using Rust::GfrPipeStore;
using SecretAbi::GFGError;
using SecretAbi::kSchema;

/// The functions of a library opened at runtime, and why it could not be.
template <typename Fn>
auto Symbol(void* handle, const char* name) -> Fn {
  return reinterpret_cast<Fn>(dlsym(handle, name));
}

/// Takes a GError's message and frees it.
auto TakeError(GFGError*& error, SecretAbi::ErrorFreeFn free_error)
    -> std::string {
  if (error == nullptr) return {};
  std::string message = error->message != nullptr ? error->message : "";
  if (free_error != nullptr) free_error(error);
  error = nullptr;
  return message;
}

auto Getenv(const char* name) -> std::string {
  const char* value = std::getenv(name);
  return value != nullptr ? value : "";
}

// ------------------------------------------------------------- libsecret

struct LibSecret {
  SecretAbi::StoreSyncFn store = nullptr;
  SecretAbi::LookupSyncFn lookup = nullptr;
  SecretAbi::ClearSyncFn clear = nullptr;
  SecretAbi::PasswordFreeFn free_password = nullptr;
  SecretAbi::PasswordFreeFn wipe_password = nullptr;
  SecretAbi::ErrorFreeFn free_error = nullptr;
  SecretAbi::ServiceGetSyncFn service_get = nullptr;
  SecretAbi::ReadAliasPathSyncFn read_alias_path = nullptr;
  SecretAbi::UnlockPathsSyncFn unlock_paths = nullptr;
  SecretAbi::MemFreeFn free_mem = nullptr;
  SecretAbi::StrvFreeFn free_strv = nullptr;
  SecretAbi::ObjectUnrefFn unref_object = nullptr;
  std::string error;

  [[nodiscard]] auto Loaded() const -> bool {
    return store != nullptr && lookup != nullptr && clear != nullptr &&
           free_password != nullptr;
  }

  [[nodiscard]] auto CanUnlock() const -> bool {
    return service_get != nullptr && read_alias_path != nullptr &&
           unlock_paths != nullptr && free_mem != nullptr &&
           free_strv != nullptr && unref_object != nullptr;
  }

  void Release(char* password) const {
    if (password == nullptr) return;
    if (wipe_password != nullptr) {
      wipe_password(password);
    } else {
      free_password(password);
    }
  }
};

/// The candidates in the application's order: the override, an AppImage's
/// own copy, then the system's.
auto LoadLibSecret() -> LibSecret {
  std::vector<std::string> candidates;
  const auto add = [&candidates](const std::string& path) {
    if (path.empty()) return;
    for (const auto& c : candidates) {
      if (c == path) return;
    }
    candidates.push_back(path);
  };
  add(Getenv(SecretAbi::kLibSecretPathEnv));
  const auto app_dir = Getenv("APPDIR");
  if (!app_dir.empty() && app_dir.front() == '/') {
    add(app_dir + "/usr/lib/" + SecretAbi::kLibSecretSoname);
  }
  add(SecretAbi::kLibSecretSoname);

  std::string failures;
  for (const auto& candidate : candidates) {
    // RTLD_NOW: a libsecret that cannot resolve its own glib fails here, not
    // in the middle of a lookup.
    void* handle = dlopen(candidate.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (handle == nullptr) {
      const char* why = dlerror();
      failures += (failures.empty() ? "" : "; ") + candidate + " (" +
                  (why != nullptr ? why : "cannot be opened") + ")";
      continue;
    }
    LibSecret lib;
    lib.store =
        Symbol<SecretAbi::StoreSyncFn>(handle, "secret_password_store_sync");
    lib.lookup =
        Symbol<SecretAbi::LookupSyncFn>(handle, "secret_password_lookup_sync");
    lib.clear =
        Symbol<SecretAbi::ClearSyncFn>(handle, "secret_password_clear_sync");
    lib.free_password =
        Symbol<SecretAbi::PasswordFreeFn>(handle, "secret_password_free");
    lib.wipe_password =
        Symbol<SecretAbi::PasswordFreeFn>(handle, "secret_password_wipe");
    lib.free_error = Symbol<SecretAbi::ErrorFreeFn>(handle, "g_error_free");
    lib.service_get =
        Symbol<SecretAbi::ServiceGetSyncFn>(handle, "secret_service_get_sync");
    lib.read_alias_path = Symbol<SecretAbi::ReadAliasPathSyncFn>(
        handle, "secret_service_read_alias_dbus_path_sync");
    lib.unlock_paths = Symbol<SecretAbi::UnlockPathsSyncFn>(
        handle, "secret_service_unlock_dbus_paths_sync");
    lib.free_mem = Symbol<SecretAbi::MemFreeFn>(handle, "g_free");
    lib.free_strv = Symbol<SecretAbi::StrvFreeFn>(handle, "g_strfreev");
    lib.unref_object =
        Symbol<SecretAbi::ObjectUnrefFn>(handle, "g_object_unref");
    if (lib.Loaded()) return lib;  // the handle stays open for the run
    failures += (failures.empty() ? "" : "; ") + candidate +
                " (its symbols could not be resolved)";
    dlclose(handle);
  }
  LibSecret failed;
  failed.error = std::string(SecretAbi::kLibSecretSoname) +
                 " could not be loaded; tried: " + failures;
  return failed;
}

auto Lib() -> const LibSecret& {
  static const LibSecret kLib = LoadLibSecret();
  return kLib;
}

enum class Unlocked { kYes, kLocked, kUnreachable };

/// Unlocks the default collection, asking the user if it is locked. A
/// collection not opened since boot hides its items from a lookup, which
/// then finds nothing and says nothing; unlocking it by name does not
/// depend on what the daemon lists while it is locked.
auto UnlockDefaultCollection(const LibSecret& lib, std::string& reason)
    -> Unlocked {
  GFGError* error = nullptr;
  void* service =
      lib.service_get(SecretAbi::kSecretServiceNone, nullptr, &error);
  reason = TakeError(error, lib.free_error);
  if (service == nullptr) return Unlocked::kUnreachable;

  auto result = Unlocked::kLocked;
  char* path = lib.read_alias_path(service, SecretAbi::kDefaultCollectionAlias,
                                   nullptr, &error);
  reason = TakeError(error, lib.free_error);
  if (path == nullptr || *path == '\0') {
    if (reason.empty()) reason = "the secret service has no default keyring";
  } else {
    std::array<const char*, 2> paths = {path, nullptr};
    char** unlocked = nullptr;
    const int count =
        lib.unlock_paths(service, paths.data(), nullptr, &unlocked, &error);
    reason = TakeError(error, lib.free_error);
    if (count > 0) {
      result = Unlocked::kYes;
    } else if (reason.empty()) {
      reason =
          "the default keyring is still locked; the unlock prompt was "
          "dismissed or no prompter is available";
    }
    if (unlocked != nullptr) lib.free_strv(unlocked);
  }
  if (path != nullptr) lib.free_mem(path);
  lib.unref_object(service);
  return result;
}

// libsecret stores text; a passphrase may hold any bytes, so it travels
// base64, as the application's own entries do.
constexpr std::string_view kBase64 =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

auto ToBase64(const uint8_t* data, std::size_t len) -> std::string {
  std::string out;
  out.reserve((len + 2) / 3 * 4);
  for (std::size_t i = 0; i < len; i += 3) {
    uint32_t n = static_cast<uint32_t>(data[i]) << 16;
    if (i + 1 < len) n |= static_cast<uint32_t>(data[i + 1]) << 8;
    if (i + 2 < len) n |= data[i + 2];
    out.push_back(kBase64[(n >> 18) & 63]);
    out.push_back(kBase64[(n >> 12) & 63]);
    out.push_back(i + 1 < len ? kBase64[(n >> 6) & 63] : '=');
    out.push_back(i + 2 < len ? kBase64[n & 63] : '=');
  }
  return out;
}

auto FromBase64(std::string_view text, std::string& out) -> bool {
  uint32_t bits = 0;
  int count = 0;
  for (const char c : text) {
    if (c == '=') break;
    const auto at = kBase64.find(c);
    if (at == std::string_view::npos) return false;
    bits = (bits << 6) | static_cast<uint32_t>(at);
    count += 6;
    if (count >= 8) {
      count -= 8;
      out.push_back(static_cast<char>((bits >> count) & 0xFF));
    }
  }
  PipeWipe(&bits, sizeof(bits));
  return true;
}

auto StoreRead(void* /*user_data*/, const char* account, uint8_t* out,
               std::size_t cap, std::size_t* out_len, char* reason,
               std::size_t reason_cap) -> GfrPipeStore {
  const auto& lib = Lib();
  if (!lib.Loaded()) {
    PipeCopyText(reason, reason_cap, lib.error);
    return GfrPipeStore::Unavailable;
  }
  const auto lookup = [&](GFGError** error) {
    return lib.lookup(&kSchema, nullptr, error, "service", kPipeStoreService,
                      "account", account, nullptr);
  };

  GFGError* error = nullptr;
  char* raw = lookup(&error);
  auto why = TakeError(error, lib.free_error);
  if (raw == nullptr && why.empty() && lib.CanUnlock()) {
    // Nothing found and nothing said: the keyring may be one a lookup
    // cannot see into yet.
    switch (UnlockDefaultCollection(lib, why)) {
      case Unlocked::kYes:
        raw = lookup(&error);
        why = TakeError(error, lib.free_error);
        break;
      case Unlocked::kLocked:
        PipeCopyText(reason, reason_cap, why);
        return GfrPipeStore::Locked;
      case Unlocked::kUnreachable:
        PipeCopyText(reason, reason_cap, why);
        return GfrPipeStore::Unavailable;
    }
  }
  if (raw == nullptr) {
    if (why.empty()) return GfrPipeStore::Absent;
    PipeCopyText(reason, reason_cap, why);
    return GfrPipeStore::Unavailable;
  }

  std::string decoded;
  const bool valid = FromBase64(raw, decoded);
  lib.Release(raw);
  const bool fits = valid && PipeCopySecret(out, cap, out_len, decoded.data(),
                                            decoded.size());
  PipeWipe(decoded.data(), decoded.size());
  if (fits) return GfrPipeStore::Ok;
  PipeCopyText(reason, reason_cap, "the saved entry cannot be read");
  return GfrPipeStore::Unavailable;
}

auto StoreWrite(void* /*user_data*/, const char* account, const char* label,
                const uint8_t* secret, std::size_t secret_len, char* reason,
                std::size_t reason_cap) -> GfrPipeStore {
  const auto& lib = Lib();
  if (!lib.Loaded()) {
    PipeCopyText(reason, reason_cap, lib.error);
    return GfrPipeStore::Unavailable;
  }
  auto encoded = ToBase64(secret, secret_len);
  GFGError* error = nullptr;
  // A null collection is the default one; a locked one is unlocked first.
  const int ok =
      lib.store(&kSchema, nullptr, label, encoded.c_str(), nullptr, &error,
                "service", kPipeStoreService, "account", account, nullptr);
  const auto why = TakeError(error, lib.free_error);
  PipeWipe(encoded.data(), encoded.size());
  if (ok != 0) return GfrPipeStore::Ok;
  PipeCopyText(reason, reason_cap,
               why.empty() ? "the key store did not take it" : why);
  return GfrPipeStore::Unavailable;
}

auto StoreRemove(void* /*user_data*/, const char* account, char* reason,
                 std::size_t reason_cap) -> GfrPipeStore {
  const auto& lib = Lib();
  if (!lib.Loaded()) {
    PipeCopyText(reason, reason_cap, lib.error);
    return GfrPipeStore::Unavailable;
  }
  GFGError* error = nullptr;
  const int removed = lib.clear(&kSchema, nullptr, &error, "service",
                                kPipeStoreService, "account", account, nullptr);
  const auto why = TakeError(error, lib.free_error);
  if (!why.empty()) {
    PipeCopyText(reason, reason_cap, why);
    return GfrPipeStore::Unavailable;
  }
  return removed != 0 ? GfrPipeStore::Ok : GfrPipeStore::Absent;
}

// ------------------------------------------------- GNOME's system prompt

/// gcr's system prompt (gcr 4, else gcr 3): the dialog gnome-keyring and
/// pinentry-gnome3 ask with. GcrPrompt and GCancellable stay void*.
struct Gcr {
  using OpenFn = void* (*)(int timeout_seconds, void* cancellable,
                           GFGError** error);
  using SetTextFn = void (*)(void* prompt, const char* text);
  using PasswordRunFn = const char* (*)(void* prompt, void* cancellable,
                                        GFGError** error);
  using ChoiceChosenFn = int (*)(void* prompt);
  using CloseFn = int (*)(void* prompt, void* cancellable, GFGError** error);

  OpenFn open = nullptr;
  SetTextFn set_title = nullptr;
  SetTextFn set_message = nullptr;
  SetTextFn set_description = nullptr;
  SetTextFn set_warning = nullptr;
  SetTextFn set_choice_label = nullptr;
  SetTextFn set_continue_label = nullptr;
  PasswordRunFn password_run = nullptr;
  ChoiceChosenFn choice_chosen = nullptr;
  CloseFn close = nullptr;
  SecretAbi::ObjectUnrefFn unref = nullptr;
  SecretAbi::ErrorFreeFn free_error = nullptr;

  [[nodiscard]] auto Loaded() const -> bool {
    return open != nullptr && set_title != nullptr && set_message != nullptr &&
           set_description != nullptr && set_warning != nullptr &&
           set_choice_label != nullptr && set_continue_label != nullptr &&
           password_run != nullptr && choice_chosen != nullptr &&
           close != nullptr && unref != nullptr;
  }
};

auto LoadGcr() -> Gcr {
  for (const char* name : {"libgcr-4.so.4", "libgcr-base-3.so.1"}) {
    void* handle = dlopen(name, RTLD_NOW | RTLD_LOCAL);
    if (handle == nullptr) continue;
    Gcr gcr;
    gcr.open = Symbol<Gcr::OpenFn>(handle, "gcr_system_prompt_open");
    gcr.set_title = Symbol<Gcr::SetTextFn>(handle, "gcr_prompt_set_title");
    gcr.set_message = Symbol<Gcr::SetTextFn>(handle, "gcr_prompt_set_message");
    gcr.set_description =
        Symbol<Gcr::SetTextFn>(handle, "gcr_prompt_set_description");
    gcr.set_warning = Symbol<Gcr::SetTextFn>(handle, "gcr_prompt_set_warning");
    gcr.set_choice_label =
        Symbol<Gcr::SetTextFn>(handle, "gcr_prompt_set_choice_label");
    gcr.set_continue_label =
        Symbol<Gcr::SetTextFn>(handle, "gcr_prompt_set_continue_label");
    gcr.password_run =
        Symbol<Gcr::PasswordRunFn>(handle, "gcr_prompt_password_run");
    gcr.choice_chosen =
        Symbol<Gcr::ChoiceChosenFn>(handle, "gcr_prompt_get_choice_chosen");
    gcr.close = Symbol<Gcr::CloseFn>(handle, "gcr_system_prompt_close");
    gcr.unref = Symbol<SecretAbi::ObjectUnrefFn>(handle, "g_object_unref");
    gcr.free_error = Symbol<SecretAbi::ErrorFreeFn>(handle, "g_error_free");
    if (gcr.Loaded()) return gcr;
    dlclose(handle);
  }
  return {};
}

/// How long to wait for the prompter, which shows one prompt at a time.
constexpr int kPromptWaitSeconds = 30;

auto AskGui(void* /*user_data*/, const char* title, const char* description,
            const char* /*name*/, const char* error_text,
            const char* save_label, uint8_t* out, std::size_t cap,
            std::size_t* out_len, int32_t* save) -> GfrPipeAsk {
  static const Gcr kGcr = LoadGcr();
  if (!kGcr.Loaded()) return GfrPipeAsk::Unavailable;

  GFGError* error = nullptr;
  void* prompt = kGcr.open(kPromptWaitSeconds, nullptr, &error);
  TakeError(error, kGcr.free_error);
  if (prompt == nullptr) return GfrPipeAsk::Unavailable;

  // The first line is the heading, the rest the details.
  const std::string_view text = description != nullptr ? description : "";
  const auto split = text.find('\n');
  const std::string message(text.substr(0, split));
  const std::string details(
      split == std::string_view::npos ? "" : text.substr(split + 1));
  kGcr.set_title(prompt, title);
  kGcr.set_message(prompt, message.c_str());
  kGcr.set_description(prompt, details.c_str());
  kGcr.set_warning(prompt, error_text);
  kGcr.set_choice_label(prompt, save_label);
  kGcr.set_continue_label(prompt, "Unlock");

  auto result = GfrPipeAsk::Cancelled;
  // Owned by the prompt, and wiped by it when it goes.
  const char* entered = kGcr.password_run(prompt, nullptr, &error);
  if (const auto why = TakeError(error, kGcr.free_error); !why.empty()) {
    result = GfrPipeAsk::Unavailable;
  } else if (entered != nullptr) {
    result = PipeCopySecret(out, cap, out_len, entered, std::strlen(entered))
                 ? GfrPipeAsk::Ok
                 : GfrPipeAsk::Unavailable;
    if (save != nullptr) *save = kGcr.choice_chosen(prompt) != 0 ? 1 : 0;
  }
  kGcr.close(prompt, nullptr, &error);
  TakeError(error, kGcr.free_error);
  kGcr.unref(prompt);
  return result;
}

}  // namespace

auto MakePipeHost() -> Rust::GfrPipeHost {
  Rust::GfrPipeHost host{};
  host.store_read = StoreRead;
  host.store_write = StoreWrite;
  host.store_remove = StoreRemove;
  host.ask_gui = AskGui;
  host.ask_terminal = PipeAskTerminal;
  host.gui_session =
      !Getenv("DISPLAY").empty() || !Getenv("WAYLAND_DISPLAY").empty();
  return host;
}

}  // namespace GpgFrontend

#endif
