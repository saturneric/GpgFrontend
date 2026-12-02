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

namespace GpgFrontend {

/**
 * @brief Builds Qt logging filter rules string based on the given log level,
 * suppressing all log categories below the specified threshold.
 *
 * @param level log level threshold as integer
 * @return QString filter rules string for QLoggingCategory
 */
auto GF_CORE_EXPORT BuildQtLoggingFilterRules(int level) -> QString;

/// @brief Log severity, as the host resolves it.
///
/// `kTRACE` is -1 rather than 0, and the rest keep the values they have always
/// had, because an unset `advanced/log_level` setting reads back as 0 and the
/// resolution path depends on that meaning `kDEBUG` (see
/// BootContext::LoadEnvProperties()).
/// Renumbering to make room below would silently change what every existing
/// profile resolves to. A signed type is the price, and it is a small one.
enum class GFLogLevel : int8_t {
  kTRACE = -1,
  kDEBUG = 0,
  kINFO = 1,
  kWARNING = 2,
  kCRITICAL = 3,
  kFATAL = 4
};

/**
 * @brief Read a log level name.
 *
 * Pure, so that the command line can take part in the same layered resolution
 * as every other knob instead of being applied once and then overwritten by
 * whatever the settings happened to say.
 *
 * @param level name: trace, debug, info, warn, error, or none
 * @return the GFLogLevel as an int, or nothing when the name is unusable
 */
auto GF_CORE_EXPORT ParseLogLevelName(const QString& level)
    -> std::optional<int>;

/**
 * @brief Represents a single log entry with metadata such as timestamp,
 * severity type, source file, and message content.
 */
struct GFLogEntry {
  QDateTime timestamp;
  QtMsgType type;
  QString category;
  QString file;
  int line = 0;
  QString function;
  QString formatted_message;
  QString raw_message;
};

class GFLogRingBuffer {
 public:
  /**
   * @brief Construct a new GFLogRingBuffer object
   *
   * @param capacity maximum number of log entries the buffer can hold
   */
  explicit GFLogRingBuffer(int capacity = 1024)
      : capacity_(capacity), buffer_(capacity) {}

  /**
   * @brief Appends a log entry to the ring buffer, overwriting the oldest
   * entry when the buffer is full.
   *
   * @param entry log entry to store
   */
  void Push(GFLogEntry entry);

  /**
   * @brief Returns a chronological snapshot of all entries currently stored
   * in the buffer.
   *
   * @return QList<GFLogEntry> ordered copy of buffered log entries
   */
  auto Snapshot() const -> QList<GFLogEntry>;

  /**
   * @brief Returns the current number of entries in the buffer.
   *
   * @return int number of buffered entries
   */
  auto Size() const -> int;

  /**
   * @brief Returns the maximum capacity of the ring buffer.
   *
   * @return int max entries the buffer can hold
   */
  auto Capacity() const -> int;

 private:
  int capacity_ = 0;
  mutable QMutex mutex_;
  QList<GFLogEntry> buffer_;
  int write_index_ = 0;
  int size_ = 0;
  bool full_ = false;
};

class GF_CORE_EXPORT GFLogManager {
 public:
  /**
   * @brief Returns the singleton instance of the log manager.
   *
   * @return GFLogManager& reference to the singleton instance
   */
  static auto Instance() -> GFLogManager&;

  ~GFLogManager();

  /**
   * @brief Initializes the internal ring buffer with the specified capacity.
   *
   * @param capacity maximum number of log entries to buffer
   */
  void InitRingBuffer(int capacity);

  /**
   * @brief Enables rotating file logging into the given directory.
   *
   * Writes every already-buffered and subsequent log entry to
   * "gpgfrontend.log" inside @p log_dir, rotating to "gpgfrontend.<n>.log" once
   * the active file exceeds @p max_file_bytes and keeping at most @p max_files
   * rotated backups. Each entry is flushed immediately, so a hang or crash
   * still leaves the most recent line on disk -- which is what makes a stuck
   * startup diagnosable after the fact.
   *
   * Safe to call once the log directory exists (the settings station creates
   * it on first access). Calling it again is a no-op while a file is already
   * open. If the file cannot be opened, file logging is silently disabled and
   * the ring buffer / stderr sinks keep working.
   *
   * @param log_dir directory that will hold the log files
   * @param max_file_bytes size threshold that triggers rotation
   * @param max_files maximum number of rotated backups to keep
   */
  void InitFileLogger(const QString& log_dir,
                      qint64 max_file_bytes = 5LL * 1024 * 1024,
                      int max_files = 5);

  /**
   * @brief Stops file logging and closes the active log file, if any.
   *
   * The ring buffer and stderr sinks are unaffected. Used to release the file
   * handle (e.g. when the user disables file logging) and to reset state in
   * tests. After this, InitFileLogger() can be called again.
   */
  void StopFileLogger();

  /**
   * @brief Path of the log file currently open, if any.
   *
   * Empty whenever nothing is being written to a file, so that "no file
   * logging" and "a file this caller does not care about" are one answer
   * rather than two.
   *
   * Asked by whoever is about to destroy a directory: this process holds the
   * file open, and on Windows an open file cannot be deleted -- nor can the
   * directory holding it. A session that logged into its own storage could not
   * be cleaned up until the handle was released.
   *
   * @return absolute path of the active log file, or empty
   */
  [[nodiscard]] auto FileLoggerPath() const -> QString;

  /**
   * @brief Thread-safe push of a log entry into the ring buffer.
   *
   * @param entry log entry to store
   */
  void Push(const GFLogEntry& entry);

  /**
   * @brief Thread-safe snapshot of all buffered log entries.
   *
   * @return QList<GFLogEntry> ordered copy of buffered log entries
   */
  auto Snapshot() const -> QList<GFLogEntry>;

 private:
  GFLogManager() = default;

  /**
   * @brief Writes a single entry to the active log file and rotates if needed.
   * Caller must hold mutex_.
   */
  void WriteEntryToFileUnlocked(const GFLogEntry& entry);

  /**
   * @brief Rotates the active log file, shifting backups and reopening fresh.
   * Caller must hold mutex_.
   */
  void RotateUnlocked();

  mutable QMutex mutex_;
  std::unique_ptr<GFLogRingBuffer> ring_buffer_;

  // file logging sink; nullptr until InitFileLogger() succeeds. log_file_ is
  // declared before log_stream_ so the stream (which flushes on destruction)
  // is torn down before the file it writes to is closed.
  std::unique_ptr<QFile> log_file_;
  std::unique_ptr<QTextStream> log_stream_;
  QString log_file_path_;
  qint64 max_file_bytes_ = 0;
  int max_files_ = 0;
};

}  // namespace GpgFrontend
