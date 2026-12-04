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

#include "GpgFrontend.h"

// Linux and FreeBSD. Android defines Q_OS_LINUX too, and has no verifier
// here (StubTlsTrust.cpp).
#if (defined(Q_OS_LINUX) || defined(Q_OS_FREEBSD)) && !defined(Q_OS_ANDROID)

#include <QHostAddress>
#include <QSslCertificate>
#include <QSslCertificateExtension>
#include <QSslError>
#include <QSslSocket>

#include "platform/common/PlatformTlsTrust.h"

namespace GpgFrontend {

namespace {

/// OpenSSL's name for the serverAuth purpose, as Qt reports it.
constexpr auto kServerAuth = "TLS Web Server Authentication";
constexpr auto kAnyPurpose = "Any Extended Key Usage";

/**
 * @brief Whether @p leaf may serve TLS.
 *
 * Qt's verification does not check the purpose, so a certificate issued only
 * for client authentication or for signing code would otherwise pass. A
 * certificate without the extension is not restricted.
 */
auto MayServeTls(const QSslCertificate& leaf) -> bool {
  for (const auto& extension : leaf.extensions()) {
    if (extension.oid() != "2.5.29.37") continue;
    for (const auto& purpose : extension.value().toList()) {
      const auto name = purpose.toString();
      if (name == kServerAuth || name == kAnyPurpose) return true;
    }
    return false;
  }
  return true;
}

/// One DNS name pattern against the host, the way RFC 6125 allows: whole
/// labels, a wildcard only as the entire leftmost label, never "*.tld".
auto MatchesName(QString pattern, const QString& host) -> bool {
  pattern = pattern.toLower();
  if (pattern.endsWith('.')) pattern.chop(1);
  if (pattern.isEmpty()) return false;
  if (!pattern.startsWith(u"*."_s)) return pattern == host;

  const auto rest = pattern.mid(2);
  if (rest.count('.') < 1 || rest.contains('*')) return false;
  const auto dot = host.indexOf('.');
  return dot > 0 && host.mid(dot + 1) == rest;
}

/**
 * @brief Whether @p leaf names @p host.
 *
 * Not Qt's matcher: that one also accepts the subject's common name when the
 * certificate lists its names in the subjectAltName, which RFC 6125 forbids.
 * An IP literal must match an IP entry; a name must match a DNS entry, and
 * the common name counts only when there is no DNS entry at all.
 */
auto NamesHost(const QSslCertificate& leaf, const QString& host) -> bool {
  const auto alternates = leaf.subjectAlternativeNames();

  const QHostAddress address(host);
  if (!address.isNull()) {
    for (const auto& entry : alternates.values(QSsl::IpAddressEntry)) {
      if (QHostAddress(entry).isEqual(address)) return true;
    }
    return false;
  }

  auto name = host.toLower();
  if (name.endsWith('.')) name.chop(1);
  if (name.isEmpty()) return false;

  auto patterns = alternates.values(QSsl::DnsEntry);
  if (patterns.isEmpty()) {
    patterns = leaf.subjectInfo(QSslCertificate::CommonName);
  }
  for (const auto& pattern : patterns) {
    if (MatchesName(pattern, name)) return true;
  }
  return false;
}

}  // namespace

auto VerifyServerChainWithPlatform(const QList<QByteArray>& der_chain,
                                   const QString& host) -> PlatformTlsVerdict {
  // An empty reference identity would switch the host check off.
  if (der_chain.isEmpty() || host.isEmpty()) {
    return PlatformTlsVerdict::kNotTrusted;
  }

  // Leaf first; the rest are only hints for building the path.
  QList<QSslCertificate> chain;
  for (qsizetype i = 0; i < der_chain.size(); ++i) {
    const QSslCertificate certificate(der_chain[i], QSsl::Der);
    if (certificate.isNull()) {
      if (i == 0) return PlatformTlsVerdict::kNotTrusted;
      continue;
    }
    chain.append(certificate);
  }

  // Qt answers a backend without a verifier -- its "cert-only" fallback when
  // the system's libssl cannot be loaded -- with an empty list, which reads
  // as "no errors". Without one, nothing is trusted.
  if (!QSslSocket::isFeatureSupported(
          QSsl::SupportedFeature::CertificateVerification)) {
    return PlatformTlsVerdict::kNotTrusted;
  }

  // Qt's TLS backend, which on these systems is the system OpenSSL: every
  // link checked by signature, up to a root in the system's store. The name
  // is checked below instead, by the stricter rule.
  const auto errors = QSslCertificate::verify(chain);

  auto has = [&errors](QSslError::SslError which) {
    for (const auto& error : errors) {
      if (error.error() == which) return true;
    }
    return false;
  };
  if (has(QSslError::CertificateRevoked) ||
      has(QSslError::CertificateBlacklisted)) {
    return PlatformTlsVerdict::kDistrusted;
  }
  if (has(QSslError::CertificateExpired)) return PlatformTlsVerdict::kExpired;
  if (has(QSslError::CertificateNotYetValid)) {
    return PlatformTlsVerdict::kNotYetValid;
  }
  if (!errors.isEmpty()) return PlatformTlsVerdict::kNotTrusted;

  if (!NamesHost(chain.front(), host)) {
    return PlatformTlsVerdict::kNameMismatch;
  }
  if (!MayServeTls(chain.front())) return PlatformTlsVerdict::kNotTrusted;
  return PlatformTlsVerdict::kTrusted;
}

}  // namespace GpgFrontend

#endif
