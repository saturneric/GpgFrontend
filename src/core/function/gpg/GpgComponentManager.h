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

#include "core/function/gpg/GpgAssuanHelper.h"
#include "core/function/openpgp/OpenPGPContext.h"

namespace GpgFrontend {

class GF_CORE_EXPORT GpgComponentManager
    : public SingletonFunctionObject<GpgComponentManager> {
 public:
  /// Belongs to one key database's context: released with its channel once
  /// that channel is retired and nothing holds it any more.
  static constexpr bool kEngineScoped = true;

  /**
   * @brief Construct the component manager of a channel.
   *
   * @param channel
   */
  explicit GpgComponentManager(int channel);

  /**
   * @brief The version the channel's gpg-agent reports.
   *
   * @return the version, or an empty string when the agent cannot be asked
   */
  auto GetGpgAgentVersion() -> QString;

  /**
   * @brief The version the channel's scdaemon reports.
   *
   * @return the version, or an empty string when it cannot be asked
   */
  auto GetScdaemonVersion() -> QString;

  /**
   * @brief Ask the agent to reload its configuration and forget cached
   * passphrases.
   *
   * @return whether the agent accepted the request
   */
  auto ReloadGpgAgent() -> bool;

  /**
   * @brief Ask the agent to stop.
   *
   * @return whether the agent accepted the request
   */
  auto GpgKillAgent() -> bool;

  /**
   * @brief Forget the cached versions and the assuan connections.
   */
  void Reset();

 private:
  OpenPGPContext& ctx_ =
      OpenPGPContext::GetInstance(SingletonFunctionObject::GetChannel());
  GpgAssuanHelper& assuan_ =
      GpgAssuanHelper::GetInstance(SingletonFunctionObject::GetChannel());

  QString gpg_agent_version_;
  QString scdaemon_version_;

  /// Only a successful answer used to be remembered, so an unreachable agent
  /// was re-queried on every call. The engine-support checks ask for the agent
  /// version once per condition, and enumerating the key generation algorithms
  /// runs hundreds of those, so a single failure multiplied into hundreds of
  /// blocked round trips. Reset() clears these along with the versions.
  bool gpg_agent_version_failed_ = false;
  bool scdaemon_version_failed_ = false;

  /// Guards the cached answers above: every operation's support check reads
  /// them, from whichever thread submits it, while Reset() clears them. Not
  /// held while the agent is asked.
  std::mutex cache_mutex_;
  /// Advanced by Reset(), so an answer asked for before it is not kept.
  std::uint64_t cache_generation_ = 0;

  /**
   * @brief The cached answer, or one asked for now and cached.
   */
  auto cached_version(QString& version, bool& failed, const char* command)
      -> QString;
};

};  // namespace GpgFrontend