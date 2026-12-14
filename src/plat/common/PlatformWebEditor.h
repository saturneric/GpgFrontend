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

#include <chrono>

namespace GpgFrontend::UI {

/// The name the platform's own web editor engine registers under; its owner
/// is the empty one, the Host's.
constexpr auto kPlatformWebEditorEngineName = "platform";

/**
 * @brief Register the platform's own web editor engine, where there is one.
 *
 * On macOS that is WKWebView. Its content rules compile asynchronously, so
 * the engine is registered when they have compiled, and never if they fail
 * to: editors then answer unavailable, as on a Host with no engine at all.
 *
 * On Windows it is WebView2, registered at once when the loader and an
 * Evergreen runtime new enough to register the editor's schemes are on the
 * machine, and never otherwise. The engine itself starts only when an editor
 * is created.
 *
 * Elsewhere this does nothing; editors come from modules alone.
 *
 * GUI thread, after the application exists. Calling it again once the rules
 * have compiled registers the same engine again at once -- a test that
 * detached it puts it back this way.
 */
void GF_UI_EXPORT RegisterPlatformWebEditorEngine();

/**
 * @brief How often the platform's engine loads an editor's page again after
 * its content process crashed: a few times, then not at all, so that a page
 * that crashes as it loads is not reloaded for ever. The WebEngine module's
 * editor keeps the same rule, and says engine.failed when it gives up.
 */
class WebEditorRestarts {
 public:
  using Clock = std::chrono::steady_clock;

  /// Restarts allowed within kWindow of the first crash.
  static constexpr int kMax = 3;
  static constexpr auto kWindow = std::chrono::seconds(60);

  /// One more crash, at @p now; whether the page is to be loaded again.
  auto Crashed(Clock::time_point now = Clock::now()) -> bool {
    if (crashes_ == 0 || now - first_ > kWindow) {
      crashes_ = 0;
      first_ = now;
    }
    return ++crashes_ <= kMax;
  }

 private:
  int crashes_ = 0;
  Clock::time_point first_;
};

}  // namespace GpgFrontend::UI
