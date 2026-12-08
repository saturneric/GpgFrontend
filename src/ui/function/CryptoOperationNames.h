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


#pragma once

#include <array>
#include <cstdint>
#include <utility>

#include "sdk/GFSDKTypes.h"

namespace GpgFrontend::UI {

/**
 * @brief The crypto operations by the names the menu and module events use,
 *        and by the GF_CRYPTO_OP_* bits a module's view answers with.
 *
 * One table, so a name and a bit can never drift apart between the views
 * that speak in bits and the menu that speaks in names.
 */
inline constexpr std::array<std::pair<const char*, uint32_t>, 6>
    kCryptoOperationBits{{
        {"encrypt", GF_CRYPTO_OP_ENCRYPT},
        {"decrypt", GF_CRYPTO_OP_DECRYPT},
        {"sign", GF_CRYPTO_OP_SIGN},
        {"verify", GF_CRYPTO_OP_VERIFY},
        {"encrypt_sign", GF_CRYPTO_OP_ENCRYPT_SIGN},
        {"decrypt_verify", GF_CRYPTO_OP_DECRYPT_VERIFY},
    }};

/// The names of the operations set in @p bits, in the table's order.
inline auto CryptoOperationNames(uint32_t bits) -> QStringList {
  QStringList names;
  for (const auto& [name, bit] : kCryptoOperationBits) {
    if ((bits & bit) != 0) names << QString::fromLatin1(name);
  }
  return names;
}

/// The bit of the operation called @p name; 0 when there is none.
inline auto CryptoOperationBit(QStringView name) -> uint32_t {
  for (const auto& [known, bit] : kCryptoOperationBits) {
    if (name == QLatin1StringView(known)) return bit;
  }
  return 0;
}

}  // namespace GpgFrontend::UI
