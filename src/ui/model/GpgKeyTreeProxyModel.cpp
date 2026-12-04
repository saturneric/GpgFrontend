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

#include "GpgKeyTreeProxyModel.h"

#include "core/model/GpgKey.h"
#include "core/model/GpgKeyTreeModel.h"
#include "ui/model/KeySearchMatcher.h"

namespace GpgFrontend::UI {

GpgKeyTreeProxyModel::GpgKeyTreeProxyModel(
    QSharedPointer<GpgKeyTreeModel> model, GpgKeyTreeDisplayMode display_mode,
    KeyFilter filter, QObject *parent)
    : QSortFilterProxyModel(parent),
      model_(std::move(model)),
      display_mode_(display_mode),
      custom_filter_(std::move(filter)) {
  setSourceModel(model_.get());
}

auto GpgKeyTreeProxyModel::filterAcceptsRow(
    int source_row, const QModelIndex &sourceParent) const -> bool {
  auto index = sourceModel()->index(source_row, 0, sourceParent);
  auto *i = index.isValid()
                ? static_cast<GpgKeyTreeItem *>(index.internalPointer())
                : nullptr;
  if (i == nullptr) return false;

  const auto *key = i->Key();
  if (key == nullptr) return false;

  if (!(display_mode_ & GpgKeyTreeDisplayMode::kPRIVATE_KEY) &&
      key->IsPrivateKey()) {
    return false;
  }

  if (!(display_mode_ & GpgKeyTreeDisplayMode::kPUBLIC_KEY) &&
      !key->IsPrivateKey()) {
    return false;
  }

  if (!custom_filter_(key)) return false;

  if (filter_keywords_.isEmpty()) return true;

  QStringList infos;
  for (int column = 0; column < sourceModel()->columnCount(); ++column) {
    auto index = sourceModel()->index(source_row, column, sourceParent);
    infos << sourceModel()->data(index).toString();
  }

  // Not every row is a GpgKey: a subkey has no UIDs of its own, and a key
  // group is not a GpgKey at all, so the cast has to be checked.
  if (const auto *g_key = dynamic_cast<const GpgKey *>(key); g_key != nullptr) {
    for (const auto &uid : g_key->UIDs()) infos << uid.GetUID();
  }

  // The same rule as the key table's search: every user ID, and a
  // fingerprint found however it was grouped when it was copied.
  return KeySearchMatches(infos, key->Fingerprint(), filter_keywords_);
}

void GpgKeyTreeProxyModel::SetRecursiveFiltering(bool enabled) {
  setRecursiveFilteringEnabled(enabled);
  invalidateFilter();
}

void GpgKeyTreeProxyModel::SetSearchKeywords(const QString &keywords) {
  this->filter_keywords_ = keywords;
  invalidateFilter();
}

void GpgKeyTreeProxyModel::ResetGpgKeyTableModel(
    QSharedPointer<GpgKeyTreeModel> model) {
  model_ = std::move(model);
  setSourceModel(model_.get());
}

void GpgKeyTreeProxyModel::SetKeyFilter(const KeyFilter &filter) {
  custom_filter_ = filter;
  invalidateFilter();
}

}  // namespace GpgFrontend::UI