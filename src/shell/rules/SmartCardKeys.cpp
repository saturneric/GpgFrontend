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

#include "SmartCardKeys.h"

#include "core/function/openpgp/ChannelHandle.h"
#include "core/model/GpgKey.h"
#include "core/model/GpgSubKey.h"
#include "core/utils/GpgUtils.h"
#include "shell/present/KeyPresentation.h"

namespace GpgFrontend::Shell {

namespace {

auto StateOf(const GpgSubKey& part, const GpgOpenPGPCard& card)
    -> CardKeyState {
  if (part.IsCardKey()) {
    // By what names a card: an update of its software changes the version that
    // is part of the whole number.
    return CardIdent(part.SmartCardSerialNumber()) ==
                   CardIdent(card.serial_number)
               ? CardKeyState::kLINKED
               : CardKeyState::kOTHER_CARD;
  }
  return part.IsPrivateKey() ? CardKeyState::kSECRET_HERE
                             : CardKeyState::kNOT_LINKED;
}

/// How much is left to do about a key: the most is what it is shown as.
auto LeftToDo(CardKeyState state) -> int {
  switch (state) {
    case CardKeyState::kNOT_LINKED:
      return 4;
    case CardKeyState::kOTHER_CARD:
      return 3;
    case CardKeyState::kLINKED:
      return 2;
    case CardKeyState::kSECRET_HERE:
      return 1;
    case CardKeyState::kNO_KEY:
      break;
  }
  return 0;
}

/// Call @p visit with the channel, its card operations and the key, for each
/// key in @p channels that @p card holds a part of.
template <typename Visit>
void ForEachKeyOn(const GpgOpenPGPCard& card, const QList<int>& channels,
                  Visit visit) {
  for (const auto channel : channels) {
    const auto lease = TryAcquireEngineLease(channel);
    if (!lease) continue;
    auto& cards = SmartCardOperation::GetInstance(channel);
    for (const auto& key : cards.KeysOn(card)) visit(channel, cards, key);
  }
}

}  // namespace

auto SmartCardChannels() -> QList<int> {
  QList<int> channels;
  for (const auto& info : GetGpgKeyDatabaseInfos()) {
    const auto lease = TryAcquireEngineLease(info.channel);
    if (lease && OpenPGPContext::GetInstance(info.channel).Engine() ==
                     OpenPGPEngine::kRPGP) {
      channels.append(info.channel);
    }
  }
  return channels;
}

auto DescribeCardKeys(const GpgOpenPGPCard& card, const QList<int>& channels)
    -> QList<CardKeyRow> {
  QList<CardKeyRow> rows;
  for (auto it = card.card_keys_info.cbegin(); it != card.card_keys_info.cend();
       ++it) {
    if (it->fingerprint.isEmpty()) continue;
    CardKeyRow row;
    row.slot = it.key();
    row.fingerprint = it->fingerprint;
    row.algorithm = it->algo;
    row.created = it->created;
    row.touch = card.uif.Of(row.slot);
    rows.append(row);
  }

  ForEachKeyOn(card, channels, [&](int channel, auto&, const GpgKeyPtr& key) {
    for (const auto& part : key->SubKeys()) {
      for (auto& row : rows) {
        if (row.fingerprint.compare(part.Fingerprint(), Qt::CaseInsensitive) !=
            0) {
          continue;
        }
        const auto state = StateOf(part, card);
        if (LeftToDo(state) <= LeftToDo(row.state)) continue;
        row.state = state;
        row.channel = channel;
        row.key_name = KeyNameWithNickname(channel, key.get());
        row.primary_fpr = key->Fingerprint();
      }
    }
  });
  return rows;
}

auto CanLinkCard(const QList<CardKeyRow>& rows) -> bool {
  return std::any_of(rows.begin(), rows.end(), [](const CardKeyRow& row) {
    return row.state == CardKeyState::kNOT_LINKED ||
           row.state == CardKeyState::kOTHER_CARD;
  });
}

auto CanUnlinkCard(const QList<CardKeyRow>& rows) -> bool {
  return std::any_of(rows.begin(), rows.end(), [](const CardKeyRow& row) {
    return row.state == CardKeyState::kLINKED;
  });
}

auto LinkCard(const GpgOpenPGPCard& card, const QList<int>& channels)
    -> std::tuple<GFError, SmartCardLinkResult> {
  GFError first;
  SmartCardLinkResult total;
  bool found = false;
  ForEachKeyOn(card, channels, [&](int, auto& cards, const GpgKeyPtr& key) {
    found = true;
    const auto [err, result] = cards.Link(card, key);
    if (!err.Ok() && first.Ok()) first = err;
    total.linked += result.linked;
    total.kept += result.kept;
  });
  if (!found) first = GFError::Application(GFErrorCode::kNO_KEY);
  return {first, total};
}

auto UnlinkCard(const GpgOpenPGPCard& card, const QList<int>& channels)
    -> GFError {
  GFError first;
  bool found = false;
  ForEachKeyOn(card, channels, [&](int, auto& cards, const GpgKeyPtr& key) {
    const auto parts = key->SubKeys();
    const bool linked =
        std::any_of(parts.begin(), parts.end(), [&](const GpgSubKey& part) {
          return StateOf(part, card) == CardKeyState::kLINKED;
        });
    if (!linked) return;
    found = true;
    const auto err = cards.Unlink(card, key);
    if (!err.Ok() && first.Ok()) first = err;
  });
  if (!found) return GFError::Application(GFErrorCode::kNO_KEY);
  return first;
}

}  // namespace GpgFrontend::Shell
