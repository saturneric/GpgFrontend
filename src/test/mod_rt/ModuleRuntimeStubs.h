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

#include <GFSDKHostApi.h>
#include <GFSDKTypes.h>

#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>

namespace stubs {

/// What the fake host was asked to do.
struct Recorder {
  QStringList listened;
  QString listened_as;
  QList<QMap<QString, QString>> answers;
  QString translator_registered_for;
  GFTranslatorDataReader translator_reader = nullptr;
  QStringList warnings;
  QStringList errors;
  int allocations = 0;
  int frees = 0;

  /// How many more allocations the fake host grants; -1 is no limit.
  int alloc_budget = -1;
  /// What a revoked grant looks like from the module: every allocation and
  /// every answer is refused, as the real host refuses them at its gate.
  bool revoked = false;
  /// Answers refused because of @c revoked; not recorded in @c answers.
  int refused_answers = 0;

  /// Calls that arrived on a thread other than the one that built the table.
  /// The point of the context is that they are served all the same.
  int calls_off_thread = 0;

  /// Command traffic. The fake host loops an invoke straight back into the
  /// handler this module registered for that id, so one module can exercise
  /// both halves of the command path.
  QStringList commands_registered;
  QStringList commands_invoked;
  QStringList commands_state_changed;
  int completions = 0;

  /// The HTML renderer the module registered, as the Host would call it.
  const GFHtmlViewProviderOps* html_ops = nullptr;
  void* html_user = nullptr;
  int part_requests = 0;
  int part_cancels = 0;

  /// The native widget the module registered last, as the Host would call
  /// it. The runtime keeps the spec at a stable address.
  const GFNativeWidgetSpec* native_spec = nullptr;

  void Reset();
};

Recorder& Rec();

/**
 * @brief A host table the runtime can be activated with.
 *
 * @param granted GF_HOST_CAP_* bits. A group whose bit is clear is left NULL,
 *        exactly as the real mint leaves it, so a test can watch an SDK
 *        wrapper refuse rather than call through.
 *
 * The returned table points at statics and stays valid for the process.
 */
auto MakeHostApi(uint32_t granted) -> GFHostApi;

/// The module id the fake host attributes every call to.
auto FakeModuleId() -> const char*;

}  // namespace stubs
