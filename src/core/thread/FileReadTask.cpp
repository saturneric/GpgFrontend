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

#include "core/thread/FileReadTask.h"

namespace GpgFrontend::Thread {

constexpr qint64 kBufferSize = 8192;

FileReadTask::FileReadTask(QString path)
    : Task("file_read_task"), read_file_path_(std::move(path)) {
  HoldOnLifeCycle(true);
  connect(this, &FileReadTask::SignalFileBytesReadNext, this,
          &FileReadTask::slot_read_bytes);
}

auto FileReadTask::Run() -> int {
  if (!QFileInfo(read_file_path_).isFile()) {
    finish(true);
    return 0;
  }

  target_file_.setFileName(read_file_path_);
  if (!target_file_.open(QIODevice::ReadOnly) || !target_file_.isReadable()) {
    FLOG_W("file not open or not readable");
    finish(false);
    return -1;
  }

  slot_read_bytes();
  return 0;
}

void FileReadTask::slot_read_bytes() {
  if (finished_) return;

  if (target_file_.atEnd()) {
    finish(true);
    return;
  }

  QByteArray read_buffer = target_file_.read(kBufferSize);
  // Not at the end, yet nothing came: the read failed.
  if (read_buffer.isEmpty()) {
    LOG_W() << "file read failed:" << target_file_.errorString();
    finish(false);
    return;
  }

  emit SignalFileBytesRead(std::move(read_buffer));
}

void FileReadTask::finish(bool ok) {
  if (finished_) return;
  finished_ = true;

  if (target_file_.isOpen()) target_file_.close();
  if (ok) {
    emit SignalFileBytesReadEnd();
  } else {
    emit SignalFileReadFailed();
  }
  emit SignalTaskShouldEnd(ok ? 0 : -1);
}

FileReadTask::~FileReadTask() {
  if (target_file_.isOpen()) target_file_.close();
}

}  // namespace GpgFrontend::Thread
