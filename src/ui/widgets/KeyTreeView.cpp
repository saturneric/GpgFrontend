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

#include "ui/widgets/KeyTreeView.h"

#include "core/function/openpgp/AbstractKeyRepository.h"
#include "core/function/openpgp/ChannelHandle.h"
#include "ui/UISignalStation.h"
#include "ui/function/KeyDatabaseRefresh.h"
#include "ui/function/ShowKeyDetails.h"
#include "ui/function/UIStyle.h"
#include "ui/model/GpgKeyTreeProxyModel.h"
#include "ui/widgets/KeyTableEmptyState.h"

namespace GpgFrontend::UI {

KeyTreeView::KeyTreeView(QWidget* parent)
    : QTreeView(parent),
      checkable_detector_([](auto) { return false; }),
      key_filter_([](auto) { return true; }),
      model_(SecureCreateSharedObject<GpgKeyTreeModel>(
          channel_, GpgAbstractKeyPtrList{}, checkable_detector_, this)),
      proxy_model_(model_, GpgKeyTreeDisplayMode::kALL, key_filter_, this) {
  // A reload of the key databases replaces the channel this works on; find
  // the database again, or say it is gone.
  KeepBoundToKeyDatabase(
      this, [this]() { return channel_; },
      [this](int channel) { SetChannel(channel); }, {},
      [this]() { drop_model(); });

  init();
}

KeyTreeView::KeyTreeView(int channel,
                         GpgKeyTreeModel::Detector checkable_detector,
                         GpgKeyTreeProxyModel::KeyFilter filter,
                         QWidget* parent)
    : QTreeView(parent),
      channel_(channel),
      checkable_detector_(std::move(checkable_detector)),
      key_filter_(std::move(filter)),
      model_(SecureCreateSharedObject<GpgKeyTreeModel>(
          channel_, GpgAbstractKeyPtrList{}, checkable_detector_, this)),
      proxy_model_(model_, GpgKeyTreeDisplayMode::kALL, key_filter_, this) {
  // A reload of the key databases replaces the channel this works on; find
  // the database again, or say it is gone.
  KeepBoundToKeyDatabase(
      this, [this]() { return channel_; },
      [this](int channel) { SetChannel(channel); }, {},
      [this]() { drop_model(); });

  init();
}

void KeyTreeView::init_view_style() {
  setProperty("gfKeyTreeView", true);

  setRootIsDecorated(true);
  setItemsExpandable(true);
  setExpandsOnDoubleClick(true);
  setAnimated(false);

  setUniformRowHeights(true);
  setAlternatingRowColors(true);
  setAllColumnsShowFocus(true);
  setMouseTracking(true);

  setSelectionBehavior(QAbstractItemView::SelectRows);
  setSelectionMode(QAbstractItemView::SingleSelection);
  setEditTriggers(QAbstractItemView::NoEditTriggers);
  setFocusPolicy(Qt::StrongFocus);

  setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
  setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);

  setSortingEnabled(true);
  sortByColumn(2, Qt::AscendingOrder);

  header()->setStretchLastSection(true);
  header()->setHighlightSections(false);
  header()->setSectionsClickable(true);
  header()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
  header()->setMinimumHeight(24);

  header()->setSectionResizeMode(0, QHeaderView::Interactive);
  header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
  header()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
  header()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
  header()->setSectionResizeMode(4, QHeaderView::Stretch);

  setStyleSheet(R"(
QTreeView[gfKeyTreeView="true"] {
  outline: 0;
}

QTreeView[gfKeyTreeView="true"]::item {
  min-height: 24px;
  padding: 2px 4px;
  border: none;
}

QTreeView[gfKeyTreeView="true"]::item:selected {
  background: palette(highlight);
  color: palette(highlighted-text);
}
)");

  style()->unpolish(this);
  style()->polish(this);
}

void KeyTreeView::paintEvent(QPaintEvent* event) {
  QTreeView::paintEvent(event);

  if (!init_) {
    slot_adjust_column_widths();
    init_ = true;
  }

  if (!empty_state_enabled_) return;

  const auto reason = ClassifyKeyTableEmptyState(
      proxy_model_.rowCount({}), model_ != nullptr ? model_->rowCount({}) : 0,
      !search_keywords_.isEmpty(), false);
  if (reason == KeyTableEmptyReason::kNotEmpty) return;

  // The shared "no keys yet, generate one" wording is wrong when the tree
  // shows the contents of something rather than a keyring.
  const auto text = reason == KeyTableEmptyReason::kKeyringEmpty &&
                            !empty_state_text_.isEmpty()
                        ? empty_state_text_
                        : DescribeKeyTableEmptyState(reason, search_keywords_);

  QPainter painter(viewport());
  painter.setPen(MutedTextColor(palette()));
  painter.drawText(viewport()->rect().adjusted(24, 24, -24, -24),
                   Qt::AlignCenter | Qt::TextWordWrap, text);
}

void KeyTreeView::keyPressEvent(QKeyEvent* event) {
  if (event->key() == Qt::Key_Space) {
    const auto index = currentIndex();
    if (index.isValid()) {
      const auto check_index = index.sibling(index.row(), 0);
      const auto state = check_index.data(Qt::CheckStateRole);

      if (state.isValid()) {
        proxy_model_.setData(
            check_index,
            state.toInt() == Qt::Checked ? Qt::Unchecked : Qt::Checked,
            Qt::CheckStateRole);
        event->accept();
        return;
      }
    }
  }

  QTreeView::keyPressEvent(event);
}

