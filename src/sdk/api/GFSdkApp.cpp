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

#include "GFSDKApp.h"

#include <QString>
#include <QStringList>
#include <algorithm>

#include "GFSdkInternal.h"

/**
 * @file GFSdkApp.cpp
 * @brief Application facts, and the one helper that needs none of them.
 */

auto GFAppVersion(GFSDKContext* ctx) -> const char* {
  GF_SDK_REQUIRE(ctx, app, "GFAppVersion", "");
  // Never NULL: the host's own refusal answers NULL, and these are documented
  // as strings a caller may hand straight to strlen.
  const char* text = g->version(hctx);
  return text != nullptr ? text : "";
}

auto GFAppGitCommitHash(GFSDKContext* ctx) -> const char* {
  GF_SDK_REQUIRE(ctx, app, "GFAppGitCommitHash", "");
  // Never NULL: the host's own refusal answers NULL, and these are documented
  // as strings a caller may hand straight to strlen.
  const char* text = g->git_commit_hash(hctx);
  return text != nullptr ? text : "";
}

auto GFAppQtVersion(GFSDKContext* ctx) -> const char* {
  GF_SDK_REQUIRE(ctx, app, "GFAppQtVersion", "");
  // Never NULL: the host's own refusal answers NULL, and these are documented
  // as strings a caller may hand straight to strlen.
  const char* text = g->qt_env_version(hctx);
  return text != nullptr ? text : "";
}

auto GFAppUserAgent(GFSDKContext* ctx) -> const char* {
  GF_SDK_REQUIRE(ctx, app, "GFAppUserAgent", "");
  // Never NULL: the host's own refusal answers NULL, and these are documented
  // as strings a caller may hand straight to strlen.
  const char* text = g->http_user_agent(hctx);
  return text != nullptr ? text : "";
}

auto GFAppLocale(GFSDKContext* ctx) -> char* {
  GF_SDK_REQUIRE(ctx, app, "GFAppLocale", nullptr);
  return g->active_locale(hctx);
}

auto GFAppIsFlatpak(GFSDKContext* ctx) -> int {
  GF_SDK_REQUIRE(ctx, app, "GFAppIsFlatpak", 0);
  return g->is_flatpak(hctx);
}

auto GFAppInstallKind(GFSDKContext* ctx) -> const char* {
  GF_SDK_REQUIRE(ctx, app, "GFAppInstallKind", "");
  // Appended to the table: an older host's simply ends before it.
  if (!GF_SDK_GROUP_HAS(g, install_kind)) return "";
  const char* kind = g->install_kind(hctx);
  return kind != nullptr ? kind : "";
}

auto GFAppIsNightlyIdentity(GFSDKContext* ctx) -> int {
  GF_SDK_REQUIRE(ctx, app, "GFAppIsNightlyIdentity", -1);
  if (!GF_SDK_GROUP_HAS(g, is_nightly_identity)) return -1;
  return g->is_nightly_identity(hctx);
}

auto GFAppRestart(GFSDKContext* ctx) -> int {
  GF_SDK_REQUIRE(ctx, app, "GFAppRestart", -1);
  if (!GF_SDK_GROUP_HAS(g, restart)) return -1;
  return g->restart(hctx);
}

auto GFAppKeyProtectionLevel(GFSDKContext* ctx) -> int {
  GF_SDK_REQUIRE(ctx, app, "GFAppKeyProtectionLevel", -1);
  return g->key_protection_level(hctx);
}

/**
 * @brief PURE. No context, no host, no boundary crossed.
 *
 * The ordering the host used when this moved into the SDK, quirks included:
 * a leading "v" is dropped, only the components both versions have are
 * compared numerically, and a version with MORE components then sorts after
 * one with fewer, so "2.1.0" is greater than "2.1". The host's own comparison
 * (GpgFrontend::GFCompareSoftwareVersion) has since changed and differs from
 * this one. Modules depend on this ordering; changing it would change their
 * update prompts.
 */
auto GFCompareSoftwareVersion(const char* current, const char* latest) -> int {
  const auto strip = [](const char* s) {
    auto v = QString::fromUtf8(s == nullptr ? "" : s);
    return v.startsWith('v') ? v.mid(1) : v;
  };

  const auto a = strip(current).split('.');
  const auto b = strip(latest).split('.');

  const auto min_depth = std::min(a.size(), b.size());
  for (qsizetype i = 0; i < min_depth; ++i) {
    const auto num_a = a[i].toInt();
    const auto num_b = b[i].toInt();
    if (num_a != num_b) return num_a > num_b ? 1 : -1;
  }

  if (a.size() != b.size()) return a.size() > b.size() ? 1 : -1;
  return 0;
}
