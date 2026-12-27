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

#include "CardPromptService.h"

#include <atomic>

#include "core/function/CoreSignalStation.h"
#include "core/utils/AsyncUtils.h"

namespace GpgFrontend {

namespace {

std::atomic_bool g_answered{false};
std::atomic_bool g_canceled{false};
std::atomic_bool g_closed{false};
/// The key database whose operation showed the last prompt, or -1.
std::atomic_int g_channel{-1};

}  // namespace

void CardPromptService::SetAnswered(bool answered) { g_answered = answered; }

auto CardPromptService::Show(CardPrompt prompt, int channel,
                             const QString& serial) -> bool {
  if (!g_answered || g_closed) return false;
  g_channel = prompt == CardPrompt::kNONE ? -1 : channel;
  emit CoreSignalStation::GetInstance()
      -> SignalCardPrompt(prompt, channel, serial);
  return true;
}

void CardPromptService::Cancel() {
  g_canceled = true;
  // The other files of the batch need the same card: without this, each of
  // them asks for it again.
  if (const auto channel = g_channel.load(); channel >= 0) {
    RequestCancelGpgBatch(channel);
  }
}

auto CardPromptService::IsCanceled() -> bool { return g_canceled || g_closed; }

void CardPromptService::Reset() { g_canceled = false; }

void CardPromptService::Close() {
  // The prompt on screen goes too: the operation it belongs to may end only
  // after the interface is gone.
  Show(CardPrompt::kNONE, -1, {});
  g_closed = true;
}

void CardPromptService::Reopen() {
  g_closed = false;
  g_canceled = false;
}

}  // namespace GpgFrontend
