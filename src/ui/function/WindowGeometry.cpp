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

#include "ui/function/WindowGeometry.h"

#include "core/model/SettingsObject.h"
#include "ui/struct/settings_object/WindowStateSO.h"

namespace GpgFrontend::UI {

auto ClampRectToAvailableGeometry(QRect rect, const QRect& available) -> QRect {
  const int max_width = static_cast<int>(available.width() * 0.95);
  const int max_height = static_cast<int>(available.height() * 0.95);

  if (rect.width() > max_width) {
    rect.setWidth(max_width);
  }

  if (rect.height() > max_height) {
    rect.setHeight(max_height);
  }

  if (rect.left() < available.left()) {
    rect.moveLeft(available.left());
  }

  if (rect.top() < available.top()) {
    rect.moveTop(available.top());
  }

  if (rect.right() > available.right()) {
    rect.moveRight(available.right());
  }

  if (rect.bottom() > available.bottom()) {
    rect.moveBottom(available.bottom());
  }

  return rect;
}

auto AvailableGeometryOf(QWidget* widget) -> QRect {
  QScreen* screen = nullptr;
  if (widget != nullptr && widget->windowHandle() != nullptr) {
    screen = widget->windowHandle()->screen();
  }
  if (screen == nullptr && widget != nullptr) screen = widget->screen();
  if (screen == nullptr) screen = QGuiApplication::primaryScreen();
  if (screen == nullptr) return {0, 0, 1024, 768};
  return screen->availableGeometry();
}

auto ParentWindowRect(QWidget* parent) -> QRect {
  if (parent == nullptr) return {};
  auto* anchor = parent->window();
  return {anchor->mapToGlobal(QPoint(0, 0)), anchor->size()};
}

auto CenteredWindowRect(QSize size, const QRect& parent, const QRect& available)
    -> QRect {
  if (size.width() <= 0) size.setWidth(100);
  if (size.height() <= 0) size.setHeight(100);

  QRect rect{QPoint{}, size};
  if (parent.isValid()) {
    rect.moveCenter(parent.center());
    rect.translate(24, 24);
  } else {
    rect.moveCenter(available.center());
  }
  return ClampRectToAvailableGeometry(rect, available);
}

auto RestoredWindowRect(QRect saved, const QSize& minimum,
                        const QRect& available) -> QRect {
  saved.setSize(saved.size().expandedTo(minimum));
  return ClampRectToAvailableGeometry(saved, available);
}

auto LoadDialogGeometry(const QString& name) -> std::optional<QRect> {
  if (name.isEmpty()) return std::nullopt;
  SettingsObject state_object(name + "_dialog_state");
  const WindowStateSO state(state_object);
  if (!state.window_save || state.width <= 0 || state.height <= 0) {
    return std::nullopt;
  }
  return QRect{QPoint{state.x, state.y}, QSize(state.width, state.height)};
}

void SaveDialogGeometry(const QString& name, const QRect& rect) {
  if (name.isEmpty()) return;
  SettingsObject state_object(name + "_dialog_state");

  WindowStateSO state;
  state.x = rect.x();
  state.y = rect.y();
  state.width = rect.width();
  state.height = rect.height();
  state.window_save = true;

  state_object.Store(state.Json());
}

}  // namespace GpgFrontend::UI
