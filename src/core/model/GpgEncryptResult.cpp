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

#include "GpgEncryptResult.h"

namespace GpgFrontend {
GpgEncryptResult::GpgEncryptResult(const GFEncryptResult& r)
    : gf_result_ref_(QSharedPointer<GFEncryptResult>::create(r)) {
  // The model describes the operation; the output travels on its own and
  // must not live on as long as this description does.
  gf_result_ref_->data = GFBuffer{};
}

GpgEncryptResult::GpgEncryptResult() = default;

GpgEncryptResult::~GpgEncryptResult() = default;

auto GpgEncryptResult::IsGood() const -> bool {
  return gf_result_ref_ != nullptr;
}

auto GpgEncryptResult::InvalidRecipients() const
    -> QList<std::tuple<QString, GFError>> {
  QList<std::tuple<QString, GFError>> result;
  if (gf_result_ref_ == nullptr) return result;
  for (const auto& r : gf_result_ref_->invalid_recipients) {
    result.push_back({r.fpr, r.reason});
  }
  return result;
}

auto GpgEncryptResult::Recipients() const -> QList<GpgRecipient> {
  QList<GpgRecipient> result;

  if (gf_result_ref_ != nullptr) {
    for (const auto& r : gf_result_ref_->recipients) {
      result.push_back(GpgRecipient(r));
    }
  }

  return result;
}

auto GpgEncryptResult::ErrorDetail() const -> QString {
  if (gf_result_ref_ != nullptr) {
    return gf_result_ref_->error_detail;
  }
  return {};
}

}  // namespace GpgFrontend