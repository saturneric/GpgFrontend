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

#include "plat/common/PlatformLog.h"

#ifdef Q_OS_ANDROID

#include <android/log.h>

namespace GpgFrontend::Platform {

namespace {

auto AndroidLogPriority(QtMsgType type) -> int {
  switch (type) {
    case QtDebugMsg:
      return ANDROID_LOG_DEBUG;
    case QtInfoMsg:
      return ANDROID_LOG_INFO;
    case QtWarningMsg:
      return ANDROID_LOG_WARN;
    case QtCriticalMsg:
      return ANDROID_LOG_ERROR;
    case QtFatalMsg:
      return ANDROID_LOG_FATAL;
  }
  return ANDROID_LOG_INFO;
}

}  // namespace

void WriteLogLine(QtMsgType type, const char *category, const QString &line) {
  // An application's stdout and stderr go nowhere on Android: logcat is where
  // its messages are read, tagged with their category as Qt's own handler
  // does.
  const QByteArray tag = (category != nullptr && category[0] != '\0')
                             ? QByteArray(category)
                             : QByteArrayLiteral("GpgFrontend");
  __android_log_write(AndroidLogPriority(type), tag.constData(),
                      line.toUtf8().constData());
}

}  // namespace GpgFrontend::Platform

#endif  // Q_OS_ANDROID
