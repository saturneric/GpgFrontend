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

#include <CoreFoundation/CoreFoundation.h>

#include <cstddef>

// Qt-free: gfpipe, which has no Qt, uses it too.

namespace GpgFrontend {

/// Owns a CoreFoundation reference and releases it on scope exit.
template <typename T>
class ScopedCFRef {
 public:
  explicit ScopedCFRef(T ref) : ref_(ref) {}
  ~ScopedCFRef() {
    if (ref_ != nullptr) CFRelease(ref_);
  }

  ScopedCFRef(const ScopedCFRef&) = delete;
  auto operator=(const ScopedCFRef&) -> ScopedCFRef& = delete;
  ScopedCFRef(ScopedCFRef&&) = delete;
  auto operator=(ScopedCFRef&&) -> ScopedCFRef& = delete;

  [[nodiscard]] auto Get() const -> T { return ref_; }
  explicit operator bool() const { return ref_ != nullptr; }

 private:
  T ref_ = nullptr;
};

/**
 * @brief Owns a CFData holding a secret, and zeroes its bytes before it is
 *        released.
 *
 * Only for data whose bytes are this code's own: a copy made with Copy(), or
 * the data a keychain query returned for this caller alone.
 */
class ScopedSecretCFData {
 public:
  explicit ScopedSecretCFData(CFDataRef ref) : ref_(ref) {}
  ~ScopedSecretCFData() {
    if (ref_ == nullptr) return;
    auto* bytes = const_cast<volatile UInt8*>(CFDataGetBytePtr(ref_));
    const auto length = CFDataGetLength(ref_);
    for (CFIndex i = 0; bytes != nullptr && i < length; ++i) bytes[i] = 0;
    CFRelease(ref_);
  }

  ScopedSecretCFData(const ScopedSecretCFData&) = delete;
  auto operator=(const ScopedSecretCFData&) -> ScopedSecretCFData& = delete;
  ScopedSecretCFData(ScopedSecretCFData&&) = delete;
  auto operator=(ScopedSecretCFData&&) -> ScopedSecretCFData& = delete;

  /// A copy of @p len bytes in a buffer of exactly that size, never moved.
  static auto Copy(const void* bytes, std::size_t len) -> CFDataRef {
    auto* data =
        CFDataCreateMutable(kCFAllocatorDefault, static_cast<CFIndex>(len));
    if (data != nullptr && len > 0) {
      CFDataAppendBytes(data, static_cast<const UInt8*>(bytes),
                        static_cast<CFIndex>(len));
    }
    return data;
  }

  [[nodiscard]] auto Get() const -> CFDataRef { return ref_; }
  explicit operator bool() const { return ref_ != nullptr; }

 private:
  CFDataRef ref_ = nullptr;
};

}  // namespace GpgFrontend
