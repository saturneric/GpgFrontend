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

#include "ui/function/UIStyle.h"

namespace GpgFrontend::UI {

auto IsDarkPalette(const QPalette& palette) -> bool {
  return palette.color(QPalette::Base).lightness() < 128;
}

namespace {

/// The ordinary text colour mixed @p strength of the way towards the window
/// background. Opaque rather than translucent because a label drawing through
/// rich text drops an alpha channel.
auto MixTextTowardsWindow(const QPalette& palette, double strength) -> QColor {
  const auto text = palette.color(QPalette::WindowText);
  const auto back = palette.color(QPalette::Window);

  const auto mix = [strength](int a, int b) -> int {
    return static_cast<int>((a * strength) + (b * (1 - strength)));
  };
  return {mix(text.red(), back.red()), mix(text.green(), back.green()),
          mix(text.blue(), back.blue())};
}

}  // namespace

auto DarkFusionPalette() -> QPalette {
  QPalette dark_palette;
  dark_palette.setColor(QPalette::Window, QColor(53, 53, 53));
  dark_palette.setColor(QPalette::WindowText, Qt::white);
  dark_palette.setColor(QPalette::Base, QColor(25, 25, 25));
  dark_palette.setColor(QPalette::AlternateBase, QColor(53, 53, 53));
  dark_palette.setColor(QPalette::ToolTipBase, Qt::black);
  dark_palette.setColor(QPalette::ToolTipText, Qt::white);
  dark_palette.setColor(QPalette::Text, Qt::white);
  dark_palette.setColor(QPalette::PlaceholderText, QColor(150, 150, 150));
  dark_palette.setColor(QPalette::Button, QColor(53, 53, 53));
  dark_palette.setColor(QPalette::ButtonText, Qt::white);
  dark_palette.setColor(QPalette::BrightText, Qt::red);
  dark_palette.setColor(QPalette::Link, QColor(42, 130, 218));
  dark_palette.setColor(QPalette::Highlight, QColor(42, 130, 218));
  dark_palette.setColor(QPalette::HighlightedText, Qt::black);
  return dark_palette;
}

auto AccentColor(const QPalette& palette, bool positive) -> QColor {
  if (!positive) {
    auto color = palette.color(QPalette::Text);
    color.setAlpha(150);
    return color;
  }
  return IsDarkPalette(palette) ? QColor(102, 187, 106) : QColor(46, 125, 50);
}

namespace {
/// Horizontal breathing room inside a painted chip.
constexpr int kChipPaddingH = 5;
}  // namespace

auto PaintChip(QPainter* painter, const QPoint& top_left, const QString& text,
               const QColor& color, const QFont& font) -> QRect {
  const QFontMetrics fm(font);
  const auto width = fm.horizontalAdvance(text) + 2 * kChipPaddingH;
  const auto height = fm.height() + 2;
  const QRect rect(top_left.x(), top_left.y(), width, height);

  auto fill = color;
  fill.setAlpha(38);
  auto border = color;
  border.setAlpha(110);

  painter->save();
  painter->setRenderHint(QPainter::Antialiasing, true);
  painter->setPen(QPen(border, 1));
  painter->setBrush(fill);
  painter->drawRoundedRect(QRectF(rect).adjusted(0.5, 0.5, -0.5, -0.5), 4, 4);
  painter->setFont(font);
  painter->setPen(color);
  painter->drawText(rect, Qt::AlignCenter, text);
  painter->restore();

  return rect;
}

void PaintTabCloseMark(QPainter* painter, const QPointF& center,
                       const QColor& color, TabCloseMark mark) {
  if (mark == TabCloseMark::kNONE) return;

  painter->save();
  painter->setRenderHint(QPainter::Antialiasing, true);
  if (mark == TabCloseMark::kDOT) {
    constexpr qreal kDot = 4.0;
    painter->setPen(Qt::NoPen);
    painter->setBrush(color);
    painter->drawEllipse(center, kDot, kDot);
  } else {
    constexpr qreal kArm = 3.5;
    painter->setPen(QPen(color, 1.4, Qt::SolidLine, Qt::RoundCap));
    painter->drawLine(QPointF(center.x() - kArm, center.y() - kArm),
                      QPointF(center.x() + kArm, center.y() + kArm));
    painter->drawLine(QPointF(center.x() + kArm, center.y() - kArm),
                      QPointF(center.x() - kArm, center.y() + kArm));
  }
  painter->restore();
}

auto MutedTextColor(const QPalette& palette) -> QColor {
  // How much of the real text colour survives in a caption or a sub-line.
  return MixTextTowardsWindow(palette, 0.72);
}

auto BorderColor(const QPalette& palette) -> QColor {
  return MixTextTowardsWindow(palette, 0.22);
}

auto WarningColor(const QPalette& palette) -> QColor {
  return IsDarkPalette(palette) ? QColor(227, 179, 65) : QColor(155, 100, 0);
}

auto DangerColor(const QPalette& palette) -> QColor {
  return IsDarkPalette(palette) ? QColor(239, 83, 80) : QColor(198, 40, 40);
}

void SetChip(QLabel* label, const QString& text, const QColor& color) {
  label->setText(QString("<span style=\"color:%1;\">%2</span>")
                     .arg(color.name(QColor::HexRgb), text.toHtmlEscaped()));
}

namespace {

/// The dynamic property a toned label keeps its tone in.
constexpr auto kTextToneProperty = "gfTextTone";

/// Set on a widget once a TextToneKeeper watches it.
constexpr auto kToneKeptProperty = "gfTextToneKept";

/// The item data role a toned cell keeps its tone in.
constexpr int kTextToneRole = Qt::UserRole + 0x7654;

void PaintLabelText(QLabel* label, const QColor& color) {
  // Also what ends the PaletteChange that setPalette() sends back.
  if (label->palette().color(QPalette::WindowText) == color) return;
  auto palette = label->palette();
  palette.setColor(QPalette::WindowText, color);
  label->setPalette(palette);
}

void ApplyLabelTextTone(QLabel* label) {
  const auto tone = label->property(kTextToneProperty);
  if (!tone.isValid()) return;
  // From the application's palette rather than the label's own, which holds
  // the colour painted last, or its parent's, which a stylesheet can tint.
  PaintLabelText(label, TextToneColor(QApplication::palette(label),
                                      static_cast<TextTone>(tone.toInt())));
}

void ApplyItemTextTones(QAbstractItemModel* model, const QPalette& palette,
                        const QModelIndex& parent = {}) {
  for (int row = 0; row < model->rowCount(parent); ++row) {
    for (int column = 0; column < model->columnCount(parent); ++column) {
      const auto index = model->index(row, column, parent);
      const auto tone = index.data(kTextToneRole);
      if (tone.isValid()) {
        model->setData(
            index,
            QBrush(TextToneColor(palette, static_cast<TextTone>(tone.toInt()))),
            Qt::ForegroundRole);
      }
      if (column == 0 && model->hasChildren(index)) {
        ApplyItemTextTones(model, palette, index);
      }
    }
  }
}

/**
 * @brief Colours a toned label, or the toned cells of a view, again when the
 * theme changes.
 *
 * One per watched widget, as its child. No Q_OBJECT: it declares no signals or
 * slots.
 */
class TextToneKeeper : public QObject {
 public:
  explicit TextToneKeeper(QWidget* watched) : QObject(watched) {
    watched->installEventFilter(this);
  }

