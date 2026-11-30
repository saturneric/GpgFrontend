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

// The parts of libsecret's and glib's ABI GpgFrontend touches, restated so
// that libsecret is loaded at runtime and neither the build nor a shipped
// bundle depends on it. Plain C++ with no Qt: the application's credential
// store and gfpipe's key store both use it.

#include <array>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace GpgFrontend::SecretAbi {

/// SONAME reported to the user, and the last candidate tried.
constexpr auto kLibSecretSoname = "libsecret-1.so.0";

/// Environment variable that puts a library ahead of every other candidate.
constexpr auto kLibSecretPathEnv = "GPGFRONTEND_LIBSECRET_PATH";

enum GFSecretSchemaAttributeType { kGF_SECRET_SCHEMA_ATTRIBUTE_STRING = 0 };

/// SECRET_SERVICE_NONE: connect, but load neither collections nor a session.
constexpr int kSecretServiceNone = 0;

/// The alias every Secret Service maps to the collection secrets land in.
constexpr auto kDefaultCollectionAlias = "default";

struct GFSecretSchemaAttribute {
  const char* name;
  int type;
};

/**
 * @brief Binary-compatible copy of libsecret's struct _SecretSchema.
 *
 * libsecret reads this by offset, so the attribute array must keep its fixed
 * length of 32 and the trailing reserved fields must stay: shortening either
 * would silently corrupt memory rather than fail to link.
 */
struct GFSecretSchema {
  const char* name;
  int flags;
  std::array<GFSecretSchemaAttribute, 32> attributes;
  int reserved;
  void* reserved1;
  void* reserved2;
  void* reserved3;
  void* reserved4;
  void* reserved5;
  void* reserved6;
  void* reserved7;
};

// std::array stands in for libsecret's plain C array only because it holds
// nothing else; assert that rather than assume it, since a mismatch here would
// hand libsecret a misaligned struct instead of failing to build.
static_assert(sizeof(std::array<GFSecretSchemaAttribute, 32>) ==
                  sizeof(GFSecretSchemaAttribute) * 32,
              "std::array must not add padding over a plain array");
static_assert(std::is_standard_layout_v<GFSecretSchema>,
              "the schema must stay layout-compatible with libsecret's");

/// GpgFrontend's schema: every entry is found by a service and an account.
/// The trailing attributes are zeroed, which terminates the list.
inline const GFSecretSchema kSchema = {
    "com.bktus.gpgfrontend.Secret",
    0,
    {{
        {"service", kGF_SECRET_SCHEMA_ATTRIBUTE_STRING},
        {"account", kGF_SECRET_SCHEMA_ATTRIBUTE_STRING},
        {nullptr, 0},
    }},
    0,
    nullptr,
    nullptr,
    nullptr,
    nullptr,
    nullptr,
    nullptr,
    nullptr};

/**
 * @brief Binary-compatible copy of glib's GError.
 *
 * Restated here for the same reason the schema above is: only the message is
 * wanted, and taking it must not turn glib into a build dependency. The layout
 * has been fixed since GLib 2.0 and is identical on 32- and 64-bit, since the
 * two leading 32-bit fields always pack ahead of a pointer.
 */
struct GFGError {
  std::uint32_t domain;
  int code;
  char* message;
};

static_assert(offsetof(GFGError, message) == 8,
              "GError layout must match glib's");

// These must be declared variadic rather than with the trailing attribute
// arguments spelled out. On the x86-64 SysV ABI a variadic callee reads AL for
// the number of vector registers in use; calling one through a fixed-arity
// pointer leaves AL unset, which is undefined behaviour.
using StoreSyncFn = int (*)(const GFSecretSchema*, const char* collection,
                            const char* label, const char* password,
                            void* cancellable, GFGError** error, ...);
using LookupSyncFn = char* (*)(const GFSecretSchema*, void* cancellable,
                               GFGError** error, ...);
using ClearSyncFn = int (*)(const GFSecretSchema*, void* cancellable,
                            GFGError** error, ...);
using PasswordFreeFn = void (*)(char*);
using ErrorFreeFn = void (*)(GFGError*);

// The unlock trio, by contrast, must be declared with their arguments spelled
// out: none of them takes attributes, so none is variadic, and declaring them
// so would introduce the very ABI mismatch the note above guards against.
//
// SecretService*, SecretCollection* and GCancellable* stay void*: they are only
// ever handed straight back to libsecret, so naming their types would mean
// restating three more GObject headers for nothing. SecretServiceFlags is a
// plain C enum and travels as int.
using ServiceGetSyncFn = void* (*)(int flags, void* cancellable,
                                   GFGError** error);
using ReadAliasPathSyncFn = char* (*)(void* service, const char* alias,
                                      void* cancellable, GFGError** error);
using UnlockPathsSyncFn = int (*)(void* service, const char** paths,
                                  void* cancellable, char*** unlocked,
                                  GFGError** error);
using MemFreeFn = void (*)(void*);
using StrvFreeFn = void (*)(char**);
using ObjectUnrefFn = void (*)(void*);

}  // namespace GpgFrontend::SecretAbi
