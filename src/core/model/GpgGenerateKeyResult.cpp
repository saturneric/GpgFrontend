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

#include "GpgGenerateKeyResult.h"

#include <gpgme.h>

namespace GpgFrontend {

GpgGenerateKeyResult::GpgGenerateKeyResult(gpgme_genkey_result_t r)
    : result_ref_(QSharedPointer<struct _gpgme_op_genkey_result>(
          (gpgme_result_ref(r), r), [](gpgme_genkey_result_t p) {
            if (p != nullptr) {
              gpgme_result_unref(p);
            }
          })) {}

auto GpgGenerateKeyResult::IsGood() -> bool { return result_ref_ != nullptr; }

auto GpgGenerateKeyResult::GetFingerprint() -> QString const {
  // A generation that failed or was cancelled has no result to name a key.
  return result_ref_ != nullptr ? QString(result_ref_->fpr) : QString();
}

GpgGenerateKeyResult::GpgGenerateKeyResult() = default;

GpgGenerateKeyResult::GpgGenerateKeyResult(const GpgGenerateKeyResult &) =
    default;

auto GpgGenerateKeyResult::operator=(const GpgGenerateKeyResult &)
    -> GpgGenerateKeyResult & = default;

GpgGenerateKeyResult::~GpgGenerateKeyResult() = default;

GpgGenerateKeyResult::GpgGenerateKeyResult(const QString &fingerprint) {
  // The gpgme result struct stores the fingerprint as a raw char*. Keep the
  // backing buffer alive for as long as the shared result by tying its lifetime
  // to the QSharedPointer deleter; pointing fpr at a temporary QByteArray would
  // dangle the moment this constructor returns.
  auto *fpr_storage = new QByteArray(fingerprint.toUtf8());
  auto *raw = new struct _gpgme_op_genkey_result();
  raw->fpr = fpr_storage->data();
  result_ref_ = QSharedPointer<struct _gpgme_op_genkey_result>(
      raw, [fpr_storage](gpgme_genkey_result_t p) -> void {
        delete fpr_storage;
        delete p;
      });
}

auto GpgGenerateKeyResult::Failed(const QString &error_detail)
    -> GpgGenerateKeyResult {
  GpgGenerateKeyResult result;
  result.error_detail_ = error_detail;
  return result;
}

auto GpgGenerateKeyResult::ErrorDetail() const -> QString {
  return error_detail_;
}

}  // namespace GpgFrontend