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

#include "shot/ScreenshotCapture.h"

#include <QApplication>
#include <QDialog>
#include <QJsonArray>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QWindow>
#include <array>
#include <cmath>
#include <cstring>

namespace GpgFrontend::Screenshot {

namespace {

auto RectJson(const QRect& r) -> QJsonArray {
  return QJsonArray{r.x(), r.y(), r.width(), r.height()};
}

auto ToImage(const QPixmap& pixmap) -> QImage {
  auto image = pixmap.toImage().convertToFormat(QImage::Format_ARGB32);
  image.setDevicePixelRatio(pixmap.devicePixelRatio());
  return image;
}

/// Where @p highlight is, in logical coordinates relative to @p origin.
auto HighlightLogicalRect(const Highlight& highlight, const QPoint& origin)
    -> QRect {
  const auto local = highlight.local_rect.value_or(
      QRect(QPoint(0, 0), highlight.widget->size()));
  return {highlight.widget->mapToGlobal(local.topLeft()) - origin,
          local.size()};
}

void PlaceHighlights(Capture& capture, const QList<Highlight>& highlights) {
  const auto image_pixels = capture.image.size();
  for (const auto& h : highlights) {
    if (h.widget.isNull() || !h.widget->isVisible()) {
      capture.missing.append(h.name);
      continue;
    }
    const auto placed = MapToImage(HighlightLogicalRect(h, capture.origin),
                                   capture.dpr, image_pixels);
    if (!placed) {
      capture.missing.append(h.name);
      continue;
    }
    capture.widgets.insert(h.name, *placed);
  }
}

// Windows 11: icon and title on the left, caption buttons on the right.
constexpr int kWinCaptionHeight = 32;
constexpr int kWinButtonWidth = 46;
constexpr int kWinGlyph = 10;
constexpr int kWinIcon = 16;
constexpr int kWinInset = 12;

// macOS: the three traffic lights on the left, the title centred.
constexpr int kMacCaptionHeight = 28;
constexpr int kMacLight = 12;
constexpr int kMacLightPitch = 20;
constexpr int kMacLightLeft = 8;
constexpr int kMacTitlePixels = 13;

// GNOME (libadwaita): a header bar with a bold centred title and the
// default button layout, a round close button alone on the right. Kept
// lower than libadwaita's 46 px, so the window, not its frame, fills the
// picture.
constexpr int kGnomeCaptionHeight = 38;
constexpr int kGnomeButton = 24;
constexpr int kGnomeButtonMargin = 7;
constexpr qreal kGnomeGlyph = 7.0;
constexpr int kGnomeTitlePixels = 14;

auto CaptionTitle(const QWidget* window) -> QString {
  const auto title = window->windowTitle();
  return title.isEmpty() ? QGuiApplication::applicationDisplayName() : title;
}

/// Dialogs get a close button only, as their native frame does.
auto HasMinMaxButtons(const QWidget* window) -> bool {
  const auto flags = window->windowFlags();
  if (flags & (Qt::WindowMinimizeButtonHint | Qt::WindowMaximizeButtonHint)) {
    return true;
  }
  return window->windowType() != Qt::Dialog &&
         qobject_cast<const QDialog*>(window) == nullptr;
}

auto IsDarkPalette(const QPalette& palette) -> bool {
  return palette.color(QPalette::Window).lightness() < 128;
}

/// @p color at @p alpha (0..255) over the palette's window colour.
auto Tint(const QPalette& palette, const QColor& color, int alpha) -> QColor {
  const auto base = palette.color(QPalette::Window);
  const auto mix = [alpha](int over, int under) {
    return ((over * alpha) + (under * (255 - alpha))) / 255;
  };
  return {mix(color.red(), base.red()), mix(color.green(), base.green()),
          mix(color.blue(), base.blue())};
}

/// A one pixel line along the bottom edge, between title bar and content.
void DrawSeparator(QPainter& painter, const QPalette& palette, int width,
                   int height) {
  painter.fillRect(QRectF(0, height - 1, width, 1),
                   Tint(palette, Qt::black, IsDarkPalette(palette) ? 160 : 28));
}

void DrawWindows11(QPainter& painter, const QWidget* window, int width) {
  const auto palette = window->palette();
  const auto icon = window->windowIcon().isNull() ? QApplication::windowIcon()
                                                  : window->windowIcon();
  const QRect icon_rect(kWinInset, (kWinCaptionHeight - kWinIcon) / 2, kWinIcon,
                        kWinIcon);
  if (!icon.isNull()) icon.paint(&painter, icon_rect);

  const auto buttons = HasMinMaxButtons(window) ? 3 : 1;
  const auto buttons_left = width - (buttons * kWinButtonWidth);

  auto font = QApplication::font();
  font.setPixelSize(12);
  painter.setFont(font);
  painter.setPen(palette.color(QPalette::WindowText));
  const QRect title_rect(icon_rect.right() + 1 + kWinInset, 0,
                         buttons_left - icon_rect.right() - kWinInset * 2,
                         kWinCaptionHeight);
  painter.drawText(
      title_rect, Qt::AlignLeft | Qt::AlignVCenter,
      painter.fontMetrics().elidedText(CaptionTitle(window), Qt::ElideRight,
                                       title_rect.width()));

  // One glyph per button, centred in it: minimise, maximise, close.
  QPen pen(palette.color(QPalette::WindowText));
  pen.setWidthF(1.0);
  pen.setCapStyle(Qt::FlatCap);
  painter.setPen(pen);
  const auto glyph_at = [&](int index) {
    const auto left = buttons_left + (index * kWinButtonWidth) +
                      ((kWinButtonWidth - kWinGlyph) / 2);
    return QRectF(left, (kWinCaptionHeight - kWinGlyph) / 2.0, kWinGlyph,
                  kWinGlyph);
  };
  if (buttons == 3) {
    const auto min = glyph_at(0);
    painter.drawLine(
        QLineF(min.left(), min.center().y(), min.right(), min.center().y()));
    painter.drawRect(glyph_at(1).adjusted(0.5, 0.5, -0.5, -0.5));
  }
  const auto close = glyph_at(buttons - 1);
  painter.setRenderHint(QPainter::Antialiasing);
  painter.drawLine(close.topLeft(), close.bottomRight());
  painter.drawLine(close.topRight(), close.bottomLeft());
}

void DrawMacOS(QPainter& painter, const QWidget* window, int width) {
  const auto palette = window->palette();
  const bool dark = IsDarkPalette(palette);
  DrawSeparator(painter, palette, width, kMacCaptionHeight);

  // Close, minimise, zoom. A dialog's last two are there but disabled.
  struct Light {
    QColor fill;
    QColor rim;
  };
  const std::array<Light, 3> active{
      {{QColor(0xFF, 0x5F, 0x57), QColor(0xE0, 0x44, 0x3E)},
       {QColor(0xFE, 0xBC, 0x2E), QColor(0xDE, 0xA1, 0x23)},
       {QColor(0x28, 0xC8, 0x40), QColor(0x1A, 0xAB, 0x29)}}};
  const Light disabled{Tint(palette, dark ? Qt::white : Qt::black, 40),
                       Tint(palette, dark ? Qt::white : Qt::black, 56)};
  const bool min_max = HasMinMaxButtons(window);

  painter.setRenderHint(QPainter::Antialiasing);
  for (int i = 0; i < 3; ++i) {
    const auto& light = (i == 0 || min_max) ? active.at(i) : disabled;
    const QRectF circle(kMacLightLeft + (i * kMacLightPitch),
                        (kMacCaptionHeight - kMacLight) / 2.0, kMacLight,
                        kMacLight);
    painter.setPen(QPen(light.rim, 0.5));
    painter.setBrush(light.fill);
    painter.drawEllipse(circle.adjusted(0.25, 0.25, -0.25, -0.25));
  }
  painter.setBrush(Qt::NoBrush);

  auto font = QApplication::font();
  font.setPixelSize(kMacTitlePixels);
  font.setWeight(QFont::DemiBold);
  painter.setFont(font);
  painter.setPen(palette.color(QPalette::WindowText));
  // Centred on the window, clear of the lights on either side.
  const auto inset = kMacLightLeft + (3 * kMacLightPitch) + kMacLightLeft;
  const QRect title_rect(inset, 0, width - (2 * inset), kMacCaptionHeight);
  painter.drawText(
      title_rect, Qt::AlignCenter,
      painter.fontMetrics().elidedText(CaptionTitle(window), Qt::ElideRight,
                                       title_rect.width()));
}

void DrawGnome(QPainter& painter, const QWidget* window, int width) {
  const auto palette = window->palette();
  const bool dark = IsDarkPalette(palette);
  DrawSeparator(painter, palette, width, kGnomeCaptionHeight);

  const QRectF button(width - kGnomeButtonMargin - kGnomeButton,
                      (kGnomeCaptionHeight - kGnomeButton) / 2.0, kGnomeButton,
                      kGnomeButton);
  painter.setRenderHint(QPainter::Antialiasing);
  painter.setPen(Qt::NoPen);
  painter.setBrush(Tint(palette, dark ? Qt::white : Qt::black, 26));
  painter.drawEllipse(button);
  painter.setBrush(Qt::NoBrush);

  QPen pen(palette.color(QPalette::WindowText));
  pen.setWidthF(1.5);
  pen.setCapStyle(Qt::RoundCap);
  painter.setPen(pen);
  const auto c = button.center();
  const auto h = kGnomeGlyph / 2;
  painter.drawLine(QPointF(c.x() - h, c.y() - h),
                   QPointF(c.x() + h, c.y() + h));
  painter.drawLine(QPointF(c.x() + h, c.y() - h),
                   QPointF(c.x() - h, c.y() + h));

  auto font = QApplication::font();
  font.setPixelSize(kGnomeTitlePixels);
  font.setWeight(QFont::Bold);
  painter.setFont(font);
  painter.setPen(palette.color(QPalette::WindowText));
  // Centred on the window, as wide as the space left of the button allows
  // on both sides.
  const auto inset = kGnomeButtonMargin + kGnomeButton + kGnomeButtonMargin;
  const QRect title_rect(inset, 0, width - (2 * inset), kGnomeCaptionHeight);
  painter.drawText(
      title_rect, Qt::AlignCenter,
      painter.fontMetrics().elidedText(CaptionTitle(window), Qt::ElideRight,
                                       title_rect.width()));
}

/// Places @p client under a caption for @p window, both at @p dpr.
auto WithCaption(const QWidget* window, const QImage& client,
                 CaptionStyle style) -> QImage {
  const auto dpr = client.devicePixelRatio();
  const auto caption = RenderCaption(window, window->width(), dpr, style);
  const auto caption_height = CaptionHeight(style);
  QImage framed(client.width(), caption.height() + client.height(),
                QImage::Format_ARGB32);
  framed.setDevicePixelRatio(dpr);
  framed.fill(Qt::transparent);
  QPainter painter(&framed);
  painter.drawImage(QPoint(0, 0), caption);
  painter.drawImage(QPoint(0, caption_height), client);
  return framed;
}

}  // namespace

auto CaptionHeight(CaptionStyle style) -> int {
  switch (style) {
    case CaptionStyle::kMACOS:
      return kMacCaptionHeight;
    case CaptionStyle::kGNOME:
      return kGnomeCaptionHeight;
    case CaptionStyle::kWINDOWS11:
    default:
      return kWinCaptionHeight;
  }
}

auto RenderCaption(const QWidget* window, int width, qreal dpr,
                   CaptionStyle style) -> QImage {
  const auto height = CaptionHeight(style);
  QImage image(QSize(width, height) * dpr, QImage::Format_ARGB32);
  image.setDevicePixelRatio(dpr);
  image.fill(window->palette().color(QPalette::Window));

  QPainter painter(&image);
  switch (style) {
    case CaptionStyle::kMACOS:
      DrawMacOS(painter, window, width);
      break;
    case CaptionStyle::kGNOME:
      DrawGnome(painter, window, width);
      break;
    case CaptionStyle::kWINDOWS11:
    default:
      DrawWindows11(painter, window, width);
      break;
  }
  return image;
}

auto CaptureModeName(CaptureMode mode) -> QString {
  switch (mode) {
    case CaptureMode::kDIALOG:
      return u"dialog"_s;
    case CaptureMode::kCOMPOSITE:
      return u"composite"_s;
    case CaptureMode::kWINDOW:
    default:
      return u"window"_s;
  }
}

auto MapToImage(const QRect& logical, qreal dpr, const QSize& image_pixels)
    -> std::optional<PlacedRect> {
  const auto scale = [dpr](int v) {
    return static_cast<int>(std::lround(v * dpr));
  };
  const QRect pixels(scale(logical.x()), scale(logical.y()),
                     scale(logical.width()), scale(logical.height()));
  const QRect bounds(QPoint(0, 0), image_pixels);
  const auto inside = pixels.intersected(bounds);
  if (inside.isEmpty()) return std::nullopt;
  return PlacedRect{inside, inside != pixels};
}

auto CompositeBounds(const QRect& window_global,
                     const QList<QRect>& popups_global) -> QRect {
  auto bounds = window_global;
  for (const auto& popup : popups_global) bounds = bounds.united(popup);
  return bounds;
}

auto CaptureWidget(QWidget* target, CaptureMode mode,
                   const QList<Highlight>& highlights, CaptionStyle caption)
    -> Capture {
  const auto caption_height = CaptionHeight(caption);
  Capture capture;
  capture.mode = mode;
  capture.caption = caption;
  const auto client = ToImage(target->grab());
  capture.dpr = client.devicePixelRatio();
  capture.image = WithCaption(target, client, caption);
  capture.origin =
      target->mapToGlobal(QPoint(0, 0)) - QPoint(0, caption_height);
  const auto caption_pixels =
      static_cast<int>(std::lround(caption_height * capture.dpr));
  capture.layers.append(
      {u"caption"_s, QRect(0, 0, client.width(), caption_pixels)});
  capture.layers.append(
      {u"window"_s, QRect(QPoint(0, caption_pixels), client.size())});
  PlaceHighlights(capture, highlights);
  return capture;
}

auto CaptureComposite(QWidget* window, const QList<QWidget*>& popups,
                      const QList<Highlight>& highlights, CaptionStyle caption)
    -> Capture {
  const auto caption_height = CaptionHeight(caption);
  const auto window_image = ToImage(window->grab());
  const auto dpr = window_image.devicePixelRatio();
  const QRect window_global(window->mapToGlobal(QPoint(0, 0)), window->size());
  const QRect caption_global(
      window_global.topLeft() - QPoint(0, caption_height),
      QSize(window_global.width(), caption_height));

  QList<std::pair<QImage, QRect>> layers;
  QList<QRect> popups_global;
  for (auto* popup : popups) {
    const QRect global(popup->mapToGlobal(QPoint(0, 0)), popup->size());
    layers.append({ToImage(popup->grab()), global});
    popups_global.append(global);
  }
  const auto canvas =
      CompositeBounds(window_global.united(caption_global), popups_global);

  Capture capture;
  capture.mode = CaptureMode::kCOMPOSITE;
  capture.caption = caption;
  capture.dpr = dpr;
  capture.origin = canvas.topLeft();
  capture.image = QImage(canvas.size() * dpr, QImage::Format_ARGB32);
  capture.image.fill(Qt::transparent);
  capture.image.setDevicePixelRatio(dpr);

  {
    QPainter painter(&capture.image);
    painter.drawImage(
        caption_global.topLeft() - canvas.topLeft(),
        RenderCaption(window, window_global.width(), dpr, caption));
    painter.drawImage(window_global.topLeft() - canvas.topLeft(), window_image);
    for (const auto& [image, global] : layers) {
      painter.drawImage(global.topLeft() - canvas.topLeft(), image);
    }
  }

  const auto add_layer = [&](const QString& name, const QRect& global) {
    const auto placed = MapToImage(global.translated(-canvas.topLeft()), dpr,
                                   capture.image.size());
    if (placed) capture.layers.append({name, placed->rect});
  };
  add_layer(u"caption"_s, caption_global);
  add_layer(u"window"_s, window_global);
  for (qsizetype i = 0; i < popups_global.size(); ++i) {
    add_layer(u"popup%1"_s.arg(i + 1), popups_global.at(i));
  }

  PlaceHighlights(capture, highlights);
  return capture;
}

auto SameImage(const QImage& a, const QImage& b) -> bool {
  if (a.size() != b.size()) return false;
  const auto ca = a.convertToFormat(QImage::Format_ARGB32);
  const auto cb = b.convertToFormat(QImage::Format_ARGB32);
  for (int y = 0; y < ca.height(); ++y) {
    if (std::memcmp(ca.constScanLine(y), cb.constScanLine(y),
                    static_cast<size_t>(ca.bytesPerLine())) != 0) {
      return false;
    }
  }
  return true;
}

auto PointerBlocker::eventFilter(QObject* /*watched*/, QEvent* event) -> bool {
  return Blocks(event->type(), event->spontaneous());
}

auto PointerBlocker::Blocks(QEvent::Type type, bool spontaneous) -> bool {
  switch (type) {
    case QEvent::Enter:
    case QEvent::Leave:
    case QEvent::HoverEnter:
    case QEvent::HoverLeave:
    case QEvent::HoverMove:
      return true;
    default:
      break;
  }
  if (!spontaneous) return false;
  switch (type) {
    case QEvent::MouseMove:
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonRelease:
    case QEvent::MouseButtonDblClick:
    case QEvent::Wheel:
      return true;
    default:
      return false;
  }
}

auto WindowSizeUnclamp::eventFilter(QObject* watched, QEvent* event) -> bool {
  if ((event->type() != QEvent::Polish && event->type() != QEvent::Show) ||
      !watched->isWidgetType()) {
    return false;
  }
  auto* widget = static_cast<QWidget*>(watched);
  if (widget->isWindow()) Apply(widget);
  return false;
}

void WindowSizeUnclamp::Apply(QWidget* window) {
  if (window->maximumSize() == QSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX)) {
    window->setMaximumSize(kUnclampedMaximum);
  }
#if defined(Q_OS_MACOS)
  // On the native window, which Qt restyles in place: changing the widget's
  // flags would recreate a window that is being shown. Popups and tooltips
  // are borderless already.
  auto* handle = window->windowHandle();
  if (handle != nullptr && (handle->flags() & Qt::Popup) != Qt::Popup &&
      !handle->flags().testFlag(Qt::FramelessWindowHint)) {
    handle->setFlags(handle->flags() | Qt::FramelessWindowHint);
  }
#endif
}

auto GeometryJson(const Capture& capture, const QString& scenario)
    -> QJsonObject {
  QJsonArray layers;
  for (const auto& layer : capture.layers) {
    layers.append(
        QJsonObject{{"name", layer.name}, {"rect", RectJson(layer.rect)}});
  }

  QJsonObject widgets;
  for (auto it = capture.widgets.cbegin(); it != capture.widgets.cend(); ++it) {
    widgets.insert(it.key(), QJsonObject{{"rect", RectJson(it->rect)},
                                         {"clipped", it->clipped}});
  }

  return QJsonObject{
      {"schema", 1},
      {"scenario", scenario},
      {"capture_mode", CaptureModeName(capture.mode)},
      {"caption", CaptionStyleName(capture.caption)},
      {"dpr", static_cast<int>(std::lround(capture.dpr))},
      {"image_size", QJsonArray{capture.image.width(), capture.image.height()}},
      {"origin", QJsonArray{capture.origin.x(), capture.origin.y()}},
      {"layers", layers},
      {"widgets", widgets},
      {"missing", QJsonArray::fromStringList(capture.missing)},
  };
}

}  // namespace GpgFrontend::Screenshot
