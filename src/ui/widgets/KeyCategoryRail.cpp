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

#include "ui/widgets/KeyCategoryRail.h"

#include "core/function/SettingCatalog.h"
#include "core/function/openpgp/KeyCategoryRepository.h"
#include "ui/widgets/KeyList.h"

namespace GpgFrontend::UI {

namespace {

/// The colour a category row was given, kept so a redraw keeps it.
constexpr int kColorRole = Qt::UserRole + 1;

/// The swatch size of a compact rail.
constexpr QSize kRailIconSize{20, 20};

/// The width of a compact rail.
constexpr int kRailWidth = 28;

}  // namespace

auto IsCustomCategoryId(const QString& id) -> bool {
  return id.startsWith("cat:");
}

auto OrderIdsBy(const QStringList& present, const QStringList& saved)
    -> QStringList {
  QStringList result;
  for (const auto& id : saved) {
    if (present.contains(id) && !result.contains(id)) result << id;
  }
  for (const auto& id : present) {
    if (!result.contains(id)) result << id;
  }
  return result;
}

auto ResolveKeyCategoryColor(int channel, const QString& id,
                             const QString& hint) -> QColor {
  // A user-chosen colour (or a custom category's own colour) from the category
  // cache wins over the built-in defaults.
  const auto stored =
      KeyCategoryRepository::GetInstance(channel).GetTabColor(id);
  if (!stored.isEmpty()) {
    if (QColor c(stored); c.isValid()) return c;
  }

  if (!hint.isEmpty()) {
    if (QColor c(hint); c.isValid()) return c;
  }

  // Semantic default colours for the well-known built-in tabs.
  static const QHash<QString, QString> kBuiltinColors = {
      {"default", "#3B82F6"},          // blue
      {"mine", "#10B981"},             // emerald
      {"key_group", "#8B5CF6"},        // violet
      {"only_public_key", "#06B6D4"},  // cyan
      {"has_private_key", "#F43F5E"},  // rose
      {"all", "#64748B"},              // slate
      {"no_primary_key", "#9CA3AF"},   // gray
      {"revoked", "#EF4444"},          // red
      {"expired", "#F97316"},          // orange
      {"disabled", "#71717A"},         // zinc
  };

  if (const auto it = kBuiltinColors.constFind(id);
      it != kBuiltinColors.constEnd()) {
    return QColor(*it);
  }

  return CategoryFallbackColor(id);
}

void PaintCheckedKeysDot(const QWidget& widget, QPainter& p,
                         const QPointF& center, qreal radius) {
  // The ring in the surrounding window colour keeps the dot legible over both
  // the swatch colours and the toolbar icons, in either theme.
  p.setPen(QPen(widget.palette().color(QPalette::Window), 1.5));
  p.setBrush(widget.palette().color(QPalette::Highlight));
  p.drawEllipse(center, radius, radius);
}

auto MakeKeyCategoryIcon(const QWidget& widget, const QColor& color,
                         bool custom, bool marked) -> QIcon {
  const qreal dpr =
      widget.devicePixelRatioF() > 0 ? widget.devicePixelRatioF() : 1.0;
  // Square canvas so the same icon scales cleanly at both strip icon sizes.
  constexpr int kSide = 28;
  constexpr int kSwatch = 16;

  QPixmap pm(QSize(kSide, kSide) * dpr);
  pm.setDevicePixelRatio(dpr);
  pm.fill(Qt::transparent);

  QPainter p(&pm);
  p.setRenderHint(QPainter::Antialiasing, true);

  const QRectF r((kSide - kSwatch) / 2.0, (kSide - kSwatch) / 2.0, kSwatch,
                 kSwatch);
  QColor border = color.darker(125);
  border.setAlpha(190);
  p.setPen(QPen(border, 1));
  p.setBrush(color);

  // Shape encodes the category kind: built-in tabs are rounded squares, custom
  // (user-defined) categories are circles.
  if (custom) {
    p.drawEllipse(r);
  } else {
    p.drawRoundedRect(r, 5, 5);
  }

  // A category holding checked keys carries an accent dot, so a selection left
  // behind in another tab stays visible from anywhere in the strip.
  if (marked) PaintCheckedKeysDot(widget, p, QPointF(r.right(), r.top()), 3.0);

  p.end();

  return QIcon(pm);
}

auto CompactKeyCategoryRailStyleSheet() -> QString {
  // Neutral, theme-independent selection/hover so it never competes with the
  // colour swatches.
  return QStringLiteral(R"(
QListWidget#KeyCategoryList {
  outline: 0;
  background: transparent;
}

QListWidget#KeyCategoryList::item {
  padding: 3px 1px;
  border: none;
  border-radius: 4px;
}

QListWidget#KeyCategoryList::item:selected {
  background: rgba(128, 128, 128, 0.30);
}

