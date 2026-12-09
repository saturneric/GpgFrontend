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

#include <QByteArray>
#include <QString>
#include <cstddef>

/**
 * @file GFModuleWipe.h
 * @brief Erasing plaintext a module holds in a Qt container.
 *
 * Qt Core only, with no SDK symbol, so the SDK-free halves of a module (and
 * their tests) can use it too. GFModuleMemory.h includes it.
 */

namespace gf::sdk {

/// Overwrites @p size bytes at @p data in a way the compiler may not elide.
///
/// A plain memset over memory that is about to be freed is a dead store, and
/// optimisers do remove it. Writing through a volatile pointer is what stops
/// that.
inline void SecureZero(void* data, size_t size) {
  if (data == nullptr || size == 0) return;
  auto* p = static_cast<volatile unsigned char*>(data);
  while (size-- > 0) *p++ = 0;
}

/**
 * @brief Overwrites @p bytes only when this is their last reference, then
 * empties it.
 *
 * Qt containers are implicitly shared and their mutating methods detach, so
 * fill() on a shared buffer zeroes a fresh copy and leaves the original to be
 * freed with the plaintext in it. A shared buffer is therefore only released
 * here; whoever still holds it is the one to wipe it.
 *
 * @return true when the bytes were overwritten where they lay
 */
inline auto WipeIfDetached(QByteArray& bytes) -> bool {
  const bool wipe = !bytes.isEmpty() && bytes.isDetached();
  if (wipe) SecureZero(bytes.data(), static_cast<size_t>(bytes.size()));
  bytes.clear();
  return wipe;
}

/// The same, for text.
inline auto WipeIfDetached(QString& text) -> bool {
  const bool wipe = !text.isEmpty() && text.isDetached();
  if (wipe) {
    SecureZero(text.data(), static_cast<size_t>(text.size()) * sizeof(QChar));
  }
  text.clear();
  return wipe;
}

}  // namespace gf::sdk