void KeyTreeView::slot_adjust_column_widths() {
  if (model_ == nullptr) return;

  for (int i = 1; i < model_->columnCount({}); ++i) {
    resizeColumnToContents(i);
  }

  header()->setStretchLastSection(true);
}

auto KeyTreeView::GetAllCheckedKeyIds() -> KeyIdArgsList {
  return model_->GetAllCheckedKeyIds();
}

auto KeyTreeView::GetAllCheckedSubKey() -> QList<GpgSubKey> {
  return model_->GetAllCheckedSubKey();
}

void KeyTreeView::init() {
  setModel(&proxy_model_);

  init_view_style();

  connect(this, &QTreeView::doubleClicked, this,
          [this](const QModelIndex& index) {
            if (!open_details_on_double_click_ || !index.isValid()) return;

            auto key = GetKeyByIndex(index);
            if (key == nullptr) return;

            ShowKeyDetails(this, model_->GetGpgContextChannel(), key);
          });

  connect(UISignalStation::GetInstance(),
          &UISignalStation::SignalKeyDatabaseRefreshDone, this,
          &KeyTreeView::reset_model);

  connect(model_.get(), &GpgKeyTreeModel::SignalKeyCheckedChanged, this,
          [this](GpgAbstractKey*, bool) {
            emit SignalKeysChecked(GetAllCheckedKeys());
          });

  // The constructors build an empty model so that key_provider_ does not have
  // to be alive before the member initialiser list runs; the first real build
  // happens here, through the same path every later refresh takes.
  reset_model();
}

void KeyTreeView::drop_model() {
  // Nothing read from the old channel's objects stays on show while they are
  // reclaimed; the keys come back when the database is found again.
  model_ = SecureCreateSharedObject<GpgKeyTreeModel>(
      channel_, GpgAbstractKeyPtrList{}, checkable_detector_, this,
      build_mode_);
  proxy_model_.setSourceModel(model_.get());
  proxy_model_.invalidate();

  // The checks went with the old model; whoever acts on them is told.
  emit SignalKeysChecked(GetAllCheckedKeys());
}

void KeyTreeView::reset_model() {
  // A refresh while the channel is retired would rebuild the objects being
  // reclaimed and show the old keys again; the view stays empty until the
  // database is found again.
  if (key_provider_ == nullptr && IsRetiredChannelHandle(channel_)) {
    drop_model();
    return;
  }

  init_ = false;

  model_ = SecureCreateSharedObject<GpgKeyTreeModel>(
      channel_,
      key_provider_ ? key_provider_()
                    : AbstractKeyRepository::GetInstance(channel_).Fetch(),
      checkable_detector_, this, build_mode_);

  proxy_model_.setSourceModel(model_.get());
  proxy_model_.SetKeyFilter(key_filter_);
  proxy_model_.invalidate();

  connect(model_.get(), &GpgKeyTreeModel::SignalKeyCheckedChanged, this,
          [this](GpgAbstractKey*, bool) {
            emit SignalKeysChecked(GetAllCheckedKeys());
          });

  // Fully expand so recipients'/signers' subkeys are visible by default — the
  // whole point of these pickers is choosing a specific subkey.
  expandAll();
  slot_adjust_column_widths();

  // A new model starts with nothing checked. Without this a picker still
  // held the old selection, and its Confirm stayed enabled with none.
  emit SignalKeysChecked(GetAllCheckedKeys());
}

void KeyTreeView::SetKeyFilter(const GpgKeyTreeProxyModel::KeyFilter& filter) {
  key_filter_ = filter;
  proxy_model_.SetKeyFilter(key_filter_);
  proxy_model_.invalidate();
}

void KeyTreeView::SetKeyProvider(KeyProvider provider) {
  key_provider_ = std::move(provider);
  reset_model();
}

void KeyTreeView::SetBuildMode(GpgKeyTreeBuildMode mode) {
  if (build_mode_ == mode) return;

  build_mode_ = mode;
  reset_model();
}

void KeyTreeView::SetSearchKeywords(const QString& keywords) {
  search_keywords_ = keywords;
  proxy_model_.SetSearchKeywords(keywords);

  // A match inside a collapsed branch is no match at all to the user.
  expandAll();
  viewport()->update();
}

void KeyTreeView::SetRecursiveFiltering(bool enabled) {
  proxy_model_.SetRecursiveFiltering(enabled);
}

void KeyTreeView::SetEmptyStateEnabled(bool enabled) {
  empty_state_enabled_ = enabled;
  viewport()->update();
}

void KeyTreeView::SetEmptyStateText(const QString& when_empty) {
  empty_state_text_ = when_empty;
  viewport()->update();
}

void KeyTreeView::SetOpenDetailsOnDoubleClick(bool enabled) {
  open_details_on_double_click_ = enabled;
}

void KeyTreeView::SetChannel(int channel) {
  if (channel_ == channel) return;

  LOG_D() << "new channel for key tree view: " << channel;

  channel_ = channel;
  reset_model();
}

auto KeyTreeView::GetKeyByIndex(QModelIndex index) -> GpgAbstractKeyPtr {
  const auto source_index = proxy_model_.mapToSource(index);

  auto* item =
      source_index.isValid()
          ? static_cast<GpgKeyTreeItem*>(source_index.internalPointer())
          : nullptr;

  if (item == nullptr) {
    return nullptr;
  }

  return item->SharedKey();
}

void KeyTreeView::Refresh() { reset_model(); }

auto KeyTreeView::GetAllCheckedKeys() -> GpgAbstractKeyPtrList {
  return model_->GetAllCheckedKeys();
}
}  // namespace GpgFrontend::UI
