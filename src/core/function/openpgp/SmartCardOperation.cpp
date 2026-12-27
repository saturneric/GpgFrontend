/*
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

#include "SmartCardOperation.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <vector>

#include "core/GFCoreRust.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/rpgp/ResultHandler.h"
#include "core/model/GpgKey.h"

namespace GpgFrontend {

namespace {

auto ParseCardReport(const QJsonObject& report) -> GpgOpenPGPCard {
  GpgOpenPGPCard card;
  card.good = true;
  card.serial_number = report["serial"].toString();
  card.app_type = u"openpgp"_s;
  card.app_version = report["version"].toInt();
  card.manufacturer_id = report["manufacturer_id"].toInt();
  card.manufacturer = report["manufacturer"].toString();
  card.card_holder = report["holder"].toString();
  card.display_language = report["languages"].toString();
  card.sig_counter = report["signatures"].toInt();
  card.chv1_cached = report["pin_each_signature"].toBool() ? 0 : 1;
  card.additional_card_infos.insert(u"SERIALNO"_s, card.serial_number);
  if (const auto url = report["url"].toString(); !url.isEmpty()) {
    card.additional_card_infos.insert(u"PUBKEY-URL"_s, url);
  }

  const auto tries = report["tries"].toArray();
  for (size_t i = 0; i < card.chv_retry.size(); ++i) {
    card.chv_retry.at(i) = tries.at(static_cast<qsizetype>(i)).toInt(-1);
  }

  const auto keys = report["keys"].toArray();
  for (const auto& entry : keys) {
    const auto key = entry.toObject();
    // As GnuPG counts them: OPENPGP.1 to OPENPGP.3.
    const auto slot = key["slot"].toInt();
    if (slot < 1 || slot > 3) continue;
    auto& info = card.card_keys_info[slot];
    info.fingerprint = key["fingerprint"].toString();
    info.algo = key["algorithm"].toString();
    info.usage = slot == 1 ? u"SC"_s : slot == 2 ? u"E"_s : u"A"_s;
    if (const auto created = key["created"].toInteger(); created > 0) {
      info.created = QDateTime::fromSecsSinceEpoch(created, QTimeZone::UTC);
    }
    card.uif.Set(slot, key["touch"].toBool());
  }
  return card;
}

}  // namespace

auto CardIdent(const QString& serial) -> QString {
  auto* ident = Rust::gfr_card_ident(serial.toUtf8().constData());
  if (ident == nullptr) return serial;
  auto text = QString::fromUtf8(ident);
  Rust::gfr_crypto_free_string(ident);
  return text;
}

auto ParseCardReports(const QByteArray& json) -> QList<GpgOpenPGPCard> {
  QList<GpgOpenPGPCard> cards;
  const auto reports = QJsonDocument::fromJson(json).array();
  for (const auto& report : reports) {
    auto card = ParseCardReport(report.toObject());
    if (!card.serial_number.isEmpty()) cards.append(std::move(card));
  }
  return cards;
}

SmartCardOperation::SmartCardOperation(int channel)
    : SingletonFunctionObject<SmartCardOperation>(channel) {}

auto SmartCardOperation::Read(bool wait)
    -> std::tuple<GFError, QList<GpgOpenPGPCard>> {
  if (ctx_.Engine() != OpenPGPEngine::kRPGP) {
    return {GFError::Application(GFErrorCode::kNOT_SUPPORTED), {}};
  }

  char* json = nullptr;
  const auto status = Rust::gfr_card_read(GetChannel(), wait, &json);
  if (status != Rust::GfrStatus::Success) {
    TakeEngineErrorDetail(status, "read smart cards");
    return {FromRpgpStatus(status), {}};
  }
  auto cards = ParseCardReports(QByteArray(json));
  Rust::gfr_crypto_free_string(json);
  return {GFError{}, std::move(cards)};
}

auto SmartCardOperation::KeysOn(const GpgOpenPGPCard& card) -> GpgKeyPtrList {
  QSet<QString> held;
  for (const auto& key : card.card_keys_info) {
    held.insert(key.fingerprint.toUpper());
  }

  GpgKeyPtrList keys;
  for (const auto& key : GpgKeyRepository::GetInstance(GetChannel()).Fetch()) {
    // The primary is the first of them.
    const auto parts = key->SubKeys();
    if (std::any_of(parts.begin(), parts.end(), [&held](const auto& part) {
          return held.contains(part.Fingerprint().toUpper());
        })) {
      keys.append(key);
    }
  }
  return keys;
}

auto SmartCardOperation::Link(const GpgOpenPGPCard& card, const GpgKeyPtr& key)
    -> std::tuple<GFError, SmartCardLinkResult> {
  if (ctx_.Engine() != OpenPGPEngine::kRPGP) {
    return {GFError::Application(GFErrorCode::kNOT_SUPPORTED), {}};
  }
  if (key == nullptr) {
    return {GFError::Application(GFErrorCode::kNO_KEY), {}};
  }

  const auto serial = card.serial_number.toUtf8();
  QByteArrayList held;
  for (const auto& on_card : card.card_keys_info) {
    held.append(on_card.fingerprint.toUtf8());
  }
  std::vector<const char*> fprs;
  fprs.reserve(held.size());
  for (const auto& fpr : held) fprs.push_back(fpr.constData());

  SmartCardLinkResult result;
  auto err =
      EditKeyRpgp(ctx_, key->Fingerprint(), "link smart card",
                  [&](const GFKeyMetadata& /*meta*/,
                      const Rust::GfrBuffer& block, char** out) {
                    size_t linked = 0;
                    size_t kept = 0;
                    const auto status = Rust::gfr_card_link_key(
                        block, serial.constData(), fprs.data(), fprs.size(),
                        out, &linked, &kept);
                    result = {static_cast<int>(linked), static_cast<int>(kept)};
                    return status;
                  });
  GpgKeyRepository::GetInstance(GetChannel()).MarkStale();
  return {err, result};
}

auto SmartCardOperation::Unlink(const GpgOpenPGPCard& card,
                                const GpgKeyPtr& key) -> GFError {
  if (ctx_.Engine() != OpenPGPEngine::kRPGP) {
    return GFError::Application(GFErrorCode::kNOT_SUPPORTED);
  }
  if (key == nullptr) return GFError::Application(GFErrorCode::kNO_KEY);

  const auto serial = card.serial_number.toUtf8();
  auto err = EditKeyRpgp(ctx_, key->Fingerprint(), "unlink smart card",
                         [&serial](const GFKeyMetadata& /*meta*/,
                                   const Rust::GfrBuffer& block, char** out) {
                           bool is_secret = false;
                           return Rust::gfr_card_unlink_key(
                               block, serial.constData(), out, &is_secret);
                         });
  GpgKeyRepository::GetInstance(GetChannel()).MarkStale();
  return err;
}

}  // namespace GpgFrontend
