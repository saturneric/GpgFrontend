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

#include "ModuleListView.h"

#include "core/module/ModuleManager.h"
#include "ui/function/UIStyle.h"

namespace GpgFrontend::UI {

namespace {

/// A tooltip that shows @p text as written. A tooltip is rich text whenever
/// it looks like it, and these quote a module's own manifest or a refusal
/// reason naming it: text a package author controls. Converted to rich text
/// that renders it literally, so markup in it is shown, never obeyed.
auto PlainTextToolTip(const QString& text) -> QString {
  return Qt::convertFromPlainText(text, Qt::WhiteSpaceNormal);
}

constexpr int kCardPaddingH = 10;
constexpr int kCardPaddingV = 8;
constexpr int kDotSize = 8;
constexpr int kChipSpacing = 4;
constexpr int kLineSpacing = 3;

/// Deliberately NOT UIStyle's MutedTextColor: this one is selection-aware and
/// reads from HighlightedText, so a selected row stays legible against the
/// highlight. Collapsing the two would change how selected rows look.
auto DimColor(const QPalette& palette, bool selected) -> QColor {
  auto color = selected ? palette.color(QPalette::HighlightedText)
                        : palette.color(QPalette::Text);
  color.setAlpha(selected ? 200 : 140);
  return color;
}

}  // namespace

ModuleItemDelegate::ModuleItemDelegate(QObject* parent)
    : QStyledItemDelegate(parent) {}

void ModuleItemDelegate::paint(QPainter* painter,
                               const QStyleOptionViewItem& option,
                               const QModelIndex& index) const {
  QStyleOptionViewItem opt = option;
  initStyleOption(&opt, index);
  opt.text.clear();

  const auto& palette = opt.palette;
  const auto selected = (opt.state & QStyle::State_Selected) != 0;

  painter->save();
  painter->setRenderHint(QPainter::Antialiasing, true);

  // background
  const QRect card = opt.rect.adjusted(3, 2, -3, -2);
  if (selected) {
    painter->setPen(Qt::NoPen);
    painter->setBrush(palette.color(QPalette::Highlight));
    painter->drawRoundedRect(card, 5, 5);
  } else if ((opt.state & QStyle::State_MouseOver) != 0) {
    auto hover = palette.color(QPalette::Highlight);
    hover.setAlpha(28);
    painter->setPen(Qt::NoPen);
    painter->setBrush(hover);
    painter->drawRoundedRect(card, 5, 5);
  }

  const auto active = index.data(kModuleActiveRole).toBool();
  const auto integrated = index.data(kModuleIntegratedRole).toBool();
  const auto packaged = index.data(kModulePackagedRole).toBool();
  const auto auto_activate = index.data(kModuleAutoActivateRole).toBool();
  const auto name = index.data(kModuleNameRole).toString();
  const auto version = index.data(kModuleVersionRole).toString();
  const auto description = index.data(kModuleDescriptionRole).toString();
  const auto refused = index.data(kModuleRefusedRole).toBool();
  const auto pending = index.data(kModulePendingUserActionRole).toBool();

  const auto text_color = selected ? palette.color(QPalette::HighlightedText)
                                   : palette.color(QPalette::Text);
  const auto accent =
      active ? AccentColor(palette, true) : DimColor(palette, selected);

  auto x = card.left() + kCardPaddingH;
  auto y = card.top() + kCardPaddingV;
  const auto right = card.right() - kCardPaddingH;

  QFont name_font = opt.font;
  name_font.setBold(true);
  const QFontMetrics name_fm(name_font);

  QFont small_font = opt.font;
  small_font.setPointSizeF(qMax(7.0, opt.font.pointSizeF() - 1.0));
  const QFontMetrics small_fm(small_font);

  // line 1: status dot + name + version
  const auto line_height = name_fm.height();
  const QRect dot_rect(x, y + (line_height - kDotSize) / 2, kDotSize, kDotSize);
  painter->setPen(Qt::NoPen);
  painter->setBrush(active ? accent : Qt::NoBrush);
  if (!active) {
    painter->setPen(QPen(accent, 1));
    painter->setBrush(Qt::NoBrush);
  }
  painter->drawEllipse(dot_rect);

  auto version_width = 0;
  if (!version.isEmpty()) {
    version_width = small_fm.horizontalAdvance(version) + 6;
    painter->setFont(small_font);
    painter->setPen(DimColor(palette, selected));
    painter->drawText(
        QRect(right - version_width + 6, y, version_width, line_height),
        Qt::AlignRight | Qt::AlignVCenter, version);
  }

  const auto name_x = dot_rect.right() + 8;
  painter->setFont(name_font);
  painter->setPen(text_color);
  painter->drawText(
      QRect(name_x, y, qMax(0, right - version_width - name_x), line_height),
      Qt::AlignLeft | Qt::AlignVCenter,
      name_fm.elidedText(name, Qt::ElideRight,
                         qMax(0, right - version_width - name_x)));

  y += line_height + kLineSpacing;

  // line 2: description
  if (!description.isEmpty()) {
    painter->setFont(small_font);
    painter->setPen(DimColor(palette, selected));
    painter->drawText(
        QRect(name_x, y, qMax(0, right - name_x), small_fm.height()),
        Qt::AlignLeft | Qt::AlignVCenter,
        small_fm.elidedText(description, Qt::ElideRight,
                            qMax(0, right - name_x)));
    y += small_fm.height() + kLineSpacing;
  }

  // line 3: chips
  auto chip_x = name_x;

  // First chip, so it is the first thing read. "Needs Approval" and "Refused"
  // are deliberately different words: one is a decision waiting for the user
  // and the other is a problem, and a single label for both would send half
  // the readers looking for a control that is not there.
  if (refused) {
    chip_x = PaintChip(painter, QPoint(chip_x, y),
                       pending ? tr("Needs Approval") : tr("Refused"),
                       selected ? palette.color(QPalette::HighlightedText)
                                : DimColor(palette, false),
                       small_font)
                 .right() +
             kChipSpacing + 1;
  }

  const auto type_color = selected ? palette.color(QPalette::HighlightedText)
                          : palette.color(QPalette::Link).isValid()
                              ? palette.color(QPalette::Link)
                              : palette.color(QPalette::Text);
  chip_x = PaintChip(painter, QPoint(chip_x, y),
                     integrated ? tr("Integrated") : tr("External"), type_color,
                     small_font)
               .right() +
           kChipSpacing + 1;

  // Whether the host verified a signature over this module, beside where it
  // came from. An integrated module has no package and needs no chip: it was
  // not loaded from anywhere. An external one always does, because "unsigned"
  // is the case worth seeing at a glance.
  if (!integrated && !refused) {
    const auto signed_color = selected
                                  ? palette.color(QPalette::HighlightedText)
                                  : (packaged ? AccentColor(palette, true)
                                              : DimColor(palette, false));
    chip_x = PaintChip(painter, QPoint(chip_x, y),
                       packaged ? tr("Signed") : tr("Unsigned"), signed_color,
                       small_font)
                 .right() +
             kChipSpacing + 1;
  }

  if (auto_activate) {
    PaintChip(painter, QPoint(chip_x, y), tr("Auto"),
              selected ? palette.color(QPalette::HighlightedText)
                       : AccentColor(palette, true),
              small_font);
  }

  painter->restore();
}

auto ModuleItemDelegate::sizeHint(const QStyleOptionViewItem& option,
                                  const QModelIndex& index) const -> QSize {
  QFont name_font = option.font;
  name_font.setBold(true);
  QFont small_font = option.font;
  small_font.setPointSizeF(qMax(7.0, option.font.pointSizeF() - 1.0));

  const QFontMetrics name_fm(name_font);
  const QFontMetrics small_fm(small_font);

  auto height = 2 * kCardPaddingV + name_fm.height() + kLineSpacing +
                small_fm.height() + 2 + 4;
  if (!index.data(kModuleDescriptionRole).toString().isEmpty()) {
    height += small_fm.height() + kLineSpacing;
  }

  return {200, height};
}

ModuleListProxyModel::ModuleListProxyModel(QObject* parent)
    : QSortFilterProxyModel(parent) {
  setFilterRole(kModuleSearchTextRole);
  setFilterCaseSensitivity(Qt::CaseInsensitive);
}

void ModuleListProxyModel::SetCategory(ModuleCategory category) {
  if (category_ == category) return;
  category_ = category;
  invalidateFilter();
}

auto ModuleListProxyModel::filterAcceptsRow(
    int source_row, const QModelIndex& source_parent) const -> bool {
  if (!QSortFilterProxyModel::filterAcceptsRow(source_row, source_parent)) {
    return false;
  }

  const auto index = sourceModel()->index(source_row, 0, source_parent);
  if (!index.isValid()) return false;

  // A refused module is neither active nor inactive: it never got far enough
  // to be either. Folding it into "Inactive" would put a module that cannot
  // load beside ones the user merely turned off, which are different problems
  // with different answers.
  const auto refused = index.data(kModuleRefusedRole).toBool();

  switch (category_) {
    case ModuleCategory::kPending:
      return refused;
    case ModuleCategory::kActive:
      return !refused && index.data(kModuleActiveRole).toBool();
    case ModuleCategory::kInactive:
      return !refused && !index.data(kModuleActiveRole).toBool();
    case ModuleCategory::kIntegrated:
      return index.data(kModuleIntegratedRole).toBool();
    case ModuleCategory::kExternal:
      return !index.data(kModuleIntegratedRole).toBool();
    case ModuleCategory::kAll:
    default:
      return true;
  }
}

auto ModuleListProxyModel::lessThan(const QModelIndex& left,
                                    const QModelIndex& right) const -> bool {
  const auto left_active = left.data(kModuleActiveRole).toBool();
  const auto right_active = right.data(kModuleActiveRole).toBool();
  if (left_active != right_active) return left_active;

  const auto left_integrated = left.data(kModuleIntegratedRole).toBool();
  const auto right_integrated = right.data(kModuleIntegratedRole).toBool();
  if (left_integrated != right_integrated) return left_integrated;

  return QString::compare(left.data(kModuleNameRole).toString(),
                          right.data(kModuleNameRole).toString(),
                          Qt::CaseInsensitive) < 0;
}

ModuleListView::ModuleListView(QWidget* parent)
    : QListView(parent),
      model_(new QStandardItemModel(this)),
      proxy_model_(new ModuleListProxyModel(this)) {
  proxy_model_->setSourceModel(model_);
  setModel(proxy_model_);
  setItemDelegate(new ModuleItemDelegate(this));

  init_view_style();
  load_module_information();
}

void ModuleListView::init_view_style() {
  setEditTriggers(QAbstractItemView::NoEditTriggers);
  setSelectionMode(QAbstractItemView::SingleSelection);
  setMouseTracking(true);
  // Not uniform: a card without a description is a line shorter, and uniform
  // sizes gave every card the first one's height, so the cards below it
  // overlapped.
  setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
  setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

  // the delegate paints selection and hover itself, all from the palette
  setFrameShape(QFrame::StyledPanel);
}

void ModuleListView::currentChanged(const QModelIndex& current,
                                    const QModelIndex& previous) {
  QListView::currentChanged(current, previous);

  const auto source_index = proxy_model_->mapToSource(current);
  auto* item = model_->itemFromIndex(source_index);
  emit this->SignalSelectModule(
      item != nullptr ? item->data(kModuleIdRole).toString() : QString());
}

void ModuleListView::load_module_information() {
  auto& module_manager = Module::ModuleManager::GetInstance();
  auto module_ids = module_manager.ListAllRegisteredModuleID();

  model_->clear();

  auto active_count = 0;
  auto refused_count = 0;
  for (const auto& module_id : module_ids) {
    // The same facts the detail panel is built from, assembled in one place
    // rather than gathered accessor by accessor here as well.
    const auto provenance = module_manager.GetModuleProvenance(module_id);
    if (provenance.identifier.isEmpty()) continue;

    const auto integrated_module = provenance.integrated;
    const auto activated = provenance.activated;

    const auto module_so = Module::ReadModuleSettings(module_id);

    if (activated) active_count++;

    const auto name = provenance.metadata.value("Name", module_id);
    const auto description = provenance.metadata.value("Description");
    const auto author = provenance.metadata.value("Author");

    auto* item = new QStandardItem(name);
    item->setData(module_id, kModuleIdRole);
    item->setData(u"module:"_s + module_id, kModuleRowKeyRole);
    item->setData(name, kModuleNameRole);
    item->setData(description, kModuleDescriptionRole);
    item->setData(author, kModuleAuthorRole);
    item->setData(provenance.version, kModuleVersionRole);
    item->setData(integrated_module, kModuleIntegratedRole);
    item->setData(activated, kModuleActiveRole);
    item->setData(module_so.auto_activate, kModuleAutoActivateRole);
    item->setData(provenance.packaged, kModulePackagedRole);
    item->setData(QStringList{name, module_id, description, author}.join(' '),
                  kModuleSearchTextRole);
    item->setToolTip(
        PlainTextToolTip(description.isEmpty() ? module_id : description));

    model_->appendRow(item);
  }

  // Everything that was found and not loaded, listed beside what was.
  //
  // These have no provenance to read -- they are not registered, and several
  // never parsed far enough to have an identity -- so the card is built from
  // the refusal record itself. Showing them at all is the point: a module the
  // user has to approve cannot be approved from a list it is absent from, and
  // a broken one used to leave no trace outside the log.
  for (const auto& refusal : module_manager.ListModuleRefusals()) {
    const auto display_id =
        refusal.module_id.isEmpty()
            ? QFileInfo(refusal.descriptor_path).dir().dirName()
            : refusal.module_id;

    auto* item = new QStandardItem(display_id);
    item->setData(refusal.module_id, kModuleIdRole);
    item->setData(display_id, kModuleNameRole);
    item->setData(refusal.reason, kModuleDescriptionRole);
    item->setData(true, kModuleRefusedRole);
    item->setData(refusal.pending_user_action, kModulePendingUserActionRole);
    item->setData(refusal.reason, kModuleReasonRole);
    item->setData(refusal.publisher_key, kModulePublisherKeyRole);
    item->setData(refusal.origin == Module::ModuleOrigin::kINTEGRATED,
                  kModuleIntegratedRole);
    item->setData(false, kModuleActiveRole);
    item->setData(false, kModuleAutoActivateRole);
    item->setData(true, kModulePackagedRole);
    item->setData(refusal.descriptor_path, kModuleRefusedDescriptorRole);
    item->setData(u"refused:"_s + refusal.descriptor_path, kModuleRowKeyRole);
    item->setData(QStringList{display_id, refusal.reason}.join(' '),
                  kModuleSearchTextRole);
    item->setToolTip(PlainTextToolTip(refusal.reason));

    model_->appendRow(item);
    ++refused_count;
  }

  proxy_model_->sort(0, Qt::AscendingOrder);

  emit SignalCountsChanged(static_cast<int>(module_ids.size()) + refused_count,
                           active_count);
}

void ModuleListView::Refresh() {
  const auto previous = current_row_key();
  const auto previous_id = GetCurrentModuleID();

  load_module_information();

  restore_selection(previous, previous_id, true);
}

auto ModuleListView::current_row_key() -> QString {
  return currentIndex().data(kModuleRowKeyRole).toString();
}

void ModuleListView::restore_selection(
    const QString& row_key, const Module::ModuleIdentifier& module_id,
    bool by_id_too) {
  if (row_key.isEmpty()) return;

  // By the row, not by the module id: a refused copy of a module shares the
  // live one's id, which sorts first and took the selection.
  for (auto row = 0; row < proxy_model_->rowCount(); ++row) {
    const auto index = proxy_model_->index(row, 0);
    if (index.data(kModuleRowKeyRole).toString() == row_key) {
      setCurrentIndex(index);
      return;
    }
  }

  if (by_id_too && !module_id.isEmpty()) {
    SelectModule(module_id);
    return;
  }

  // selection is gone (filtered out or removed)
  setCurrentIndex({});
  emit SignalSelectModule({});
}

void ModuleListView::SelectModule(const Module::ModuleIdentifier& module_id) {
  for (auto row = 0; row < proxy_model_->rowCount(); ++row) {
    const auto index = proxy_model_->index(row, 0);
    if (index.data(kModuleIdRole).toString() == module_id) {
      setCurrentIndex(index);
      return;
    }
  }

  // selection is gone (filtered out or removed)
  setCurrentIndex({});
  emit SignalSelectModule({});
}

void ModuleListView::SetSearchFilter(const QString& text) {
  const auto previous = current_row_key();
  proxy_model_->setFilterFixedString(text);
  restore_selection(previous, {}, false);
}

void ModuleListView::SetCategoryFilter(ModuleCategory category) {
  const auto previous = current_row_key();
  proxy_model_->SetCategory(category);
  restore_selection(previous, {}, false);
}

auto ModuleListView::GetCurrentModuleID() -> Module::ModuleIdentifier {
  auto* item = model_->itemFromIndex(proxy_model_->mapToSource(currentIndex()));
  return item != nullptr ? item->data(kModuleIdRole).toString() : "";
}

auto ModuleListView::GetCurrentRefusal() -> SelectedRefusal {
  auto* item = model_->itemFromIndex(proxy_model_->mapToSource(currentIndex()));
  if (item == nullptr || !item->data(kModuleRefusedRole).toBool()) return {};

  SelectedRefusal refusal;
  refusal.valid = true;
  refusal.pending_user_action =
      item->data(kModulePendingUserActionRole).toBool();
  refusal.module_id = item->data(kModuleIdRole).toString();
  refusal.descriptor_path = item->data(kModuleRefusedDescriptorRole).toString();
  refusal.reason = item->data(kModuleReasonRole).toString();
  refusal.publisher_key = item->data(kModulePublisherKeyRole).toByteArray();
  return refusal;
}
};  // namespace GpgFrontend::UI