QListWidget#KeyCategoryList::item:hover:!selected {
  background: rgba(128, 128, 128, 0.16);
}
)");
}

auto CompactKeyCategoryRowSize(const QSize& icon) -> QSize {
  // Swatch only, so the row is purely the icon plus the padding from the
  // stylesheet. Keeping it off the font/style metrics is what makes the swatch
  // spacing identical on every platform.
  return {icon.width() + 2, icon.height() + 6};
}

KeyCategoryRail::KeyCategoryRail(int channel, QWidget* parent)
    : QListWidget(parent), channel_(channel) {
  setObjectName(u"KeyCategoryList"_s);
  setFrameShape(QFrame::NoFrame);
  setUniformItemSizes(true);
  setAlternatingRowColors(false);
  setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  setSelectionMode(QAbstractItemView::SingleSelection);
  setIconSize(kRailIconSize);
  setTextElideMode(Qt::ElideNone);
  setFixedWidth(kRailWidth);
  setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
  setStyleSheet(CompactKeyCategoryRailStyleSheet());

  connect(this, &QListWidget::currentRowChanged, this,
          [this](int) { emit_if_changed(); });
}

void KeyCategoryRail::SetBuiltinCategories(
    const QList<KeyCategoryEntry>& builtins, const QString& order_key) {
  builtins_ = builtins;
  order_key_ = order_key;
  Rebuild();
}

void KeyCategoryRail::SetChannel(int channel) {
  channel_ = channel;
  Rebuild();
}

void KeyCategoryRail::Rebuild() {
  const auto current_id = CurrentId();
  auto& repo = KeyCategoryRepository::GetInstance(channel_);

  // The built-ins in their saved order, the first kept on top, as the key list
  // they are taken from shows them.
  QStringList builtin_ids;
  QHash<QString, KeyCategoryEntry> entries;
  for (const auto& b : builtins_) {
    builtin_ids << b.id;
    entries.insert(b.id, b);
  }
  auto ordered_builtins =
      order_key_.isEmpty()
          ? builtin_ids
          : OrderIdsBy(builtin_ids, repo.GetTabOrder(order_key_));
  if (!builtin_ids.isEmpty() &&
      ordered_builtins.removeOne(builtin_ids.front())) {
    ordered_builtins.prepend(builtin_ids.front());
  }

  // Then the user's own, in the order every key list shares.
  QStringList custom_ids;
  QHash<QString, QString> custom_colors;
  for (const auto& c : repo.Fetch()) {
    if (c.builtin) continue;
    custom_ids << c.id;
    entries.insert(c.id, {c.id, c.name});
    custom_colors.insert(c.id, c.color);
  }
  const auto ordered_custom = OrderIdsBy(
      custom_ids, repo.GetTabOrder(SettingItems::kCustomCategoryOrder.key));

  {
    const QSignalBlocker blocker(this);
    clear();

    for (const auto& id : ordered_builtins + ordered_custom) {
      const auto& entry = entries.value(id);
      auto* item = new QListWidgetItem(this);
      item->setData(Qt::UserRole, id);
      item->setData(kColorRole, custom_colors.value(id));
      item->setToolTip(entry.name);
      item->setSizeHint(CompactKeyCategoryRowSize(iconSize()));
    }

    refresh_icons();

    const auto ids = Ids();
    const auto row = ids.indexOf(current_id);
    setCurrentRow(row >= 0 ? row : (count() > 0 ? 0 : -1));
  }

  emit_if_changed();
}

auto KeyCategoryRail::CurrentId() const -> QString {
  const auto* item = currentItem();
  return item != nullptr ? item->data(Qt::UserRole).toString() : QString{};
}

auto KeyCategoryRail::Ids() const -> QStringList {
  QStringList ids;
  for (int i = 0; i < count(); ++i) {
    ids << item(i)->data(Qt::UserRole).toString();
  }
  return ids;
}

void KeyCategoryRail::SetMarked(const QSet<QString>& ids) {
  // Every checkbox click lands here: repaint only on a real change.
  if (ids == marked_) return;
  marked_ = ids;
  refresh_icons();
}

void KeyCategoryRail::refresh_icons() {
  for (int i = 0; i < count(); ++i) {
    auto* row = item(i);
    const auto id = row->data(Qt::UserRole).toString();
    row->setIcon(MakeKeyCategoryIcon(
        *this,
        ResolveKeyCategoryColor(channel_, id, row->data(kColorRole).toString()),
        IsCustomCategoryId(id), marked_.contains(id)));
  }
}

void KeyCategoryRail::emit_if_changed() {
  const auto id = CurrentId();
  if (id == last_id_) return;
  last_id_ = id;
  emit SignalCategoryChanged(id);
}

}  // namespace GpgFrontend::UI
