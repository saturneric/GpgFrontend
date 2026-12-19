/**
 * Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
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

#include "shot/battle/prim/Flows.h"

#include "shot/battle/prim/Ui.h"

namespace GpgFrontend::Screenshot::Prim {

auto BinaryFileData() -> QByteArray {
  QByteArray data("Battle test file.\n");
  for (int round = 0; round < 2; ++round) {
    for (int b = 0; b < 256; ++b) data.append(static_cast<char>(b));
  }
  return data;
}

auto RoundTripText(Battle& b, Op seal, Op open) -> bool {
  return b.Do(seal) && b.Do(open);
}

auto RoundTripFile(Battle& b, Op seal, Op open, bool ascii,
                   const QByteArray& data) -> QString {
  const auto plain = b.WriteFile(u"plain.bin"_s, data);
  if (plain.isEmpty()) return {};
  const auto sealed = plain + (ascii ? u".asc"_s : u".gpg"_s);
  const auto opened = plain + u".out"_s;
  if (!b.DoFiles(seal, {plain}, {sealed}, ascii) ||
      !b.DoFiles(open, {sealed}, {opened}) ||
      !b.FileIs(opened, data, u"file-bytes-came-back"_s)) {
    return {};
  }
  return sealed;
}

auto SignFileDetached(Battle& b, const QByteArray& data)
    -> std::pair<QString, QString> {
  const auto plain = b.WriteFile(u"plain.bin"_s, data);
  if (plain.isEmpty()) return {};
  const auto signature = plain + u".sig.asc"_s;
  if (!b.DoFiles(Op::kSIGN, {plain}, {signature})) return {};
  return {plain, signature};
}

}  // namespace GpgFrontend::Screenshot::Prim
