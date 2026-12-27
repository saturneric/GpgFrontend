/*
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

#include "SmartCardEngine.h"

#include "core/function/GlobalSettingStation.h"
#include "core/function/SettingCatalog.h"
#if GF_ENGINE_GNUPG
#include "core/function/gpg/GpgAdvancedOperator.h"
#include "core/function/openpgp/ChannelHandle.h"
#include "core/function/openpgp/OpenPGPContext.h"
#endif

namespace GpgFrontend {

namespace {

const auto kGnuPGChoice = u"GNUPG"_s;
const auto kRpgpChoice = u"RPGP"_s;

}  // namespace

auto CanChooseSmartCardEngine() -> bool {
  return GetGSS().IsEngineSupported(OpenPGPEngine::kGNUPG) &&
         GetGSS().IsEngineSupported(OpenPGPEngine::kRPGP);
}

auto SmartCardEngine() -> OpenPGPEngine {
  if (!CanChooseSmartCardEngine()) {
    return GetGSS().IsEngineSupported(OpenPGPEngine::kGNUPG)
               ? OpenPGPEngine::kGNUPG
               : OpenPGPEngine::kRPGP;
  }
  const auto choice =
      SettingItems::kSmartCardEngine.Read(GetSettings()).toUpper();
  return choice == kRpgpChoice ? OpenPGPEngine::kRPGP : OpenPGPEngine::kGNUPG;
}

void SetSmartCardEngine(OpenPGPEngine engine) {
  auto settings = GetSettings();
  SettingItems::kSmartCardEngine.Write(
      settings, engine == OpenPGPEngine::kRPGP ? kRpgpChoice : kGnuPGChoice);
}

auto ApplySmartCardEngine() -> bool {
  bool applied = true;
#if GF_ENGINE_GNUPG
  for (const auto channel : OpenPGPContext::GetAllChannelId()) {
    // Not one on its way out, which another took the place of.
    const auto lease = TryAcquireEngineLease(channel);
    if (!lease) continue;
    if (OpenPGPContext::GetInstance(channel).Engine() !=
        OpenPGPEngine::kGNUPG) {
      continue;
    }
    if (!GpgAdvancedOperator::GetInstance(channel).UpdateSmartCardRole()) {
      LOG_W() << "the agent could not be started again, channel:" << channel;
      applied = false;
    }
  }
#endif
  return applied;
}

}  // namespace GpgFrontend
