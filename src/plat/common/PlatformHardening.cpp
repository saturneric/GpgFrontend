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

#include "plat/common/PlatformHardening.h"

// No Qt here: gfpipe links this file and links no Qt. Android defines
// __linux__ as well.
#if defined(__linux__)
#include <sys/prctl.h>
#endif
#if defined(__unix__) || defined(__APPLE__)
#include <sys/resource.h>
#endif
#if defined(__linux__)
#include <unistd.h>

#include <cstdlib>
#endif

// The leak check of AddressSanitizer stops the threads with ptrace, which a
// process that is not dumpable refuses.
#if defined(__SANITIZE_ADDRESS__)
#define GF_HARDENING_SANITIZED 1
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
#define GF_HARDENING_SANITIZED 1
#endif
#endif

namespace GpgFrontend {

namespace {

#if defined(__linux__) && !defined(__ANDROID__)
/// Whether this runs in a Flatpak or Snap sandbox. Their portals and snapd
/// tell the caller apart through /proc/<pid>, which turns root-owned when the
/// process is not dumpable, so file dialogs would stop working.
auto InLinuxSandbox() -> bool {
  return std::getenv("FLATPAK_ID") != nullptr ||
         access("/.flatpak-info", F_OK) == 0 || std::getenv("SNAP") != nullptr;
}
#endif

}  // namespace

auto ApplyProcessHardening() -> ProcessHardening {
  ProcessHardening done;
#if defined(__linux__)
  // On Android, bionic's crash handler makes the process dumpable again
  // before it hands a crash to debuggerd, so tombstones are still written.
#if !defined(__ANDROID__)
  if (!InLinuxSandbox())
#endif
  {
    done.not_dumpable = prctl(PR_SET_DUMPABLE, 0, 0, 0, 0) == 0 &&
                        prctl(PR_GET_DUMPABLE, 0, 0, 0, 0) == 0;
  }
#endif
#if defined(__unix__) || defined(__APPLE__)
  const rlimit none{0, 0};
  done.no_core_dumps = setrlimit(RLIMIT_CORE, &none) == 0;
#endif
  return done;
}

auto HardenProcess() -> ProcessHardening {
  // DEBUG is the Debug configuration's, set for every target in the
  // top-level CMakeLists.txt; QT_NO_DEBUG would not reach gfpipe.
#if defined(DEBUG) || defined(GF_HARDENING_SANITIZED)
  return {};
#else
  return ApplyProcessHardening();
#endif
}

void ForbidRuntimeCodeGeneration() {
#if defined(__ANDROID__)
  setenv("QV4_FORCE_INTERPRETER", "1", 1);
  setenv("QT_ENABLE_REGEXP_JIT", "0", 1);
#endif
}

}  // namespace GpgFrontend
