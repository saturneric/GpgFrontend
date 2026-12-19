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

#pragma once

#include <QByteArray>
#include <QString>

#include "shot/battle/prim/Battle.h"

/**
 * @file Flows.h
 * @brief Moves that go together, as one larger move.
 */

namespace GpgFrontend::Screenshot::Prim {

/// Bytes a text round trip could not carry: every byte value, twice.
auto BinaryFileData() -> QByteArray;

/**
 * @brief @p seal the editor's text, then @p open it: the text comes back.
 */
auto RoundTripText(Battle& b, Op seal, Op open) -> bool;

/**
 * @brief Write @p data to a file, @p seal it, @p open the result to another
 *        file: the same bytes come back.
 *
 * @return the sealed file, or empty after a failure
 */
auto RoundTripFile(Battle& b, Op seal, Op open, bool ascii,
                   const QByteArray& data) -> QString;

/**
 * @brief Sign a file of @p data detached.
 * @return the data file and its signature, or empty after a failure
 */
auto SignFileDetached(Battle& b, const QByteArray& data)
    -> std::pair<QString, QString>;

}  // namespace GpgFrontend::Screenshot::Prim
