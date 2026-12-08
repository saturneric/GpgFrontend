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

#include <QImage>
#include <QJsonObject>
#include <QList>
#include <QMap>
#include <QPointer>
#include <QRect>
#include <QString>
#include <QWidget>
#include <optional>

#include "shot/ScreenshotOptions.h"

/**
 * @file ScreenshotCapture.h
 * @brief Turning widgets into an image plus the geometry of what is in it.
 *
 * Nothing is ever read back from the screen. A window is grabbed with
 * QWidget::grab(), and a popup is grabbed the same way and painted onto the
 * window's image, so overlapping windows, compositor shadows and the
 * wallpaper cannot leak into a capture.
 */

namespace GpgFrontend::Screenshot {

/**
 * @brief A widget, or a part of one, whose position the pipeline wants.
 */
struct Highlight {
  QString name;
  QPointer<QWidget> widget;
  std::optional<QRect>
      local_rect;  ///< in widget coordinates; whole widget if unset
};

/**
 * @brief A rect in image pixels, and whether it had to be cut to fit.
 */
struct PlacedRect {
  QRect rect;
  bool clipped = false;
};

struct Layer {
  QString name;
  QRect rect;  ///< image pixels
};

enum class CaptureMode : std::uint8_t { kWINDOW, kDIALOG, kCOMPOSITE };

auto CaptureModeName(CaptureMode mode) -> QString;

struct Capture {
  CaptureMode mode = CaptureMode::kWINDOW;
  CaptionStyle caption = CaptionStyle::kWINDOWS11;
  QImage image;
  qreal dpr = 1.0;
  QPoint origin;  ///< logical global position of the image's top-left
  QList<Layer> layers;
  QMap<QString, PlacedRect> widgets;
  QStringList missing;
};

/**
 * @brief Logical height of the title bar @p style draws above a capture.
 */
auto CaptionHeight(CaptionStyle style) -> int;

/**
 * @brief A title bar for @p window in @p style, @p width logical pixels
 *        wide, with the buttons the window would have there: Windows 11's
 *        icon, title and caption buttons; macOS's traffic lights and
 *        centred title; GNOME's centred bold title and round close button.
 *
 * Drawn, never grabbed: the real frame belongs to the desktop compositor and
 * carries the accent colour, focus state and whatever lies behind it.
 */
auto RenderCaption(const QWidget* window, int width, qreal dpr,
                   CaptionStyle style) -> QImage;

/**
 * @brief Place a rect given in logical coordinates relative to the image
 *        origin into image pixels, cut to the image.
 *
 * @return nullopt when nothing of it is inside the image
 */
auto MapToImage(const QRect& logical, qreal dpr, const QSize& image_pixels)
    -> std::optional<PlacedRect>;

/**
 * @brief The logical canvas a window and its popups share.
 */
auto CompositeBounds(const QRect& window_global,
                     const QList<QRect>& popups_global) -> QRect;

/**
 * @brief Grab @p target alone.
 */
auto CaptureWidget(QWidget* target, CaptureMode mode,
                   const QList<Highlight>& highlights, CaptionStyle caption)
    -> Capture;

/**
 * @brief Grab @p window and each of @p popups and paint them onto one
 *        canvas in that order, each where it is on screen relative to the
 *        window. Outside all of them is transparent.
 */
auto CaptureComposite(QWidget* window, const QList<QWidget*>& popups,
                      const QList<Highlight>& highlights, CaptionStyle caption)
    -> Capture;

auto SameImage(const QImage& a, const QImage& b) -> bool;

/**
 * @brief Keeps the real pointer out of a render.
 *
 * The cursor waits in a screen corner, but a runner's screen is smaller than
 * the windows, so the corner can be inside one and a hover would land in
 * the capture. Scenarios drive the interface with the keyboard and direct
 * calls, so every pointer event the platform delivers (a spontaneous one) is
 * dropped, and so are enter, leave and hover events however they come: Qt
 * makes those from the pointer and sends them as its own, never spontaneous,
 * and a menu's Leave clears the entry a scenario made current. Install it on
 * the application.
 */
class PointerBlocker : public QObject {
 public:
  auto eventFilter(QObject* watched, QEvent* event) -> bool override;

  /// Whether an event of @p type is dropped.
  static auto Blocks(QEvent::Type type, bool spontaneous) -> bool;
};

/**
 * @brief Lets a window grow past the screen.
 *
 * A CI runner's screen is far smaller than a 2x capture. Windows keeps a
 * resizable window no larger than the screen unless the window names a
 * maximum size of its own, which Qt then hands to WM_GETMINMAXINFO, so every
 * window gets an explicit maximum no capture reaches, before it is first
 * shown (Polish) or, for one already on screen, before it is resized. Cocoa
 * fits a titled window's height into the screen when it is ordered front and
 * leaves a borderless one alone, so on macOS every window loses its native
 * frame once it is created (Show comes before it is ordered front); the
 * caption is drawn, never grabbed. Install it on the application.
 */
class WindowSizeUnclamp : public QObject {
 public:
  static constexpr QSize kUnclampedMaximum{8192, 8192};

  auto eventFilter(QObject* watched, QEvent* event) -> bool override;

  /// Only where nothing set a maximum: a window's own limit stays.
  static void Apply(QWidget* window);
};

/**
 * @brief The geometry JSON written next to the PNG, without "env" and
 *        "error", which the caller adds.
 */
auto GeometryJson(const Capture& capture, const QString& scenario)
    -> QJsonObject;

}  // namespace GpgFrontend::Screenshot
