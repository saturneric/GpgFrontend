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

#include "shell/rules/KeyAlgoNames.h"

namespace GpgFrontend {

auto NormalizeKeyAlgoId(const QString& engine_name) -> QString {
  auto id = engine_name.toLower();
  id.remove(u' ').remove(u'-').remove(u'_');

  // A hybrid is named after both halves; the generation id is the first.
  for (const auto& hybrid : {u"mldsa65"_s, u"mldsa87"_s}) {
    if (id.startsWith(hybrid)) return hybrid;
  }
  // GnuPG says "brainpoolp256r1", rPGP "Brainpool P-256".
  if (id.startsWith(u"brainpoolp"_s) && !id.endsWith(u"r1"_s)) id += u"r1"_s;
  return id;
}

auto DescribeKeyAlgo(const KeyAlgo& algo, const KeyAlgo& sub) -> QString {
  const auto none = [](const KeyAlgo& a) {
    return a == KeyGenerateInfo::kNoneAlgo || a.Id().isEmpty() ||
           a.Id() == u"none"_s;
  };
  if (none(algo)) return QObject::tr("None");

  // The names the algorithms go by, rather than the engine's ids and family
  // labels ("CV25519 (ECDH)"), which say the same thing twice.
  const auto one = [](const KeyAlgo& a) -> QString {
    const auto id = a.Id();
    static const QHash<QString, QString> kNamed{
        {u"ed25519"_s, u"Ed25519"_s},     {u"ed448"_s, u"Ed448"_s},
        {u"cv25519"_s, u"X25519"_s},      {u"x448"_s, u"X448"_s},
        {u"ky768"_s, u"ML-KEM-768"_s},    {u"kyber1024"_s, u"ML-KEM-1024"_s},
        {u"mldsa65"_s, u"ML-DSA-65"_s},   {u"mldsa87"_s, u"ML-DSA-87"_s},
        {u"secp256k1"_s, u"secp256k1"_s},
    };
    if (const auto it = kNamed.constFind(id); it != kNamed.cend()) return *it;

    const auto bits = [&id](const QString& prefix) {
      return id.mid(prefix.size()).remove(u"r1"_s);
    };
    if (id.startsWith(u"rsa"_s)) return u"RSA-"_s + bits(u"rsa"_s);
    if (id.startsWith(u"dsa"_s)) return u"DSA-"_s + bits(u"dsa"_s);
    if (id.startsWith(u"elg"_s)) return u"ElGamal-"_s + bits(u"elg"_s);
    if (id.startsWith(u"nistp"_s)) return u"NIST P-"_s + bits(u"nistp"_s);
    if (id.startsWith(u"brainpoolp"_s)) {
      return u"Brainpool P-"_s + bits(u"brainpoolp"_s);
    }
    return a.Name();
  };

  if (none(sub)) return one(algo);
  return u"%1 + %2"_s.arg(one(algo), one(sub));
}

}  // namespace GpgFrontend
