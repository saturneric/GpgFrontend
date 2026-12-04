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

#include <gtest/gtest.h>

#include "core/model/GpgPassphraseContext.h"
#include "ui/function/PassphrasePrompt.h"

namespace GpgFrontend::Test {

namespace {

using Context = QSharedPointer<GpgPassphraseContext>;

auto MakeRequest() -> Context {
  return QSharedPointer<GpgPassphraseContext>::create(0, nullptr);
}

}  // namespace

// Operations running at once each ask; a second prompt waits for the first to
// close instead of stacking on top of it.
TEST(SerialPromptQueueTest, ARequestWhileOneIsShownWaitsForItToClose) {
  const auto a = MakeRequest();
  const auto b = MakeRequest();
  const auto c = MakeRequest();
  QList<Context> shown;
  int depth = 0;
  int max_depth = 0;

  UI::SerialPromptQueue* queue_ptr = nullptr;
  UI::SerialPromptQueue queue([&](const Context& ctx) {
    max_depth = std::max(max_depth, ++depth);
    shown.append(ctx);
    // What the modal loop of a shown prompt delivers.
    if (ctx == a) {
      queue_ptr->Request(b);
      queue_ptr->Request(c);
      EXPECT_EQ(queue_ptr->Waiting(), 2);
    }
    --depth;
  });
  queue_ptr = &queue;

  queue.Request(a);

  EXPECT_EQ(shown, (QList<Context>{a, b, c}));
  EXPECT_EQ(max_depth, 1);
  EXPECT_EQ(queue.Waiting(), 0);
}

// A request the service closed while it waited (its operation gave up, or the
// prompts were closed) is never shown.
TEST(SerialPromptQueueTest, ARequestClosedWhileItWaitedIsNeverShown) {
  const auto a = MakeRequest();
  const auto b = MakeRequest();
  const auto c = MakeRequest();
  QList<Context> shown;

  UI::SerialPromptQueue* queue_ptr = nullptr;
  UI::SerialPromptQueue queue([&](const Context& ctx) {
    shown.append(ctx);
    if (ctx == a) {
      queue_ptr->Request(b);
      queue_ptr->Request(c);
      queue_ptr->Drop(b);
    }
  });
  queue_ptr = &queue;

  queue.Request(a);

  EXPECT_EQ(shown, (QList<Context>{a, c}));
}

// Once idle again, the next request is shown at once.
TEST(SerialPromptQueueTest, ARequestToAnIdleQueueIsShownAtOnce) {
  const auto a = MakeRequest();
  const auto b = MakeRequest();
  QList<Context> shown;
  UI::SerialPromptQueue queue([&](const Context& ctx) { shown.append(ctx); });

  queue.Request(a);
  EXPECT_EQ(shown, (QList<Context>{a}));
  queue.Request(b);
  EXPECT_EQ(shown, (QList<Context>{a, b}));

  // Dropping what is not waiting changes nothing.
  queue.Drop(a);
  EXPECT_EQ(queue.Waiting(), 0);
}

}  // namespace GpgFrontend::Test
