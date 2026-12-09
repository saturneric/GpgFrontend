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

#include "SetOwnerTrustLevel.h"

#include "core/function/openpgp/KeyManagementOperation.h"
#include "core/utils/GpgUtils.h"
#include "shell/present/KeyStatus.h"
#include "ui/UISignalStation.h"
#include "ui/function/GpgOperaHelper.h"

namespace GpgFrontend::UI {

auto OwnerTrustPreselection(const QList<int>& levels) -> int {
  // The table's rule for a group: one level when all members agree. A mixed
  // group used to land on Never, the level 2 stood in for "mixed".
  const auto level = AggregateOwnerTrustRank(levels);
  // The list is in level order, Undefined (1) to Ultimate (5).
  return level >= 1 && level <= 5 ? level - 1 : 0;
}

SetOwnerTrustLevel::SetOwnerTrustLevel(QWidget* parent) : QWidget(parent) {}

auto SetOwnerTrustLevel::LevelNames() -> QStringList {
  return {tr("Undefined"), tr("Never"), tr("Marginal"), tr("Full"),
          tr("Ultimate")};
}

auto SetOwnerTrustLevel::Exec(int channel, const GpgAbstractKeyPtr& key)
    -> bool {
  assert(key->IsGood());

  const auto items = LevelNames();
  bool ok;

  QList<int> levels;
  if (key->KeyType() == GpgAbstractKeyType::kGPG_KEY) {
    if (const auto* gpg_key = dynamic_cast<GpgKey*>(key.get());
        gpg_key != nullptr) {
      levels << gpg_key->OwnerTrustLevel();
    }
  } else if (key->KeyType() == GpgAbstractKeyType::kGPG_KEYGROUP) {
    for (const auto& gpg_key : ConvertKey2GpgKeyList(channel, {key})) {
      levels << gpg_key->OwnerTrustLevel();
    }
  }

  QString item = QInputDialog::getItem(
      this, tr("Modify Owner Trust Level"), tr("Trust for the Key Pair:"),
      items, OwnerTrustPreselection(levels), false, &ok);

  if (ok && !item.isEmpty()) {
    const int trust_level = static_cast<int>(items.indexOf(item)) + 1;

    // On the GPG runner: under GnuPG this drives gpg --edit-key, which froze
    // the window while it ran.
    const QPointer<SetOwnerTrustLevel> self(this);
    const auto err = GpgOperaHelper::RunOffGuiThread(
        this, tr("Modify Owner Trust Level"), channel, [=]() -> GFError {
          return KeyManagementOperation::GetInstance(channel)
                         .SetOwnerTrustLevel(key, trust_level)
                     ? GFError{}
                     : GFError::Application(GFErrorCode::kGENERAL);
        });
    if (self == nullptr) return false;

    if (!err.Ok()) {
      QMessageBox::critical(this, tr("Failed"),
                            tr("Modify Owner Trust Level failed."));
      return false;
    }

    // update key database and refresh ui
    emit UISignalStation::GetInstance()->SignalKeyDatabaseRefresh();
    return true;
  }

  return false;
}

}  // namespace GpgFrontend::UI
