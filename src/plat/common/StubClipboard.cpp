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

#include "plat/common/PlatformClipboard.h"

// Android marks clipboard content as sensitive through its own API
// (AndroidPlatform.cpp). On the desktop there is no such API, only formats the
// clipboard tools agree on, offered beside the text; a tool that knows none
// of them sees an ordinary copy, which still expires.
#if !defined(Q_OS_ANDROID)

#include <QClipboard>
#include <QGuiApplication>
#include <QMimeData>

namespace GpgFrontend {

auto SetSensitiveClipboardText(const QString& text) -> bool {
  auto* clipboard = QGuiApplication::clipboard();
  if (clipboard == nullptr) return false;

  auto* mime = new QMimeData();
  mime->setText(text);
  // KDE's Klipper, and the clipboard managers that follow it, keep a copy
  // marked so out of their history.
  mime->setData(u"x-kde-passwordManagerHint"_s, QByteArray("secret"));
#ifdef Q_OS_WINDOWS
  // Windows' clipboard history and cloud clipboard skip a copy that carries
  // this format, whatever it holds.
  mime->setData(
      u"application/x-qt-windows-mime;value=\"ExcludeClipboardContentFromMonitorProcessing\""_s,
      QByteArray(1, '\0'));
#endif
  clipboard->setMimeData(mime);
  return true;
}

// Nothing here keeps another application's copy from us: the content is
// compared.
auto ProbeSensitiveClipboardText() -> SensitiveCopyState {
  return SensitiveCopyState::kUNKNOWN;
}

}  // namespace GpgFrontend

#endif
