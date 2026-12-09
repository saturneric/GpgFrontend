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

// gfpipe's host. Everything is gfr_pipe_run in the Rust engine, which finds
// the key package and its key beside the program; the platform part hands it
// the system's key store and prompts. It links no Qt and no library of
// GpgFrontend's but the engine, so a copy of gfpipe runs anywhere on its own.

#include "GpgFrontendBuildInfo.h"
#include "core/GFCoreRust.h"
#include "plat/common/PipeHost.h"
#include "plat/common/PlatformHardening.h"

auto main(int argc, char* argv[]) -> int {
  // Before a passphrase or a key is in memory: no other process of this
  // user attaches to it, and no crash writes them to a core file.
  GpgFrontend::HardenProcess();

  // The version GpgFrontend has; a pre-release suffix is left out.
  constexpr auto kVersion = VERSION_MAJOR "." VERSION_MINOR "." VERSION_PATCH;
  const auto host = GpgFrontend::MakePipeHost();
  return GpgFrontend::Rust::gfr_pipe_run(argc, argv, kVersion, &host);
}
