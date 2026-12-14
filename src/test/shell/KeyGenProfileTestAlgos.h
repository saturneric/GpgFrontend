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

#include "shell/rules/KeyGenProfile.h"

/**
 * @file KeyGenProfileTestAlgos.h
 * @brief The algorithm lists and pairings the key-generation profile tests
 *        share, in the core and in the interface.
 */
namespace GpgFrontend::Test::KeyGenTestAlgos {

inline auto PrimaryAlgos() -> QList<KeyAlgo> {
  return KeyGenerateInfo::kPrimaryKeyAlgos +
         KeyGenerateInfo::kHybridPrimaryKeyAlgo;
}

inline auto SubkeyAlgos() -> QList<KeyAlgo> {
  return KeyGenerateInfo::kSubKeyAlgos + KeyGenerateInfo::kHybridSubKeyAlgos;
}

inline auto Find(const QString& id, const QString& type,
                 const QList<KeyAlgo>& in) -> KeyAlgo {
  auto [found, algo] = GetAlgoByIdType(id, type, in);
  return found ? algo : KeyGenerateInfo::kNoneAlgo;
}

/// The pairings an engine with every algorithm would allow; no channel, so
/// nothing here touches a key database.
inline auto AllPairings(const KeyAlgo& algo) -> QList<KeyAlgo> {
  if (algo.Id() == u"ky768"_s) {
    return {Find(u"cv25519"_s, u"ECDH"_s, SubkeyAlgos())};
  }
  if (algo.Id() == u"kyber1024"_s) {
    return {Find(u"x448"_s, u"ECDH"_s, SubkeyAlgos())};
  }
  if (algo.Id() == u"mldsa65"_s) {
    return {Find(u"ed25519"_s, u"EdDSA"_s, PrimaryAlgos())};
  }
  if (algo.Id() == u"mldsa87"_s) {
    return {Find(u"ed448"_s, u"EdDSA"_s, PrimaryAlgos())};
  }
  return {};
}

inline auto NoPairings(const KeyAlgo&) -> QList<KeyAlgo> { return {}; }

}  // namespace GpgFrontend::Test::KeyGenTestAlgos
