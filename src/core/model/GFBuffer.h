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

#include <optional>

#include "core/utils/MemoryUtils.h"

namespace GpgFrontend {

class GF_CORE_EXPORT GFBuffer {
 public:
  GFBuffer();

  explicit GFBuffer(size_t size);

  explicit GFBuffer(const QByteArray& buffer);

  explicit GFBuffer(const QString& str);

  explicit GFBuffer(const char* str);

  explicit GFBuffer(const char* buf, size_t size);

  ~GFBuffer();

  GFBuffer(const GFBuffer& other);

  auto operator=(const GFBuffer& other) -> GFBuffer&;

  GFBuffer(GFBuffer&& other) noexcept;

  auto operator=(GFBuffer&& other) noexcept -> GFBuffer&;

  auto operator==(const GFBuffer& o) const -> bool;

  auto operator!=(const GFBuffer& o) const -> bool;

  auto operator==(const char* str) const -> bool;

  auto operator!=(const char* str) const -> bool;

  auto operator<(const GFBuffer& other) const -> bool;

  [[nodiscard]] auto Data() -> char*;

  [[nodiscard]] auto Data() const -> const char*;

  void Resize(ssize_t size);

  [[nodiscard]] auto Size() const -> size_t;

  [[nodiscard]] auto Empty() const -> bool;

  void Append(const GFBuffer&);

  void Append(const char*, ssize_t);

  void Combine(const std::initializer_list<GFBuffer>& buffers);

  [[nodiscard]] auto ConvertToQByteArray() const -> QByteArray;

  [[nodiscard]] auto ConvertToQString() const -> QString;

  [[nodiscard]] auto Mid(ssize_t pos, ssize_t len) const -> GFBuffer;

  [[nodiscard]] auto Left(ssize_t len) const -> GFBuffer;

  [[nodiscard]] auto Right(ssize_t len) const -> GFBuffer;

  /**
   * @brief A copy with storage of its own, not a share of this one.
   *
   * Zeroize() wipes through every share, so code that will wipe what it
   * holds, or hands bytes to code that will, takes a detached copy first.
   */
  [[nodiscard]] auto Detached() const -> GFBuffer;

  /**
   * @brief Wipe the buffer contents in place.
   *
   * Deliberately does NOT detach: this is a security primitive meaning "erase
   * this secret from memory now", so it wipes through every share of the same
   * storage. Detaching would wipe a fresh private copy and leave the original
   * secret sitting in memory.
   */
  void Zeroize();

 private:
  struct Impl;

  // std::shared_ptr rather than QSharedPointer: copy-on-write needs to know
  // whether the storage is shared, and QSharedPointer exposes no refcount
  // accessor. Private to GFBuffer, so the choice is not observable outside.
  std::shared_ptr<Impl> impl_;

  /**
   * @brief Give this buffer private storage before mutating it.
   *
   * Copies are cheap and shared (see the copy constructor); mutators call this
   * first so a write through one handle can never be seen through another.
   * No-op when the storage is already unshared.
   */
  void detach();

  /**
   * @brief Allocate fresh secure storage holding a copy of this buffer.
   */
  [[nodiscard]] auto cloned_impl() const -> std::shared_ptr<Impl>;
};

using GFBufferOrNone = std::optional<GFBuffer>;

}  // namespace GpgFrontend