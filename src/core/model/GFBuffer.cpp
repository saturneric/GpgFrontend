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

#include "GFBuffer.h"

#include <sodium.h>

#include <cstddef>
#include <cstring>

namespace GpgFrontend {

struct GFBuffer::Impl {
  void* sec_ptr_ = nullptr;
  size_t sec_size_ = 0;

  explicit Impl() = default;

  explicit Impl(size_t size) {
    if (size != 0) {
      sec_ptr_ = SMASecMalloc(size);
      sec_size_ = size;
    }
  }

  ~Impl() {
    // SMASecFree wipes what it releases, at every secure level. impl_ is a
    // shared_ptr, so this runs only once the last copy-on-write share is gone.
    if (sec_ptr_ != nullptr) {
      SMASecFree(sec_ptr_);
      sec_ptr_ = nullptr;
    }
    sec_size_ = 0;
  }

  Impl(const Impl&) = delete;

  auto operator=(const Impl&) -> Impl& = delete;

  Impl(Impl&& other) noexcept
      : sec_ptr_(other.sec_ptr_), sec_size_(other.sec_size_) {
    other.sec_ptr_ = nullptr;
    other.sec_size_ = 0;
  }

  auto operator=(Impl&& other) noexcept -> Impl& {
    if (this != &other) {
      if (sec_ptr_ != nullptr) SMASecFree(sec_ptr_);
      sec_ptr_ = other.sec_ptr_;
      sec_size_ = other.sec_size_;
      other.sec_ptr_ = nullptr;
      other.sec_size_ = 0;
    }
    return *this;
  }
};

GFBuffer::GFBuffer() : impl_(SecureCreateUniqueObject<Impl>()) {}

GFBuffer::GFBuffer(size_t size) : impl_(SecureCreateUniqueObject<Impl>(size)) {}

GFBuffer::~GFBuffer() = default;

GFBuffer::GFBuffer(const QByteArray& buffer)
    : impl_(SecureCreateUniqueObject<Impl>(buffer.size())) {
  if (impl_->sec_size_ > 0) {
    std::memcpy(impl_->sec_ptr_, buffer.constData(), impl_->sec_size_);
  }
}

GFBuffer::GFBuffer(const QString& str) {
  auto b = str.toUtf8();
  impl_ = SecureCreateUniqueObject<Impl>(b.size());
  if (impl_->sec_size_ == 0) return;
  std::memcpy(impl_->sec_ptr_, b.constData(), impl_->sec_size_);
  // The text is often a secret, and this copy of it is ours alone: callers
  // need not convert and wipe by hand.
  sodium_memzero(b.data(), b.size());
}

// The text runs to its terminator, however long: a cap here would cut an
// engine's armored output short without a word.
GFBuffer::GFBuffer(const char* str)
    : impl_(SecureCreateUniqueObject<Impl>((str != nullptr) ? std::strlen(str)
                                                            : 0)) {
  if ((str != nullptr) && impl_->sec_size_ > 0) {
    std::memcpy(impl_->sec_ptr_, str, impl_->sec_size_);
  }
}

GFBuffer::GFBuffer(const char* buf, size_t size)
    : impl_(SecureCreateUniqueObject<Impl>((buf != nullptr) ? size : 0)) {
  if ((buf != nullptr) && impl_->sec_size_ > 0) {
    std::memcpy(impl_->sec_ptr_, buf, impl_->sec_size_);
  }
}

auto GFBuffer::operator==(const GFBuffer& o) const -> bool {
  return Size() == o.Size() &&
         (Size() == 0 || std::memcmp(Data(), o.Data(), Size()) == 0);
}

auto GFBuffer::cloned_impl() const -> std::shared_ptr<Impl> {
  if (!impl_ || impl_->sec_ptr_ == nullptr || impl_->sec_size_ == 0) {
    return SecureCreateUniqueObject<Impl>();
  }

  auto fresh = SecureCreateUniqueObject<Impl>(impl_->sec_size_);
  std::memcpy(fresh->sec_ptr_, impl_->sec_ptr_, impl_->sec_size_);
  return fresh;
}

auto GFBuffer::Detached() const -> GFBuffer {
  GFBuffer copy;
  copy.impl_ = cloned_impl();
  return copy;
}

void GFBuffer::detach() {
  // A moved-from buffer has no storage at all; it gets empty storage of its
  // own before anything writes to it.
  if (!impl_) {
    impl_ = SecureCreateUniqueObject<Impl>();
    return;
  }
  if (impl_.use_count() <= 1) return;
  impl_ = cloned_impl();
}

auto GFBuffer::Data() -> char* {
  // hands out a writable pointer, so the storage must be ours alone first.
  detach();
  return static_cast<char*>(impl_->sec_ptr_);
}

auto GFBuffer::Data() const -> const char* {
  return impl_ ? static_cast<const char*>(impl_->sec_ptr_) : nullptr;
}

void GFBuffer::Resize(ssize_t size) {
  if (size < 0) {
    LOG_W() << "ignoring a negative GFBuffer size:" << size;
    return;
  }

  detach();

  if (size == 0) {
    if (impl_->sec_ptr_ != nullptr) SMASecFree(impl_->sec_ptr_);

    impl_->sec_ptr_ = nullptr;
    impl_->sec_size_ = 0;
    return;
  }

  // SMASecRealloc never grows a secret in place: it moves the contents and
  // wipes the block it leaves behind.
  impl_->sec_ptr_ = SMASecRealloc(impl_->sec_ptr_, size);
  impl_->sec_size_ = size;
}

auto GFBuffer::Size() const -> size_t { return impl_ ? impl_->sec_size_ : 0; }

auto GFBuffer::ConvertToQByteArray() const -> QByteArray {
  if (!impl_ || impl_->sec_ptr_ == nullptr) return {};
  return QByteArray{static_cast<const char*>(impl_->sec_ptr_),
                    static_cast<qsizetype>(impl_->sec_size_)};
}

auto GFBuffer::Empty() const -> bool { return Size() == 0; }

void GFBuffer::Append(const GFBuffer& o) {
  if (o.Empty()) return;
  Combine({o});
}

void GFBuffer::Append(const char* buffer, ssize_t size) {
  if (buffer == nullptr || size <= 0) return;

  // build into fresh storage rather than resizing in place: `buffer` may point
  // into our own allocation, which a realloc would invalidate mid-copy.
  const auto old_size = Size();
  auto merged =
      SecureCreateUniqueObject<Impl>(old_size + static_cast<size_t>(size));

  if (old_size > 0) {
    memcpy(merged->sec_ptr_, impl_->sec_ptr_, old_size);
  }
  memcpy(static_cast<char*>(merged->sec_ptr_) + old_size, buffer, size);

  impl_ = std::move(merged);
}

auto GFBuffer::Left(ssize_t len) const -> GFBuffer {
  if (len <= 0 || Empty()) return {};

  len = std::min(len, static_cast<ssize_t>(impl_->sec_size_));
  auto ret = GFBuffer(len);
  memcpy(ret.impl_->sec_ptr_, impl_->sec_ptr_, len);
  return ret;
}

auto GFBuffer::Mid(ssize_t pos, ssize_t len) const -> GFBuffer {
  if (pos < 0 || len <= 0 || pos >= static_cast<ssize_t>(Size())) {
    return {};
  }

  len = std::min(len, static_cast<ssize_t>(impl_->sec_size_ - pos));
  auto ret = GFBuffer(len);
  memcpy(ret.impl_->sec_ptr_,
         reinterpret_cast<void*>(static_cast<char*>(impl_->sec_ptr_) + pos),
         len);
  return ret;
}

auto GFBuffer::Right(ssize_t len) const -> GFBuffer {
  if (len <= 0 || Empty()) return {};

  len = std::min(len, static_cast<ssize_t>(impl_->sec_size_));
  auto ret = GFBuffer(len);
  memcpy(ret.impl_->sec_ptr_,
         reinterpret_cast<void*>(static_cast<char*>(impl_->sec_ptr_) +
                                 impl_->sec_size_ - len),
         len);
  return ret;
}

void GFBuffer::Zeroize() {
  if (impl_ && (impl_->sec_ptr_ != nullptr) && impl_->sec_size_ > 0) {
    sodium_memzero(impl_->sec_ptr_, impl_->sec_size_);
  }
}

auto GFBuffer::ConvertToQString() const -> QString {
  if (!impl_ || impl_->sec_ptr_ == nullptr) return {};
  return QString::fromUtf8(static_cast<const char*>(impl_->sec_ptr_),
                           static_cast<qsizetype>(impl_->sec_size_));
}

auto GFBuffer::operator==(const char* str) const -> bool {
  if (str == nullptr) return Size() == 0;
  return Size() == std::strlen(str) &&
         (Size() == 0 || std::memcmp(Data(), str, Size()) == 0);
}

auto GFBuffer::operator!=(const char* str) const -> bool {
  return !(*this == str);
}

auto GFBuffer::operator<(const GFBuffer& other) const -> bool {
  const auto min_len = std::min(Size(), other.Size());
  if (min_len > 0) {
    const int cmp = std::memcmp(Data(), other.Data(), min_len);
    if (cmp != 0) return cmp < 0;
  }
  return Size() < other.Size();
}

auto GFBuffer::operator!=(const GFBuffer& o) const -> bool {
  return !(*this == o);
}

GFBuffer::GFBuffer(GFBuffer&& other) noexcept : impl_(std::move(other.impl_)) {}

auto GFBuffer::operator=(GFBuffer&& other) noexcept -> GFBuffer& {
  if (this != &other) {
    impl_ = std::move(other.impl_);
  }
  return *this;
}

GFBuffer::GFBuffer(const GFBuffer& other) = default;

auto GFBuffer::operator=(const GFBuffer& other) -> GFBuffer& = default;

void GFBuffer::Combine(const std::initializer_list<GFBuffer>& buffers) {
  size_t total_new_data = 0;
  for (const auto& b : buffers) {
    if (!b.Empty()) total_new_data += b.impl_->sec_size_;
  }
  if (total_new_data == 0) return;

  // build into fresh storage rather than resizing in place. any element of
  // `buffers` may be *this or share our storage (a.Append(a), a.Combine({a})),
  // and reallocating first would leave those sources dangling or resized
  // out from under the copy.
  const auto old_size = Size();
  auto merged = SecureCreateUniqueObject<Impl>(old_size + total_new_data);

  if (old_size > 0) {
    memcpy(merged->sec_ptr_, impl_->sec_ptr_, old_size);
  }

  auto offset = old_size;
  for (const auto& b : buffers) {
    if (!b.Empty()) {
      memcpy(static_cast<char*>(merged->sec_ptr_) + offset, b.impl_->sec_ptr_,
             b.impl_->sec_size_);
      offset += b.impl_->sec_size_;
    }
  }

  impl_ = std::move(merged);
}
}  // namespace GpgFrontend