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

#include "UISignalStation.h"

#include <mutex>

namespace GpgFrontend::UI {

std::unique_ptr<UISignalStation> UISignalStation::instance = nullptr;

auto UISignalStation::GetInstance() -> UISignalStation* {
  // Once, whichever thread asks first, and always living on the GUI thread:
  // a station first reached from a worker would otherwise belong to that
  // worker, and every connection made to it would deliver there.
  static std::once_flag once;
  std::call_once(once, []() {
    instance = std::unique_ptr<UISignalStation>(new UISignalStation());
    if (auto* app = QCoreApplication::instance(); app != nullptr) {
      instance->moveToThread(app->thread());
    }
  });
  return instance.get();
}

UISignalStation::UISignalStation() = default;

}  // namespace GpgFrontend::UI
