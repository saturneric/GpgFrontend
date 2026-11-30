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

// gfpipe's platform part: the system's key store, which keeps the
// passphrases of the keys in a key package, and the system's prompts. Plain
// C++17 with no Qt and no library of GpgFrontend's, linked into gfpipe only;
// the policy (what is looked up, asked and saved) is gfpipe's, in the Rust
// engine.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string_view>

#include "core/GFCoreRust.h"

namespace GpgFrontend {

/// The table gfpipe is handed. Every member of it may be null.
auto MakePipeHost() -> Rust::GfrPipeHost;

/// The service gfpipe's key store entries are filed under.
constexpr auto kPipeStoreService = "gfpipe";

/// Copies `text` into the `cap` bytes at `out` as a C string, cut short when
/// it does not fit.
inline void PipeCopyText(char* out, std::size_t cap, std::string_view text) {
  if (out == nullptr || cap == 0) return;
  // Parenthesized: windows.h defines a min macro.
  const auto n = (std::min)(text.size(), cap - 1);
  std::memcpy(out, text.data(), n);
  out[n] = '\0';
}

/// Copies a secret into gfpipe's buffer; false when it does not fit.
inline auto PipeCopySecret(uint8_t* out, std::size_t cap, std::size_t* out_len,
                           const void* secret, std::size_t len) -> bool {
  if (out == nullptr || out_len == nullptr || len > cap) return false;
  if (len > 0) std::memcpy(out, secret, len);
  *out_len = len;
  return true;
}

/// Overwrites `len` bytes so the compiler cannot drop the write.
inline void PipeWipe(void* data, std::size_t len) {
  auto* p = static_cast<volatile unsigned char*>(data);
  while (len-- > 0) *p++ = 0;
}

#if !defined(_WIN32)
/// Reads a line from the user's terminal (/dev/tty), not echoed when
/// `secret`: gfpipe's prompt of last resort on Linux and macOS.
auto PipeAskTerminal(void* user_data, const char* prompt, int32_t secret,
                     uint8_t* out, std::size_t cap, std::size_t* out_len)
    -> Rust::GfrPipeAsk;
#endif

}  // namespace GpgFrontend
