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

#include <windows.h>

#include <cstdio>

#include "plat/common/PlatformProcess.h"

namespace GpgFrontend::UI {

namespace {

/// Whether the standard handle @p which already leads somewhere.
auto HasStandardHandle(DWORD which) -> bool {
  auto* const handle = GetStdHandle(which);
  return handle != nullptr && handle != INVALID_HANDLE_VALUE &&
         GetFileType(handle) != FILE_TYPE_UNKNOWN;
}

}  // namespace

void AttachParentConsole() {
  if (GetConsoleWindow() != nullptr) return;

  const auto has_out = HasStandardHandle(STD_OUTPUT_HANDLE);
  const auto has_err = HasStandardHandle(STD_ERROR_HANDLE);
  if (has_out && has_err) return;

  // Started from Explorer there is no parent console, and nothing to do.
  if (AttachConsole(ATTACH_PARENT_PROCESS) == 0) return;

  FILE* stream = nullptr;
  if (!has_out) freopen_s(&stream, "CONOUT$", "w", stdout);
  if (!has_err) freopen_s(&stream, "CONOUT$", "w", stderr);
}

}  // namespace GpgFrontend::UI
