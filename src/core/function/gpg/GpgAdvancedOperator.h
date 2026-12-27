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

//
// Created by eric on 07.01.2023.
//

#pragma once

#include "core/function/basic/GpgFunctionObject.h"
#include "core/function/gpg/GpgCommandExecutor.h"
#include "core/function/gpg/GpgComponentManager.h"

namespace GpgFrontend {

class GF_CORE_EXPORT GpgAdvancedOperator
    : public SingletonFunctionObject<GpgAdvancedOperator> {
 public:
  /// Belongs to one key database's context: released with its channel once
  /// that channel is retired and nothing holds it any more.
  static constexpr bool kEngineScoped = true;

  /**
   * @brief Construct a new Gpg Advanced Operator object
   *
   * @param channel
   */
  explicit GpgAdvancedOperator(int channel);

  /**
   * @brief Make gpg-agent forget the passphrases it caches, by having it
   * reload (RELOADAGENT).
   *
   * @return whether gpg-agent took the command
   */
  auto ClearGpgPasswordCache() -> bool;

  /**
   * @brief Have gpg-agent reload its configuration (RELOADAGENT). The same
   * command as ClearGpgPasswordCache(); the other components are not touched.
   *
   * @return whether gpg-agent took the command
   */
  auto ReloadAllGpgComponents() -> bool;

  /**
   * @brief Stop every GnuPG component of this home and start a fresh
   * gpg-agent; see GpgContext::RestartGpgAgent().
   *
   * @return whether the new agent could be started
   */
  auto RestartGpgComponents() -> bool;

  /**
   * @brief Put a change of SmartCardEngine() into effect for this home's
   * agent; see GpgContext::UpdateSmartCardRole().
   *
   * @return false when the agent could not be started again
   */
  auto UpdateSmartCardRole() -> bool;

  /**
   * @brief Stop every GnuPG component of this home; see
   * GpgContext::KillGpgAgent().
   *
   * @return whether gpgconf reported success
   */
  auto KillAllGpgComponents() -> bool;

 private:
  GpgCommandExecutor& exec_ =
      GpgCommandExecutor::GetInstance(SingletonFunctionObject::GetChannel());
  OpenPGPContext& ctx_ =
      OpenPGPContext::GetInstance(SingletonFunctionObject::GetChannel());
  GpgComponentManager& mgr_ =
      GpgComponentManager::GetInstance(SingletonFunctionObject::GetChannel());
};

}  // namespace GpgFrontend