  static void Watch(QWidget* widget) {
    if (widget->property(kToneKeptProperty).toBool()) return;
    widget->setProperty(kToneKeptProperty, true);
    new TextToneKeeper(widget);
  }

 protected:
  auto eventFilter(QObject* watched, QEvent* event) -> bool override {
    if (event->type() == QEvent::PaletteChange) {
      if (auto* label = qobject_cast<QLabel*>(watched)) {
        ApplyLabelTextTone(label);
      } else if (auto* view = qobject_cast<QAbstractItemView*>(watched);
                 view != nullptr && view->model() != nullptr) {
        ApplyItemTextTones(view->model(), QApplication::palette(view));
      }
    }
    return QObject::eventFilter(watched, event);
  }
};

}  // namespace

void SetLabelTextColor(QLabel* label, const QColor& color) {
  // A colour given outright is no longer a tone.
  label->setProperty(kTextToneProperty, QVariant());
  auto palette = label->palette();
  palette.setColor(QPalette::WindowText, color);
  label->setPalette(palette);
}

auto TextToneColor(const QPalette& palette, TextTone tone) -> QColor {
  switch (tone) {
    case TextTone::kNORMAL:
      break;
    case TextTone::kMUTED:
      return MutedTextColor(palette);
    case TextTone::kPOSITIVE:
      return AccentColor(palette, true);
    case TextTone::kLINK:
      return palette.color(QPalette::Link);
    case TextTone::kWARNING:
      return WarningColor(palette);
    case TextTone::kDANGER:
      return DangerColor(palette);
  }
  return palette.color(QPalette::WindowText);
}

void SetLabelTextTone(QLabel* label, TextTone tone) {
  label->setProperty(kTextToneProperty, static_cast<int>(tone));
  TextToneKeeper::Watch(label);
  ApplyLabelTextTone(label);
}

void SetItemTextTone(QTableWidgetItem* item, TextTone tone) {
  item->setData(kTextToneRole, static_cast<int>(tone));
  item->setForeground(TextToneColor(QApplication::palette(), tone));
}

void SetItemTextTone(QStandardItem* item, TextTone tone) {
  item->setData(static_cast<int>(tone), kTextToneRole);
  item->setForeground(TextToneColor(QApplication::palette(), tone));
}

void KeepItemTextTones(QAbstractItemView* view) { TextToneKeeper::Watch(view); }

auto CreateCard(const QString& title, QWidget* content, QWidget* parent)
    -> QFrame* {
  auto* frame = new QFrame(parent);
  frame->setObjectName(u"GFCard"_s);
  frame->setFrameShape(QFrame::StyledPanel);

  // A hairline drawn from the palette rather than the platform's StyledPanel
  // groove, which is a bevel on some styles and nothing at all on others.
  frame->setStyleSheet(
      u"QFrame#GFCard {"
      "  border: 1px solid %1;"
      "  border-radius: 8px;"
      "}"_s.arg(BorderColor(frame->palette()).name()));

  auto* title_label = new QLabel(u"<b>%1</b>"_s.arg(title), frame);
  title_label->setTextFormat(Qt::RichText);
  title_label->setWordWrap(true);

  auto* layout = new QVBoxLayout(frame);
  layout->setContentsMargins(14, 12, 14, 12);
  layout->setSpacing(8);
  layout->addWidget(title_label);
  layout->addWidget(content, 1);

  // A card is as tall as what is in it. Left to grow, it takes a share of
  // whatever height its page has spare and pads its contents with it, which is
  // how a card of five readings ends up half a screen tall -- unless the thing
  // inside genuinely wants the room, which it says by being expandable.
  if (content->sizePolicy().verticalPolicy() != QSizePolicy::Expanding) {
    frame->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
  }

  return frame;
}

auto HumanSize(qint64 bytes) -> QString {
  return QLocale().formattedDataSize(bytes, 1,
                                     QLocale::DataSizeTraditionalFormat);
}

void UsePlainTableRows(QTableView* table) {
  // The same rules as the key list's: an item rule with a box is what makes
  // Qt draw the items itself instead of handing them to the base style. No
  // background on the table itself, which would rewrite its palette.
  static const auto kSheet =
      uR"(
QTableView {
  outline: 0;
}

QTableView::item {
  padding: 2px 6px;
  border: none;
}
)"_s;
  table->setStyleSheet(kSheet);
  table->setWordWrap(false);
  table->setTextElideMode(Qt::ElideRight);
}

