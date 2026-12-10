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

#include "ui/widgets/LinkCard.h"

#include <QDesktopServices>

namespace GpgFrontend::UI {

void OpenExternalUrlWithFallback(QWidget* parent, const QString& url) {
  if (QDesktopServices::openUrl(QUrl(url))) return;

  QApplication::clipboard()->setText(url);
  QMessageBox::information(
      parent, QObject::tr("Open Link"),
      QObject::tr("Could not open a web browser on this system.\n\n"
                  "The link has been copied to your clipboard:\n%1")
          .arg(url));
}

LinkCard::LinkCard(QString url, bool highlighted, QWidget* parent)
    : QFrame(parent),
      url_(std::move(url)),
      highlighted_(highlighted),
      title_label_(new QLabel(this)),
      desc_label_(new QLabel(this)) {
  setFrameShape(QFrame::StyledPanel);
  setCursor(Qt::PointingHandCursor);
  setFocusPolicy(Qt::StrongFocus);
  setToolTip(url_);

  if (highlighted_) {
    // The GitHub star's amber, so it reads as a call to action rather than
    // one more link.
    setObjectName(u"GFStarCard"_s);
    setStyleSheet(
        u"QFrame#GFStarCard {"
        "  border: 1px solid #e3b341;"
        "  border-radius: 8px;"
        "}"_s);
  }

  // Neither label takes the mouse: the card is the one target, and a click on
  // its words opens the same link as a click beside them.
  title_label_->setTextFormat(Qt::RichText);
  title_label_->setWordWrap(true);
  title_label_->setTextInteractionFlags(Qt::NoTextInteraction);

  desc_label_->setTextFormat(Qt::PlainText);
  desc_label_->setWordWrap(true);
  desc_label_->setTextInteractionFlags(Qt::NoTextInteraction);

  auto* layout = new QVBoxLayout(this);
  layout->setContentsMargins(14, 10, 14, 10);
  layout->setSpacing(4);
  layout->addWidget(title_label_);
  layout->addWidget(desc_label_);
}

void LinkCard::SetText(const QString& title, const QString& description) {
  const auto escaped = title.toHtmlEscaped();
  title_label_->setText(
      highlighted_
          ? u"<span style=\"color:#d29922;\">&#9733;</span> <b>%1</b>"_s.arg(
                escaped)
          : u"<a href=\"%1\"><b>%2</b></a>"_s.arg(url_.toHtmlEscaped(),
                                                  escaped));
  desc_label_->setText(description);

  setAccessibleName(title);
  setAccessibleDescription(description);
}

void LinkCard::mouseReleaseEvent(QMouseEvent* event) {
  if (event->button() == Qt::LeftButton &&
      rect().contains(event->position().toPoint())) {
    open_url();
  }
  QFrame::mouseReleaseEvent(event);
}

void LinkCard::keyPressEvent(QKeyEvent* event) {
  switch (event->key()) {
    case Qt::Key_Return:
    case Qt::Key_Enter:
    case Qt::Key_Space:
      open_url();
      return;
    default:
      QFrame::keyPressEvent(event);
  }
}

void LinkCard::paintEvent(QPaintEvent* event) {
  QFrame::paintEvent(event);
  if (!hasFocus()) return;

  // The style's own focus rectangle: a card reached by Tab has to show it.
  QStylePainter painter(this);
  QStyleOptionFocusRect option;
  option.initFrom(this);
  option.rect = contentsRect().adjusted(2, 2, -2, -2);
  painter.drawPrimitive(QStyle::PE_FrameFocusRect, option);
}

void LinkCard::open_url() { OpenExternalUrlWithFallback(window(), url_); }

}  // namespace GpgFrontend::UI
