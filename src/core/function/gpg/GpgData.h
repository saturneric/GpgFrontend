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

#include <gpgme.h>

#include "core/model/GFBuffer.h"
#include "core/typedef/CoreTypedef.h"
#include "core/typedef/GpgErrorTypedef.h"

namespace GpgFrontend {

class GFDataExchanger;

/**
 * @brief
 *
 */
class GF_CORE_EXPORT GpgData {
 public:
  /**
   * @brief Construct a new Gpg Data object
   *
   */
  GpgData();

  /**
   * @brief Construct a new Gpg Data object
   *
   * @param buffer
   * @param size
   * @param copy
   */
  GpgData(const void* buffer, size_t size, bool copy = true);

  /**
   * @brief Construct a new Gpg Data object
   *
   * @param fd
   */
  explicit GpgData(int fd);

  /**
   * @brief Construct a new Gpg Data object
   *
   * @param fd
   */
  explicit GpgData(QSharedPointer<GFDataExchanger>);

  /**
   * @brief Construct a new Gpg Data object
   *
   * @param path
   */
  explicit GpgData(const QString& path, bool read);

  /**
   * @brief Construct a new Gpg Data object
   *
   */
  explicit GpgData(const GFBuffer& buffer);

  /// Selects the constructor below.
  struct Discard {};

  /**
   * @brief An output that takes every byte written to it and keeps none, for
   * output an operation has to produce that nobody reads.
   */
  explicit GpgData(Discard);

  /**
   * @brief Destroy the Gpg Data object
   *
   */
  ~GpgData();

  /**
   * @brief
   *
   * @return gpgme_data_t
   */
  operator gpgme_data_t();

  /**
   * @brief Everything gpgme wrote into this object, from the start.
   *
   * Empty, not truncated, when it cannot be read back in full.
   *
   * @return the bytes
   */
  auto Read2GFBuffer() -> GFBuffer;

  /**
   * @brief Why this object could not be set up, or GPG_ERR_NO_ERROR.
   *
   * One that failed holds no gpgme data, so an operation handed it fails
   * instead of reading from or writing to nothing -- a file that could not be
   * opened used to reach gpgme as a NULL stream. This says why, which the
   * operation's own error cannot.
   */
  [[nodiscard]] auto Error() const -> GpgError;

  /**
   * @brief Push what was written to a file opened for writing out to it.
   *
   * gpg's output reaches the file through a stdio buffer, and the last of it
   * is written only when the stream is flushed. A full disk is reported there
   * and nowhere else, so an operation that did not ask reported a truncated
   * output file as a success. Every other kind of data has nothing to flush.
   *
   * @return GPG_ERR_NO_ERROR, or why the file could not be written in full
   */
  [[nodiscard]] auto FlushWrites() -> GpgError;

 private:
  /// Keeps @p data when @p err is a success, and records @p err otherwise.
  void Adopt(GpgError err, gpgme_data_t data);

  /**
   * @brief
   *
   */
  struct DataRefDeleter {
    void operator()(gpgme_data_t _data) {
      if (_data != nullptr) gpgme_data_release(_data);
    }
  };

  GFBuffer cached_buffer_;

  std::unique_ptr<struct gpgme_data, DataRefDeleter> data_ref_ = nullptr;  ///<
  FILE* fp_ = nullptr;
  bool fp_writes_ = false;
  int fd_ = -1;
  GpgError error_ = GPG_ERR_NO_ERROR;

  struct gpgme_data_cbs data_cbs_;
  QSharedPointer<GFDataExchanger> data_ex_;
};

}  // namespace GpgFrontend
