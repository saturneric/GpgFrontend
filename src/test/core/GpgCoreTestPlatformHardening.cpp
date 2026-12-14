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

#include <cstdlib>
#include <string>

#include "plat/common/PlatformHardening.h"

#if defined(__unix__) || defined(__APPLE__)
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>
#endif
#if defined(__linux__)
#include <sys/prctl.h>
#endif

namespace GpgFrontend::Test {

#if defined(__unix__) || defined(__APPLE__)

namespace {

/// The exit status of @p check run in a child: the test process itself
/// stays debuggable.
template <typename Check>
auto InChild(Check check) -> int {
  const auto child = fork();
  if (child == 0) _exit(check() ? 0 : 1);
  if (child < 0) return -1;
  int status = -1;
  if (waitpid(child, &status, 0) != child || !WIFEXITED(status)) return -1;
  return WEXITSTATUS(status);
}

}  // namespace

// Hardened, the process writes no core file and, on Linux, can no longer be
// attached to or read by another process of the same user.
TEST(ProcessHardeningTest, AHardenedProcessIsNotDumpable) {
  EXPECT_EQ(InChild([]() {
              const auto done = ApplyProcessHardening();
              rlimit core{1, 1};
              getrlimit(RLIMIT_CORE, &core);
              bool ok = done.no_core_dumps && core.rlim_cur == 0 &&
                        core.rlim_max == 0;
#if defined(__linux__)
              ok = ok && done.not_dumpable &&
                   prctl(PR_GET_DUMPABLE, 0, 0, 0, 0) == 0;
#endif
              return ok;
            }),
            0);
}

TEST(ProcessHardeningTest, RuntimeCodeIsForbiddenOnlyOnAndroid) {
  EXPECT_EQ(InChild([]() {
              unsetenv("QV4_FORCE_INTERPRETER");
              unsetenv("QT_ENABLE_REGEXP_JIT");
              ForbidRuntimeCodeGeneration();
              const char* interpreter = getenv("QV4_FORCE_INTERPRETER");
              const char* regexp_jit = getenv("QT_ENABLE_REGEXP_JIT");
#if defined(__ANDROID__)
              return interpreter != nullptr &&
                     std::string(interpreter) == "1" && regexp_jit != nullptr &&
                     std::string(regexp_jit) == "0";
#else
              return interpreter == nullptr && regexp_jit == nullptr;
#endif
            }),
            0);
}

// A debug or AddressSanitizer build is left alone, so a debugger, or the
// sanitizer's leak check, can still attach to it.
TEST(ProcessHardeningTest, OnlyAReleaseBuildIsHardened) {
#if defined(DEBUG) || defined(__SANITIZE_ADDRESS__)
  constexpr bool kHardened = false;
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
  constexpr bool kHardened = false;
#else
  constexpr bool kHardened = true;
#endif
#else
  constexpr bool kHardened = true;
#endif
  EXPECT_EQ(InChild([]() {
              const auto done = HardenProcess();
              return done.no_core_dumps == kHardened;
            }),
            0);
}

#endif

}  // namespace GpgFrontend::Test
