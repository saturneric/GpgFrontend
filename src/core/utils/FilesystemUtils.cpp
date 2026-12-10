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

#include "FilesystemUtils.h"

namespace GpgFrontend {

/**
 * @brief
 *
 */
auto GetFileSizeByPath(const QString &path,
                       const QString &filename_pattern) -> int64_t {
  auto dir = QDir(path);
  QFileInfoList const file_list =
      dir.entryInfoList(QStringList{filename_pattern}, QDir::Files);
  qint64 total_size = 0;

  for (const QFileInfo &file_info : file_list) {
    total_size += file_info.size();
  }
  return total_size;
}

/**
 * @brief
 *
 */
auto GetHumanFriendlyFileSize(int64_t size) -> QString {
  auto num = static_cast<double>(size);
  QStringList list;
  list << "KB" << "MB" << "GB" << "TB";

  QStringListIterator i(list);
  QString unit("bytes");

  while (num >= 1024.0 && i.hasNext()) {
    unit = i.next();
    num /= 1024.0;
  }
  return (QString().setNum(num, 'f', 2) + " " + unit);
}

auto IsOSReservedFileName(const QString &name) -> bool {
  static const QSet<QString> kReservedNames = {
      u"CON"_s,  u"PRN"_s,  u"AUX"_s,  u"NUL"_s,  u"COM0"_s, u"COM1"_s,
      u"COM2"_s, u"COM3"_s, u"COM4"_s, u"COM5"_s, u"COM6"_s, u"COM7"_s,
      u"COM8"_s, u"COM9"_s, u"COM¹"_s, u"COM²"_s, u"COM³"_s, u"LPT0"_s,
      u"LPT1"_s, u"LPT2"_s, u"LPT3"_s, u"LPT4"_s, u"LPT5"_s, u"LPT6"_s,
      u"LPT7"_s, u"LPT8"_s, u"LPT9"_s, u"LPT¹"_s, u"LPT²"_s, u"LPT³"_s,
  };

  // Up to the first period, surrounding spaces dropped: Windows reads
  // "NUL.tar.gz" and "NUL " as the NUL device just as much as "NUL".
  const auto stem = name.section(QLatin1Char('.'), 0, 0).trimmed();
  return kReservedNames.contains(stem.toUpper());
}

auto IsWindowsForbiddenFileNameCharacter(QChar ch) -> bool {
  return ch.unicode() < 0x20 || QStringView(u"<>:\"|?*").contains(ch);
}

auto HasWindowsForbiddenFileNameCharacter(const QString &name) -> bool {
  if (std::any_of(name.cbegin(), name.cend(),
                  &IsWindowsForbiddenFileNameCharacter)) {
    return true;
  }
  return name.endsWith(QLatin1Char('.')) || name.endsWith(QLatin1Char(' '));
}

auto IsWindowsUnsafeFileName(const QString &name) -> bool {
  return IsOSReservedFileName(name) ||
         HasWindowsForbiddenFileNameCharacter(name);
}

namespace {

enum class PathPlace : uint8_t { kOUTSIDE, kSAME, kUNDER };

auto PlaceOfPath(const QString &path, const QString &dir) -> PathPlace {
  if (path.isEmpty() || dir.isEmpty()) return PathPlace::kOUTSIDE;
  // Compared after cleaning, segment by segment: "<dir>/../x" is not inside,
  // and neither is "<dir>-other".
  const auto clean_path = QDir::cleanPath(QDir(path).absolutePath());
  const auto clean_dir = QDir::cleanPath(QDir(dir).absolutePath());
  if (clean_path == clean_dir) return PathPlace::kSAME;
  const auto prefix =
      clean_dir.endsWith('/') ? clean_dir : clean_dir + QLatin1Char('/');
  return clean_path.startsWith(prefix) ? PathPlace::kUNDER
                                       : PathPlace::kOUTSIDE;
}

}  // namespace

auto IsPathInsideDirectory(const QString &path, const QString &dir) -> bool {
  return PlaceOfPath(path, dir) != PathPlace::kOUTSIDE;
}

auto IsPathUnderDirectory(const QString &path, const QString &dir) -> bool {
  return PlaceOfPath(path, dir) == PathPlace::kUNDER;
}

}  // namespace GpgFrontend