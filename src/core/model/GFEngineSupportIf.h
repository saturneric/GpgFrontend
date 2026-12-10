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

#include "core/typedef/GFTypedef.h"

namespace GpgFrontend {

class OpenPGPContext;

/**
 * @brief One engine requirement: a given engine at or above a given version.
 */
class GF_CORE_EXPORT EngineSupportIf {
 public:
  /// Any GnuPG ("0.0.0" and up).
  EngineSupportIf();

  /**
   * @brief Require `engine` at version `version` ("x.y.z") or newer.
   */
  EngineSupportIf(OpenPGPEngine engine, QString version);

  /**
   * @brief Whether the context runs the required engine at a version that is
   * not older than the required one.
   *
   * The engine is compared first, so a context of another engine is never
   * asked for its version.
   */
  [[nodiscard]] auto IsSupport(const OpenPGPContext& ctx) const -> bool;

 private:
  QString version_req_;
  OpenPGPEngine engine_req_;
};

/**
 * @brief Whether the context on `channel` meets any one of `if_cond`.
 *
 * @param channel the channel whose context is checked
 * @param if_cond the alternatives; an empty list is never met
 * @return true when at least one requirement holds
 */
auto GF_CORE_EXPORT GpgContextSupportIf(int channel,
                                        const QList<EngineSupportIf>& if_cond)
    -> bool;

/**
 * @brief GpgContextSupportIf(), logging a warning with `log` (usually the
 * caller's location) when no requirement holds.
 *
 * @param channel the channel whose context is checked
 * @param log what to add to the warning
 * @param if_cond the alternatives; an empty list is never met
 * @return true when at least one requirement holds
 */
auto GF_CORE_EXPORT GpgContextSupportIfWithLog(
    int channel, const QString& log, const QList<EngineSupportIf>& if_cond)
    -> bool;

// a helper macro to check engine support in a more convenient way, it will be
// used in most of the functions that have engine requirements
#define CTX_SUPPORT_IF(...)                                          \
  (GpgContextSupportIfWithLog(this->GetChannel(),                    \
                              (QString("file: %1 func: %2 line: %3") \
                                   .arg(__FILE__)                    \
                                   .arg(__FUNCTION__)                \
                                   .arg(__LINE__)),                  \
                              __VA_ARGS__))

// a helper macro to check gpg engine support with a specific version
// requirement in a more convenient way, it will be used in most of the
// functions that have gpg engine requirements, the version requirement is in
// format of "x.y.z"
#define GPG_CTX_SUPPORT_IF(ver) CTX_SUPPORT_IF({{OpenPGPEngine::kGNUPG, (ver)}})

// a helper macro to check if the current gpg engine support the minimum
// required version, it will be used in most of the functions that have gpg
// engine  requirements, the minimum required version is defined in
// GFConstants.h
#define GPG_CTX_MIN_SUPPORT() GPG_CTX_SUPPORT_IF(kGpgMinimalSupportVersion)

using EngineSupportList = QList<EngineSupportIf>;

}  // namespace GpgFrontend
