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

}  // namespace GpgFrontend
