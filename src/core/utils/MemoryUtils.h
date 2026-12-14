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

#include "core/function/SecureMemoryAllocator.h"

namespace GpgFrontend {

/**
 * @brief Zero @p size bytes at @p ptr in a form the compiler may not elide.
 *
 * Writes through a volatile pointer, so the wipe has one call site that can
 * be unit tested and one place to change.
 *
 * @param ptr start of the region, may be null
 * @param size number of bytes to zero
 */
inline void SecureWipeMemory(void *ptr, size_t size) {
  if (ptr == nullptr || size == 0) return;
  auto *p = static_cast<volatile char *>(ptr);
  while (size-- != 0) *p++ = 0;
}

/**
 * @brief Overwrite @p str's characters with zeros, keeping its size.
 *
 * The half of WipeString() that does the overwriting, without the clear that
 * frees the storage, so what was written there can still be read back.
 *
 * @param str string to overwrite
 * @return true when the characters were overwritten where they lay
 */
inline auto WipeStringContents(QString &str) -> bool {
  if (str.isEmpty()) return true;

  const auto *before = str.constData();
  auto *writable = str.data();  // detaches when shared
  const bool in_place = writable == before;

  SecureWipeMemory(writable, static_cast<size_t>(str.size()) * sizeof(QChar));
  return in_place;
}

/**
 * @brief Overwrite @p bytes with zeros, keeping its size.
 *
 * Same as WipeStringContents(), for a byte array.
 *
 * @param bytes byte array to overwrite
 * @return true when the bytes were overwritten where they lay
 */
inline auto WipeByteArrayContents(QByteArray &bytes) -> bool {
  if (bytes.isEmpty()) return true;

  const auto *before = bytes.constData();
  auto *writable = bytes.data();  // detaches when shared
  const bool in_place = writable == before;

  SecureWipeMemory(writable, static_cast<size_t>(bytes.size()));
  return in_place;
}

/**
 * @brief Overwrite @p str's characters, then clear it.
 *
 * Honest about what this achieves. QString is implicitly shared, and data()
 * detaches, so on a shared string this wipes a fresh private copy while the
 * secret stays behind in the share it came from. The hand written
 * `fill('X'); clear();` pattern this replaces had the same hole and reported
 * nothing; the return value here says which of the two actually happened, so a
 * caller can react and a test can pin it.
 *
 * Prefer GFBuffer for anything that must genuinely be erasable: it owns its
 * storage and wipes through every share.
 *
 * @param str string to wipe, left empty either way
 * @return true when the characters were overwritten where they lay
 */
inline auto WipeString(QString &str) -> bool {
  const bool in_place = WipeStringContents(str);
  str.clear();
  return in_place;
}

/**
 * @brief Overwrite @p bytes' contents, then clear it.
 *
 * Same sharing caveat as WipeString().
 *
 * @param bytes byte array to wipe, left empty either way
 * @return true when the bytes were overwritten where they lay
 */
inline auto WipeByteArray(QByteArray &bytes) -> bool {
  const bool in_place = WipeByteArrayContents(bytes);
  bytes.clear();
  return in_place;
}

/**
 * @brief Deleter for SecureUniquePtr — calls the destructor then SMAFree.
 *
 * @tparam T type of the managed object
 */
template <typename T>
struct SecureObjectDeleter {
  void operator()(T *ptr) {
    if (ptr) {
      ptr->~T();
      SMAFree(ptr);
    }
  }
};

// unique_ptr whose deleter calls the destructor then SMAFree.
template <typename T>
using SecureUniquePtr = std::unique_ptr<T, SecureObjectDeleter<T>>;

/**
 * @brief Construct a SecureUniquePtr<T> via placement-new on SMAMalloc memory.
 *
 * Throws std::bad_alloc if allocation fails, or re-throws any constructor
 * exception.
 *
 * @tparam T type to construct
 * @tparam Args constructor argument types
 * @param args arguments forwarded to the T constructor
 * @return SecureUniquePtr owning the new object
 */
template <typename T, typename... Args>
static auto SecureCreateUniqueObject(Args &&...args)
    -> std::unique_ptr<T, SecureObjectDeleter<T>> {
  void *mem = SMAMalloc(sizeof(T));
  if (!mem) throw std::bad_alloc();

  try {
    return std::unique_ptr<T, SecureObjectDeleter<T>>(
        new (mem) T(std::forward<Args>(args)...));
  } catch (...) {
    SMAFree(mem);
    throw;
  }
}

/**
 * @brief Construct a QSharedPointer<T> via placement-new on SMAMalloc memory.
 *
 * The shared pointer's deleter calls the destructor and SMAFree.
 *
 * @tparam T type to construct
 * @tparam Args constructor argument types
 * @param args arguments forwarded to the T constructor
 * @return QSharedPointer owning the new object
 */
template <typename T, typename... Args>
auto SecureCreateSharedObject(Args &&...args) -> QSharedPointer<T> {
  void *mem = SMAMalloc(sizeof(T));
  if (!mem) throw std::bad_alloc();

  try {
    T *obj = new (mem) T(std::forward<Args>(args)...);
    return QSharedPointer<T>(obj, [](T *ptr) noexcept {
      if (ptr) {
        ptr->~T();
        SMAFree(ptr);
      }
    });
  } catch (...) {
    SMAFree(mem);
    throw;
  }
}

/**
 * @brief STL-compatible allocator backed by SMASecMalloc and SMASecFree.
 *
 * Use this for containers holding sensitive data that should be stored in
 * libsodium guarded memory when the application secure level is >= 2.
 *
 * @tparam T element type
 */
template <typename T>
class SMASecAllocator {
 public:
  using value_type = T;

  SMASecAllocator() noexcept = default;
  template <class U>
  explicit SMASecAllocator(const SMASecAllocator<U> &) noexcept {}

  auto allocate(std::size_t n) -> T * {
    void *p = SMASecMalloc(n * sizeof(T));
    if (p == nullptr) throw std::bad_alloc();
    return static_cast<T *>(p);
  }

  void deallocate(T *p, std::size_t /*n*/) noexcept {
    SMASecFree(static_cast<void *>(p));
  }

  // C++17: allocator must be equality comparable
  auto operator==(const SMASecAllocator &) const noexcept -> bool {
    return true;
  }

  auto operator!=(const SMASecAllocator &) const noexcept -> bool {
    return false;
  }
};

};  // namespace GpgFrontend
