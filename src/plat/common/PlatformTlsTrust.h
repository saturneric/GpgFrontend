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

#include <QByteArray>
#include <QList>
#include <QString>

namespace GpgFrontend {

/**
 * @brief What the operating system thinks of a TLS server's certificate chain.
 *
 * kUnavailable means "this platform has no verifier", never "the verifier
 * failed"; a caller treats it as kNotTrusted. A verifier that could not reach
 * a decision answers kNotTrusted.
 */
enum class PlatformTlsVerdict {
  kUnavailable,
  kTrusted,
  kNotTrusted,
  kExpired,
  kNotYetValid,
  kNameMismatch,
  /// Revoked, or explicitly distrusted by the user, an administrator or the
  /// system vendor. Unlike kNotTrusted it is not a question a user may answer.
  kDistrusted,
};

/**
 * @brief Ask the system's own certificate verifier about a server's chain.
 *
 * Windows (CryptoAPI) and macOS (Security framework) answer with everything
 * the system knows beyond its list of roots: roots it loads on demand, user
 * and administrator trust settings, the vendor's dated distrust of an
 * authority, and revocation data it already holds. The system may download
 * certificates missing from the chain while it builds the path; it is never
 * asked to query a revocation server.
 *
 * Linux and FreeBSD have no such service; there Qt's TLS backend, which is
 * the system OpenSSL, checks the chain against the system's root store, and
 * the purpose and name are checked here. Nothing is downloaded.
 *
 * Android answers kUnavailable. Safe to call from any thread.
 *
 * @param der_chain the server's certificates, DER, leaf first; the rest are
 *   only hints for building the path
 * @param host the name the user typed, or an IP literal
 */
auto VerifyServerChainWithPlatform(const QList<QByteArray>& der_chain,
                                   const QString& host) -> PlatformTlsVerdict;

}  // namespace GpgFrontend
