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

#include "core/thread/Task.h"

namespace GpgFrontend::Thread {

/**
 * @brief Reads a file in chunks on a task runner, one chunk per request.
 *
 * Holds its own life cycle: it ends (SignalTaskShouldEnd) after the last
 * chunk, after a failure, or when the reader emits SignalTaskShouldEnd to
 * stop early.
 */
class GF_CORE_EXPORT FileReadTask : public GpgFrontend::Thread::Task {
  Q_OBJECT
 public:
  /**
   * @brief Construct a task to read the file at @p path.
   *
   * @param path absolute or relative path to the file to read
   */
  explicit FileReadTask(QString path);

  ~FileReadTask() override;

  /**
   * @brief Open the file and read the first chunk.
   *
   * A path that is not a file reads as empty: SignalFileBytesReadEnd. A file
   * that cannot be opened emits SignalFileReadFailed. Either way the task
   * then ends.
   *
   * @return 0 when reading started or the path is not a file, -1 when the
   * file could not be opened
   */
  int Run() override;

 signals:
  /**
   * @brief Emitted for each chunk of data read from the file.
   *
   * @param bytes the chunk of bytes read (up to 8192 bytes per emission)
   */
  void SignalFileBytesRead(QByteArray bytes);

  /**
   * @brief Emitted when the entire file has been read or the path is not a
   * file.
   */
  void SignalFileBytesReadEnd();

  /**
   * @brief Emitted instead of SignalFileBytesReadEnd when the file could not
   * be opened or a read failed: what was read so far is not the whole file.
   */
  void SignalFileReadFailed();

  /**
   * @brief Emitted by the reader to ask for the next chunk.
   */
  void SignalFileBytesReadNext();

 private:
  // Absolute path of the file to read.
  QString read_file_path_;
  // File handle kept open across chunk reads.
  QFile target_file_;
  // Set once the end, or a failure, was reported; later requests are ignored.
  bool finished_ = false;

  /**
   * @brief Close the file, report how it ended, and end the task.
   *
   * @param ok whether the whole file was read
   */
  void finish(bool ok);

 private slots:
  /**
   * @brief Read the next chunk and emit SignalFileBytesRead, or finish when
   * the file is at its end or the read failed.
   */
  void slot_read_bytes();
};

}  // namespace GpgFrontend::Thread

namespace GpgFrontend::UI {
// Its old home, kept for the editor that uses it.
using FileReadTask = GpgFrontend::Thread::FileReadTask;
}  // namespace GpgFrontend::UI
