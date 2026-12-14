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

#include "shell/present/KeyImportStatus.h"

#include "core/model/GpgImportInformation.h"

namespace GpgFrontend::Shell {

namespace {

// GnuPG's import status bits (GPGME_IMPORT_*), which the rPGP engine follows.
constexpr int kNewKey = 1;
constexpr int kNewUid = 2;
constexpr int kNewSignature = 4;
constexpr int kNewSubkey = 8;
constexpr int kSecret = 16;

}  // namespace

auto DescribeKeyImportStatus(int import_status) -> QString {
  // The desktop's import report said these first; its context keeps their
  // translations. Spelled out at each call, which is what lupdate reads.
  QStringList parts;
  parts << ((import_status & kSecret) != 0
                ? QCoreApplication::translate(
                      "GpgFrontend::UI::KeyImportDetailDialog", "Private")
                : QCoreApplication::translate(
                      "GpgFrontend::UI::KeyImportDetailDialog", "Public"));
  if ((import_status & kNewKey) != 0) {
    parts << QCoreApplication::translate(
        "GpgFrontend::UI::KeyImportDetailDialog", "New Key");
  } else {
    if ((import_status & kNewUid) != 0) {
      parts << QCoreApplication::translate(
          "GpgFrontend::UI::KeyImportDetailDialog", "New UID");
    }
    if ((import_status & kNewSignature) != 0) {
      parts << QCoreApplication::translate(
          "GpgFrontend::UI::KeyImportDetailDialog", "New Signature");
    }
    if ((import_status & kNewSubkey) != 0) {
      parts << QCoreApplication::translate(
          "GpgFrontend::UI::KeyImportDetailDialog", "New Subkey");
    }
  }
  if (parts.size() == 1) {
    parts << QCoreApplication::translate(
        "GpgFrontend::UI::KeyImportDetailDialog", "Unchanged");
  }
  return parts.join(u", "_s);
}

auto KeyImportChangeOf(int import_status) -> KeyImportChange {
  if ((import_status & kNewKey) != 0) return KeyImportChange::kNewKey;
  if ((import_status & (kNewUid | kNewSignature | kNewSubkey)) != 0) {
    return KeyImportChange::kUpdated;
  }
  return KeyImportChange::kUnchanged;
}

auto KeyImportOutcomeOf(const GpgImportInformation& info) -> KeyImportOutcome {
  if (info.not_imported != 0) return KeyImportOutcome::kSomeNotImported;
  if (info.check_limit_reached != 0) {
    return KeyImportOutcome::kCheckLimitReached;
  }
  const auto imported = info.imported + info.secret_imported;
  const auto updated = info.new_user_ids + info.new_sub_keys +
                       info.new_signatures + info.new_revocations;
  if (imported != 0 || updated != 0) return KeyImportOutcome::kChanged;
  return KeyImportOutcome::kNothingNew;
}

auto SecretPartsAddedOf(const GpgImportInformation& info) -> int {
  int new_secret = 0;
  for (const auto& key : info.imported_keys) {
    if ((key.import_status & kNewKey) != 0 &&
        (key.import_status & kSecret) != 0) {
      ++new_secret;
    }
  }
  return std::max(0, info.secret_imported - new_secret);
}

auto KeyImportCounts(const GpgImportInformation& info)
    -> QList<KeyImportCount> {
  using Tone = KeyImportCountTone;
  // The desktop's import report said these first; its context keeps their
  // translations. Spelled out at each call, which is what lupdate reads.
  const QList<KeyImportCount> all = {
      {QCoreApplication::translate("GpgFrontend::UI::KeyImportDetailDialog",
                                   "Considered"),
       info.considered, Tone::kNeutral},
      {QCoreApplication::translate("GpgFrontend::UI::KeyImportDetailDialog",
                                   "Imported"),
       info.imported, Tone::kGood},
      {QCoreApplication::translate("GpgFrontend::UI::KeyImportDetailDialog",
                                   "Unchanged"),
       info.unchanged, Tone::kNeutral},
      {QCoreApplication::translate("GpgFrontend::UI::KeyImportDetailDialog",
                                   "Not Imported"),
       info.not_imported, Tone::kBad},
      {QCoreApplication::translate("GpgFrontend::UI::KeyImportDetailDialog",
                                   "New User IDs"),
       info.new_user_ids, Tone::kInfo},
      {QCoreApplication::translate("GpgFrontend::UI::KeyImportDetailDialog",
                                   "New Subkeys"),
       info.new_sub_keys, Tone::kInfo},
      {QCoreApplication::translate("GpgFrontend::UI::KeyImportDetailDialog",
                                   "New Signatures"),
       info.new_signatures, Tone::kInfo},
      {QCoreApplication::translate("GpgFrontend::UI::KeyImportDetailDialog",
                                   "New Revocations"),
       info.new_revocations, Tone::kBad},
      {QCoreApplication::translate("GpgFrontend::UI::KeyImportDetailDialog",
                                   "Private Keys Read"),
       info.secret_read, Tone::kInfo},
      {QCoreApplication::translate("GpgFrontend::UI::KeyImportDetailDialog",
                                   "Private Keys Imported"),
       info.secret_imported, Tone::kGood},
      {QCoreApplication::translate("GpgFrontend::UI::KeyImportDetailDialog",
                                   "Private Keys Unchanged"),
       info.secret_unchanged, Tone::kNeutral},
      {QCoreApplication::translate("GpgFrontend::UI::KeyImportDetailDialog",
                                   "Signature Check Limit Reached"),
       info.check_limit_reached, Tone::kBad},
  };

  QList<KeyImportCount> shown;
  for (qsizetype i = 0; i < all.size(); ++i) {
    // The first, how many were considered, is there even when it is zero.
    if (i == 0 || all[i].value != 0) shown.append(all[i]);
  }
  return shown;
}

}  // namespace GpgFrontend::Shell
