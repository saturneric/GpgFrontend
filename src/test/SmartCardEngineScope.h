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

#pragma once

#include "core/function/GlobalSettingStation.h"
#include "core/function/SettingCatalog.h"
#include "core/function/openpgp/SmartCardEngine.h"

namespace GpgFrontend::Test {

/// Leaves smart cards to one engine, and puts the stored choice back.
class SmartCardEngineScope {
 public:
  explicit SmartCardEngineScope(OpenPGPEngine engine)
      : stored_(GetSettings().value(SettingItems::kSmartCardEngine.Key())) {
    SetSmartCardEngine(engine);
  }
  ~SmartCardEngineScope() {
    auto settings = GetSettings();
    const auto key = SettingItems::kSmartCardEngine.Key();
    if (stored_.isValid()) {
      settings.setValue(key, stored_);
    } else {
      settings.remove(key);
    }
  }
  SmartCardEngineScope(const SmartCardEngineScope&) = delete;
  auto operator=(const SmartCardEngineScope&) -> SmartCardEngineScope& = delete;
  SmartCardEngineScope(SmartCardEngineScope&&) = delete;
  auto operator=(SmartCardEngineScope&&) -> SmartCardEngineScope& = delete;

 private:
  QVariant stored_;
};

}  // namespace GpgFrontend::Test
