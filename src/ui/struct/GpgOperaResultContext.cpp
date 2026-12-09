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

#include "GpgOperaResultContext.h"

#include "core/utils/MemoryUtils.h"

namespace GpgFrontend::UI {

GpgOperaContext::GpgOperaContext(QSharedPointer<GpgOperaContextBasement> base)
    : base(std::move(base)) {}

auto WantsSharedSymmetricPassphrase(const GpgOperaContextBasement& base)
    -> bool {
  if (!base.keys.isEmpty()) return false;

  qsizetype items = 0;
  for (const auto category : {kFILE_CATEGORY, kARCHIVE_CATEGORY}) {
    const auto it = base.categories.constFind(category);
    if (it != base.categories.constEnd()) items += it->paths.size();
  }
  return items > 1;
}

auto GpgOperaContextBasement::GetContextPath(int category) -> QStringList& {
  if (!categories.contains(category)) categories[category] = {};
  return categories[category].paths;
}

auto GpgOperaContextBasement::GetContextOutPath(int category) -> QStringList& {
  if (!categories.contains(category)) categories[category] = {};
  return categories[category].o_paths;
}

auto GpgOperaContextBasement::GetContextBuffer(int category)
    -> QList<GFBuffer>& {
  if (!categories.contains(category)) categories[category] = {};
  return categories[category].buffers;
}

auto GetGpgOperaContextFromBasement(
    const QSharedPointer<GpgOperaContextBasement>& base, int category)
    -> QSharedPointer<GpgOperaContext> {
  // Only read: a category not there is not added.
  const auto it = base->categories.constFind(category);
  if (it == base->categories.constEnd()) return nullptr;

  if (!it->paths.isEmpty()) {
    auto context = SecureCreateSharedObject<GpgOperaContext>(base);

    context->paths = it->paths;
    context->o_paths = it->o_paths;
    return context;
  }

  if (!it->buffers.isEmpty()) {
    auto context = SecureCreateSharedObject<GpgOperaContext>(base);

    context->buffers = it->buffers;
    return context;
  }

  return nullptr;
}

GpgOperaContextHolder::GpgOperaContextHolder()
    : base_(SecureCreateSharedObject<GpgOperaContextBasement>()) {}

GpgOperaContextHolder::~GpgOperaContextHolder() {
  if (!base_.isNull()) base_->operas.clear();
}

auto GpgOperaContextHolder::operator->() const -> GpgOperaContextBasement* {
  return base_.data();
}

auto GpgOperaContextHolder::Base() const
    -> const QSharedPointer<GpgOperaContextBasement>& {
  return base_;
}

}  // namespace GpgFrontend::UI