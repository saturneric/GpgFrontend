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

#include "GpgComponentManager.h"

#include "core/model/GFEngineSupportIf.h"

namespace GpgFrontend {

GpgComponentManager::GpgComponentManager(int channel)
    : GpgFrontend::SingletonFunctionObject<GpgComponentManager>(channel) {}

auto GpgComponentManager::cached_version(QString& version, bool& failed,
                                         const char* command) -> QString {
  std::uint64_t generation = 0;
  {
    const std::lock_guard<std::mutex> lock(cache_mutex_);
    if (!version.isEmpty()) return version;
    if (failed) return {};
    generation = cache_generation_;
  }

  auto [r, s] = assuan_.SendDataCommand(GpgComponentType::kGPG_AGENT, command);

  const std::lock_guard<std::mutex> lock(cache_mutex_);
  const bool current = generation == cache_generation_;
  if (s.isEmpty()) {
    LOG_D() << "invalid response of" << command << ":" << s;
    if (current) failed = true;
    return {};
  }

  if (current) version = s.front();
  return s.front();
}

auto GpgComponentManager::GetGpgAgentVersion() -> QString {
  return cached_version(gpg_agent_version_, gpg_agent_version_failed_,
                        "GETINFO version");
}

auto GpgComponentManager::GetScdaemonVersion() -> QString {
  if (!GPG_CTX_MIN_SUPPORT()) return {};
  return cached_version(scdaemon_version_, scdaemon_version_failed_,
                        "SCD GETINFO version");
}

auto GpgComponentManager::ReloadGpgAgent() -> bool {
  if (!GPG_CTX_MIN_SUPPORT()) return false;

  auto [r, s] =
      assuan_.SendStatusCommand(GpgComponentType::kGPG_AGENT, "RELOADAGENT");
  if (r != GPG_ERR_NO_ERROR) {
    LOG_D() << "invalid response of RELOADAGENT: " << s;
    return false;
  }
  return true;
}

auto GpgComponentManager::GpgKillAgent() -> bool {
  if (!GPG_CTX_MIN_SUPPORT()) return false;

  auto [r, s] =
      assuan_.SendStatusCommand(GpgComponentType::kGPG_AGENT, "KILLAGENT");
  if (r != GPG_ERR_NO_ERROR) {
    LOG_D() << "invalid response of KILLAGENT: " << s;
    return false;
  }
  Reset();
  return true;
}

void GpgComponentManager::Reset() {
  {
    const std::lock_guard<std::mutex> lock(cache_mutex_);
    scdaemon_version_.clear();
    gpg_agent_version_.clear();
    scdaemon_version_failed_ = false;
    gpg_agent_version_failed_ = false;
    ++cache_generation_;
  }
  assuan_.ResetAllConnections();
}
}  // namespace GpgFrontend