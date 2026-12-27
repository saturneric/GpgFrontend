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

#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/helper/Async.h"
#include "core/function/openpgp/traits/SmartCardTraits.h"
#include "core/model/GpgKey.h"

namespace GpgFrontend {

SmartCardOperation::SmartCardOperation(int channel)
    : SingletonFunctionObject<SmartCardOperation>(channel) {}

auto SmartCardOperation::List() -> std::tuple<GFError, QStringList> {
  return RunRegisteredForward<ListSmartCardsOpTag>(ctx_);
}

auto SmartCardOperation::Read(const QString& serial)
    -> std::tuple<GFError, GpgOpenPGPCard> {
  return RunRegisteredForward<ReadSmartCardOpTag>(ctx_, serial);
}

auto SmartCardOperation::SetAttribute(const QString& serial,
                                      const QString& name, const QString& value)
    -> std::tuple<GFError, QString> {
  return RunRegisteredForward<SetSmartCardAttributeOpTag>(ctx_, serial, name,
                                                          value);
}

auto SmartCardOperation::ChangeCode(const QString& serial, CardCode code)
    -> std::tuple<GFError, QString> {
  return RunRegisteredForward<ChangeSmartCardCodeOpTag>(ctx_, serial, code);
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
  if (key == nullptr) {
    return {GFError::Application(GFErrorCode::kNO_KEY), {}};
  }
  auto linked = RunRegisteredForward<LinkSmartCardOpTag>(ctx_, card, key);
  GpgKeyRepository::GetInstance(GetChannel()).MarkStale();
  return linked;
}

auto SmartCardOperation::Unlink(const GpgOpenPGPCard& card,
                                const GpgKeyPtr& key) -> GFError {
  if (key == nullptr) return GFError::Application(GFErrorCode::kNO_KEY);
  auto err = RunRegisteredForward<UnlinkSmartCardOpTag>(ctx_, card, key);
  GpgKeyRepository::GetInstance(GetChannel()).MarkStale();
  return err;
}

}  // namespace GpgFrontend
