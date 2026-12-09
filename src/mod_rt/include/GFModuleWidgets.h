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

#include <QFontMetrics>
#include <QResizeEvent>
#include <QSize>
#include <QString>
#include <QStyle>
#include <QToolButton>
#include <algorithm>

/**
 * @file GFModuleWidgets.h
 * @brief Small widgets more than one module needs.
 *
 * Header-only, and not part of GFModule.h: it needs QtWidgets, which not
 * every module links. Nothing here has signals or slots of its own, so no
 * class needs Q_OBJECT and none needs moc.
 */

namespace gf::ui {

/**
 * @brief A tool button sized by its full text, drawn with as much of it as
 * fits.
 *
 * The two have to be separated. If the size came from what is drawn, then
 * shortening the text would shrink the button, the layout would hand the
 * reclaimed space to whatever else is in the row, and widening the window
 * afterwards would never give it back: the text would stay shortened for the
 * rest of the session.
 *
 * The tooltip is left to the caller, which often has more to say there than
 * the button does.
 */
class ElidingToolButton : public QToolButton {
 public:
  using QToolButton::QToolButton;

  /// Sets the wording this button stands for, whatever it ends up drawing.
  void SetFullText(const QString& text) {
    if (full_ == text) return;
    full_ = text;
    updateGeometry();
    Fit();
  }

  [[nodiscard]] auto sizeHint() const -> QSize override {
    auto hint = QToolButton::sizeHint();
    if (full_.isEmpty()) return hint;

    // Measured from the full wording rather than from what is currently
    // drawn, which is the whole point of this class.
    const QFontMetrics metrics(font());
    hint.setWidth(hint.width() + metrics.horizontalAdvance(full_) -
                  metrics.horizontalAdvance(text()));
    return hint;
  }

 protected:
  void resizeEvent(QResizeEvent* event) override {
    QToolButton::resizeEvent(event);
    Fit();
  }

 private:
  void Fit() {
    if (full_.isEmpty()) return;

    // The icon, the spacing around it and a menu's arrow are not the text's
    // to use, so they come off the width before anything is measured
    // against it.
    int reserved =
        iconSize().width() +
        (style()->pixelMetric(QStyle::PM_ToolBarItemSpacing, nullptr, this) *
         2);
    if (menu() != nullptr) {
      reserved +=
          style()->pixelMetric(QStyle::PM_MenuButtonIndicator, nullptr, this);
    }

    const QFontMetrics metrics(font());
    const int available = std::max(0, contentsRect().width() - reserved);
    const auto elided = metrics.elidedText(full_, Qt::ElideRight, available);

    // Guarded: setText re-runs the layout, which can resize this button again.
    if (elided != text()) setText(elided);
  }

  QString full_;
};

}  // namespace gf::ui