auto CreateDetailLabel(const QString& text, QWidget* parent) -> QLabel* {
  auto* label = new QLabel(text, parent);
  label->setWordWrap(true);
  label->setTextInteractionFlags(Qt::TextSelectableByMouse);

  auto font = label->font();
  font.setPointSizeF(font.pointSizeF() * 0.92);
  label->setFont(font);

  SetLabelTextTone(label, TextTone::kMUTED);
  return label;
}

auto CreateDisclosure(const QString& title, QWidget* content, QWidget* parent)
    -> QWidget* {
  auto* holder = new QWidget(parent);
  auto* layout = new QVBoxLayout(holder);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->setSpacing(8);

  auto* toggle = new QToolButton(holder);
  toggle->setCheckable(true);
  toggle->setChecked(false);
  toggle->setText(title);
  toggle->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
  toggle->setArrowType(Qt::RightArrow);
  toggle->setAutoRaise(true);

  content->setParent(holder);
  content->hide();

  QObject::connect(
      toggle, &QToolButton::toggled, holder, [toggle, content](bool open) {
        toggle->setArrowType(open ? Qt::DownArrow : Qt::RightArrow);
        content->setVisible(open);
      });

  auto* toggle_row = new QHBoxLayout();
  toggle_row->addWidget(toggle);
  toggle_row->addStretch(1);

  layout->addLayout(toggle_row);
  layout->addWidget(content);

  return holder;
}

auto CreateDialogHeader(const QString& icon, const QString& title,
                        const QString& subtitle, QWidget* parent) -> QLayout* {
  auto* icon_label = new QLabel(parent);
  icon_label->setPixmap(QPixmap(icon).scaled(40, 40, Qt::KeepAspectRatio,
                                             Qt::SmoothTransformation));
  icon_label->setFixedSize(40, 40);

  auto* title_label = new QLabel(title, parent);
  auto title_font = title_label->font();
  title_font.setBold(true);
  title_font.setPointSizeF(title_font.pointSizeF() * 1.25);
  title_label->setFont(title_font);

  // Icon and title share one line; the wrapped description spans the full width
  // beneath them. Keeping the subtitle out of the icon's column lets the
  // vertical layout honour its height-for-width, so no line ever clips -- a
  // wrapped QLabel nested inside a horizontal layout does not get that.
  auto* title_row = new QHBoxLayout();
  title_row->setSpacing(14);
  title_row->addWidget(icon_label, 0, Qt::AlignVCenter);
  title_row->addWidget(title_label, 1);

  auto* header = new QVBoxLayout();
  header->setSpacing(6);
  header->addLayout(title_row);

  if (!subtitle.isEmpty()) {
    auto* subtitle_label = new QLabel(subtitle, parent);
    subtitle_label->setWordWrap(true);
    SetLabelTextTone(subtitle_label, TextTone::kMUTED);
    header->addWidget(subtitle_label);
  }

  // A native rule sets the identity apart from what follows without the weight
  // of a boxed group; the platform style draws it to match its own separators
  // on every OS and theme.
  auto* separator = new QFrame(parent);
  separator->setFrameShape(QFrame::HLine);
  separator->setFrameShadow(QFrame::Sunken);
  header->addSpacing(2);
  header->addWidget(separator);

  return header;
}

}  // namespace GpgFrontend::UI
