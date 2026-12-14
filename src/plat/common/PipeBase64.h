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

// The base64 a passphrase travels in through gfpipe's key store. Plain C++17
// with no Qt, like PipeSession.h, so that gfpipe and the tests can both use
// it.

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace GpgFrontend {

inline constexpr std::string_view kPipeBase64Alphabet =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

/**
 * @brief Encodes @p len bytes at @p data as padded base64.
 */
inline auto PipeToBase64(const uint8_t* data, std::size_t len) -> std::string {
  std::string out;
  out.reserve((len + 2) / 3 * 4);
  for (std::size_t i = 0; i < len; i += 3) {
    uint32_t n = static_cast<uint32_t>(data[i]) << 16;
    if (i + 1 < len) n |= static_cast<uint32_t>(data[i + 1]) << 8;
    if (i + 2 < len) n |= data[i + 2];
    out.push_back(kPipeBase64Alphabet[(n >> 18) & 63]);
    out.push_back(kPipeBase64Alphabet[(n >> 12) & 63]);
    out.push_back(i + 1 < len ? kPipeBase64Alphabet[(n >> 6) & 63] : '=');
    out.push_back(i + 2 < len ? kPipeBase64Alphabet[n & 63] : '=');
  }
  return out;
}

/**
 * @brief Decodes base64 @p text into @p out; false when it is not base64.
 *
 * Decoding stops at the first '='. A character outside the alphabet, or a
 * lone character left over at the end (six bits, too few for a byte), makes
 * the text unreadable. What was decoded before is left in @p out for the
 * caller to wipe.
 */
inline auto PipeFromBase64(std::string_view text, std::string& out) -> bool {
  // Sized before the first byte: a buffer grown as it fills leaves the start
  // of the secret behind in each one it replaces.
  out.reserve(text.size() / 4 * 3 + 3);
  uint32_t bits = 0;
  int count = 0;
  bool valid = true;
  for (const char c : text) {
    if (c == '=') break;
    const auto at = kPipeBase64Alphabet.find(c);
    if (at == std::string_view::npos) {
      valid = false;
      break;
    }
    bits = (bits << 6) | static_cast<uint32_t>(at);
    count += 6;
    if (count >= 8) {
      count -= 8;
      out.push_back(static_cast<char>((bits >> count) & 0xFF));
    }
  }
  if (count >= 6) valid = false;
  // Not dropped by the compiler: the last bits are of the secret.
  *static_cast<volatile uint32_t*>(&bits) = 0;
  return valid;
}

}  // namespace GpgFrontend
